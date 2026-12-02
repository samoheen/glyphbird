import pytest

import win32_driver as win32


@pytest.fixture
def viewer(glyphbird):
    app = glyphbird('config_viewer=true\ntheme=dark\n')
    dialog = win32.open_viewer(app.window)
    assert dialog
    return app, win32.config_values_control(dialog)


def test_builtin_profile_controls_viewer(glyphbird):
    app = glyphbird()
    if app.profile not in ('default', 'nightly'):
        pytest.skip(f'No expected viewer setting for profile {app.profile}')

    dialog = win32.open_viewer(app.window)
    if app.profile == 'default':
        assert dialog is None
    else:
        assert dialog
        values = win32.read_config_values(win32.config_values_control(dialog))
        assert values['config_viewer'] == 'true'
        assert values['theme'] == 'system'


def test_f5_refreshes_theme_from_both_windows(viewer):
    app, control = viewer
    assert win32.read_config_values(control)['theme'] == 'dark'

    app.write_config('config_viewer=true\ntheme=light\n')
    win32.reload_config(control)
    win32.wait_for(lambda: win32.read_config_values(control).get('theme') == 'light', 'light theme in Config Viewer')

    app.write_config('config_viewer=true\ntheme=system\n')
    win32.reload_config(app.window)
    win32.wait_for(lambda: win32.read_config_values(control).get('theme') == 'system', 'system theme in Config Viewer')


def test_invalid_config_does_not_apply_partial_overrides(viewer):
    app, control = viewer
    app.write_config('config_viewer=false\ntheme=invalid\n')
    win32.reload_config(control)

    win32.wait_for(lambda: 'Config overrides rejected' in app.read_log(), 'config parse error in the log')
    values = win32.read_config_values(control)
    assert values['config_viewer'] == 'true'
    assert values['theme'] == 'dark'


def test_second_launch_restores_existing_window(glyphbird):
    app = glyphbird()
    win32.minimize(app.window)
    win32.wait_for(lambda: win32.is_minimized(app.window), 'the main window to minimize')

    duplicate = app.launch_duplicate()
    assert duplicate.returncode == 0, duplicate.stderr.decode('utf-8', errors='replace')
    assert win32.find_main_window(app.process.pid) == app.window
    assert win32.is_visible(app.window)
    assert not win32.is_minimized(app.window)
