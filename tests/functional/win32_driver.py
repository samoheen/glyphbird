import ctypes
from ctypes import wintypes
import time


_MAIN_WINDOW_CLASS = 'GlyphbirdWindow'
_INSTANCE_MUTEX_NAME = r'Local\Glyphbird.SingleInstance'
_CONFIG_VALUES_ID = 1001
_OPEN_CONFIG_VIEWER = 2
_EXIT_GLYPHBIRD = 3

_WM_GETTEXT = 0x000D
_WM_GETTEXTLENGTH = 0x000E
_WM_COMMAND = 0x0111
_WM_KEYDOWN = 0x0100
_VK_F5 = 0x74
_GW_OWNER = 4
_SW_MINIMIZE = 6
_SEND_FLAGS = 0x0023  # SMTO_BLOCK | SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT
_SYNCHRONIZE = 0x00100000
_ERROR_FILE_NOT_FOUND = 2

_user32 = ctypes.WinDLL('user32', use_last_error=True)
_kernel32 = ctypes.WinDLL('kernel32', use_last_error=True)


def _bind(library, name, result, *arguments):
    function = getattr(library, name)
    function.restype = result
    function.argtypes = arguments
    return function


_find_window = _bind(_user32, 'FindWindowW', wintypes.HWND, wintypes.LPCWSTR, wintypes.LPCWSTR)
_find_window_ex = _bind(
    _user32, 'FindWindowExW', wintypes.HWND, wintypes.HWND, wintypes.HWND, wintypes.LPCWSTR, wintypes.LPCWSTR,
)
_get_window = _bind(_user32, 'GetWindow', wintypes.HWND, wintypes.HWND, wintypes.UINT)
_get_window_pid = _bind(
    _user32, 'GetWindowThreadProcessId', wintypes.DWORD, wintypes.HWND, ctypes.POINTER(wintypes.DWORD),
)
_is_visible = _bind(_user32, 'IsWindowVisible', wintypes.BOOL, wintypes.HWND)
_is_iconic = _bind(_user32, 'IsIconic', wintypes.BOOL, wintypes.HWND)
_show_async = _bind(_user32, 'ShowWindowAsync', wintypes.BOOL, wintypes.HWND, ctypes.c_int)
_get_dlg_item = _bind(_user32, 'GetDlgItem', wintypes.HWND, wintypes.HWND, ctypes.c_int)
_send_message = _bind(
    _user32, 'SendMessageTimeoutW', wintypes.LPARAM, wintypes.HWND, wintypes.UINT,
    wintypes.WPARAM, wintypes.LPARAM, wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_size_t),
)
_post_message = _bind(
    _user32, 'PostMessageW', wintypes.BOOL, wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM,
)
_open_mutex = _bind(_kernel32, 'OpenMutexW', wintypes.HANDLE, wintypes.DWORD, wintypes.BOOL, wintypes.LPCWSTR)
_close_handle = _bind(_kernel32, 'CloseHandle', wintypes.BOOL, wintypes.HANDLE)


def instance_exists():
    handle = _open_mutex(_SYNCHRONIZE, False, _INSTANCE_MUTEX_NAME)
    if handle:
        _close_handle(handle)
        return True
    error = ctypes.get_last_error()
    if error != _ERROR_FILE_NOT_FOUND:
        raise ctypes.WinError(error)
    return False


def window_pid(window):
    pid = wintypes.DWORD()
    _get_window_pid(window, ctypes.byref(pid))
    return pid.value


def find_main_window(pid):
    window = _find_window(_MAIN_WINDOW_CLASS, None)
    return window if window and window_pid(window) == pid else None


def find_viewer(owner):
    dialog = None
    while True:
        dialog = _find_window_ex(None, dialog, '#32770', None)
        if not dialog or (_get_window(dialog, _GW_OWNER) == owner and _is_visible(dialog)):
            return dialog


def is_visible(window):
    return bool(_is_visible(window))


def is_minimized(window):
    return bool(_is_iconic(window))


def minimize(window):
    if not _show_async(window, _SW_MINIMIZE):
        raise ctypes.WinError(ctypes.get_last_error())


def _send(window, message, wparam=0, lparam=0):
    result = ctypes.c_size_t()
    if not _send_message(window, message, wparam, lparam, _SEND_FLAGS, 1500, ctypes.byref(result)):
        raise OSError(ctypes.get_last_error(), f'Window message {message:#x} failed or timed out')
    return result.value


def _post(window, message, wparam, lparam=0):
    if not _post_message(window, message, wparam, lparam):
        raise ctypes.WinError(ctypes.get_last_error())


def open_viewer(owner):
    _send(owner, _WM_COMMAND, _OPEN_CONFIG_VIEWER)
    return find_viewer(owner)


def exit_application(window):
    _post(window, _WM_COMMAND, _EXIT_GLYPHBIRD)


def config_values_control(dialog):
    control = _get_dlg_item(dialog, _CONFIG_VALUES_ID)
    if not control:
        raise AssertionError('Config Viewer values control is missing')
    return control


def read_config_values(control):
    length = _send(control, _WM_GETTEXTLENGTH)
    buffer = ctypes.create_unicode_buffer(length + 1)
    _send(control, _WM_GETTEXT, len(buffer), ctypes.addressof(buffer))
    return dict(line.split(' = ', 1) for line in buffer.value.splitlines())


def reload_config(window):
    _post(window, _WM_KEYDOWN, _VK_F5)


def wait_for(predicate, description, timeout=5):
    deadline = time.monotonic() + timeout
    while True:
        result = predicate()
        if result:
            return result
        if time.monotonic() >= deadline:
            raise AssertionError(f'Timed out waiting for {description}')
        time.sleep(0.025)
