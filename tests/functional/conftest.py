from contextlib import ExitStack, contextmanager
import os
from pathlib import Path
import subprocess

import pytest

import win32_driver as win32


def pytest_addoption(parser):
    parser.addoption('--glyphbird-exe', required=True, type=Path, help='Path to the built Glyphbird executable')
    parser.addoption('--glyphbird-profile', required=True, help='Built-in Glyphbird config profile')


class Glyphbird:
    def __init__(self, executable, profile, test_dir):
        self.executable = executable
        self.profile = profile
        self.test_dir = test_dir
        self.log_path = test_dir / 'glyphbird.log'
        self.config_path = test_dir / 'Glyphbird' / 'config' / f'{profile}.ini'
        self.env = {**os.environ, 'LOCALAPPDATA': str(test_dir)}

    def write_config(self, contents):
        self.config_path.parent.mkdir(parents=True, exist_ok=True)
        self.config_path.write_text(contents, encoding='utf-8')

    def read_log(self):
        return self.log_path.read_text(encoding='utf-8')

    def launch_duplicate(self):
        return subprocess.run(
            [self.executable], env=self.env, cwd=self.test_dir, stdin=subprocess.DEVNULL,
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, timeout=8, check=False,
        )

    @contextmanager
    def running(self):
        if win32.instance_exists():
            pytest.fail('Glyphbird is already running. Exit it before running functional tests.')
        with self.log_path.open('wb') as log:
            self.process = subprocess.Popen(
                [self.executable], env=self.env, cwd=self.test_dir, stdin=subprocess.DEVNULL,
                stdout=subprocess.DEVNULL, stderr=log,
            )
        try:
            self.window = win32.wait_for(self._visible_main_window, 'the Glyphbird main window')
            yield self
        finally:
            self._stop()

    def _visible_main_window(self):
        if self.process.poll() is not None:
            pytest.fail(f'Glyphbird exited with code {self.process.returncode}\n{self.read_log()}')
        window = win32.find_main_window(self.process.pid)
        return window if window and win32.is_visible(window) else None

    def _stop(self):
        try:
            if self.process.poll() is None:
                window = win32.find_main_window(self.process.pid)
                if window:
                    win32.exit_application(window)
                    exit_code = self.process.wait(timeout=20)
                    assert exit_code == 0, f'Glyphbird exited with code {exit_code}\n{self.read_log()}'
        finally:
            if self.process.poll() is None:
                self.process.kill()
                self.process.wait(timeout=5)


@pytest.fixture
def glyphbird(tmp_path, pytestconfig):
    executable = pytestconfig.getoption('--glyphbird-exe').resolve()
    if not executable.is_file():
        pytest.fail(f'Build Glyphbird first. Executable not found: {executable}')
    profile = pytestconfig.getoption('--glyphbird-profile')

    with ExitStack() as processes:
        def launch(config=None):
            app = Glyphbird(executable, profile, tmp_path)
            if config is not None:
                app.write_config(config)
            return processes.enter_context(app.running())

        yield launch
