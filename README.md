<a href="https://github.com/samoheen/glyphbird">
    <picture>
        <source srcset="static/img/glyphbird-logo-light.svg"  width="400" media="(prefers-color-scheme: dark)">
        <img src="static/img/glyphbird-logo-dark.svg" alt="Glyphbird logo and name" width="400">
    </picture>
</a>

## Theme

Set the theme in `%LOCALAPPDATA%\Glyphbird\config\<profile>.ini`. Use
`default.ini` for the default build or `nightly.ini` for the nightly build.

- `theme=system` follows the Windows app theme and is the default.
- `theme=light` selects the light theme.
- `theme=dark` selects the dark theme.

```ini
theme=dark
```

Press `F5` in the main window or Config Viewer to apply changes.

## Tests

Use Developer PowerShell for Visual Studio with CMake, Ninja, and LLVM on
`PATH`. CMake downloads GoogleTest the first time you enable tests.

### Unit tests

The C++ unit tests run without a Windows desktop session or Python.

```powershell
cmake --preset default -DBUILD_TESTING=ON -DGLYPHBIRD_FUNCTIONAL_TESTS=OFF
cmake --build --preset default
ctest --preset default -L unit
```

### Functional tests

The pytest suite launches Glyphbird with a temporary `LOCALAPPDATA` for each
test. Run it in a Windows desktop session after exiting any running Glyphbird
instance. These tests also require Python 3.10 or later.

```powershell
python -m venv build/test-venv
.\build\test-venv\Scripts\python.exe -m pip install -r tests/functional/requirements.txt

$testPython = (Resolve-Path .\build\test-venv\Scripts\python.exe).Path
cmake --preset default -DBUILD_TESTING=ON -DGLYPHBIRD_FUNCTIONAL_TESTS=ON "-DPython3_EXECUTABLE=$testPython"
cmake --build --preset default
ctest --preset default
```

An unfiltered `ctest` runs both enabled suites. Use `-L functional` to run only
the pytest suite. Replace `default` with `nightly` to test the nightly profile.
Run functional tests for the two profiles sequentially.

