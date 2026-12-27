/* lightsout: turns all monitors off with one click.
 * Moving the mouse or pressing a key turns them back on.
 * It does not change any Windows power settings.
 *
 *   lightsout.exe            turn the monitors off once, then exit
 *   lightsout.exe /tray      show an icon near the clock; click it to turn off
 *   lightsout.exe /settings  choose where lightsout appears
 */
#define COBJMACROS
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wchar.h>
#include "lightsout.h"

#define QUIET_MS    700   /* no mouse or keyboard input for this long */
#define MAX_WAIT_MS 5000  /* turn off anyway after this long */
#define MONITOR_OFF 2

#define APP_NAME    L"lightsout"
#define TRAY_CLASS  L"LightsoutTray"      /* also used by installer.nsi */
#define RUN_KEY     L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define WM_TRAY     (WM_APP + 1)
#define TIMER_OFF   1
#define CMD_OFF      1
#define CMD_SETTINGS 2
#define CMD_EXIT     3

static HINSTANCE g_inst;
static UINT g_taskbar_created;
static DWORD g_requested_at;

/* ---- Turning the monitors off ------------------------------------------ */

/* True once the hand is off the mouse, so the click that asked for the
 * turn-off doesn't wake the screen again. */
static BOOL input_is_quiet(DWORD requested_at)
{
    LASTINPUTINFO last = { sizeof last, 0 };
    DWORD now = GetTickCount();

    if (now - requested_at < QUIET_MS)
        return FALSE;
    if (now - requested_at >= MAX_WAIT_MS || !GetLastInputInfo(&last))
        return TRUE;
    return now - last.dwTime >= QUIET_MS;
}

static void monitors_off(HWND hwnd)
{
    DefWindowProcW(hwnd, WM_SYSCOMMAND, SC_MONITORPOWER, MONITOR_OFF);
}

static int run_once(void)
{
    /* A double-click on a taskbar pin starts the app twice; run once. */
    HANDLE once = CreateMutexW(NULL, TRUE, L"Local\\LightsoutApp");
    if (once && GetLastError() == ERROR_ALREADY_EXISTS)
        return 0;

    HWND hwnd = CreateWindowExW(0, L"STATIC", APP_NAME, 0, 0, 0, 0, 0,
                                NULL, NULL, g_inst, NULL);
    if (!hwnd)
        return 1;

    DWORD start = GetTickCount();
    while (!input_is_quiet(start))
        Sleep(50);
    monitors_off(hwnd);
    DestroyWindow(hwnd);
    return 0;
}

/* ---- Places where lightsout appears ------------------------------------- */

static BOOL shortcut_path(int csidl, WCHAR path[MAX_PATH])
{
    if (FAILED(SHGetFolderPathW(NULL, csidl, NULL, SHGFP_TYPE_CURRENT, path)) ||
        wcslen(path) + 16 > MAX_PATH)
        return FALSE;
    wcscat(path, L"\\lightsout.lnk");
    return TRUE;
}

static BOOL has_shortcut(int csidl)
{
    WCHAR path[MAX_PATH];
    return shortcut_path(csidl, path) &&
           GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

static BOOL set_shortcut(int csidl, BOOL on)
{
    WCHAR path[MAX_PATH], exe[MAX_PATH];
    IShellLinkW *link;
    IPersistFile *file;
    HRESULT hr;

    if (on == has_shortcut(csidl))
        return TRUE;
    if (!shortcut_path(csidl, path))
        return FALSE;
    if (!on)
        return DeleteFileW(path);

    GetModuleFileNameW(NULL, exe, MAX_PATH);
    hr = CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER,
                          &IID_IShellLinkW, (void **)&link);
    if (FAILED(hr))
        return FALSE;
    IShellLinkW_SetPath(link, exe);
    IShellLinkW_SetDescription(link, L"Turn off the monitors");
    hr = IShellLinkW_QueryInterface(link, &IID_IPersistFile, (void **)&file);
    if (SUCCEEDED(hr)) {
        hr = IPersistFile_Save(file, path, TRUE);
        IPersistFile_Release(file);
    }
    IShellLinkW_Release(link);
    return SUCCEEDED(hr);
}

/* The tray icon counts as on when it starts at sign-in. */
static BOOL has_tray(void)
{
    return RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, APP_NAME, RRF_RT_REG_SZ,
                        NULL, NULL, NULL) == ERROR_SUCCESS;
}

static void launch_self(const WCHAR *args)
{
    WCHAR exe[MAX_PATH];
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    ShellExecuteW(NULL, NULL, exe, args, NULL, SW_SHOWNORMAL);
}

static BOOL set_tray(BOOL on)
{
    HWND tray = FindWindowW(TRAY_CLASS, NULL);
    LSTATUS rc;

    if (on) {
        WCHAR exe[MAX_PATH], cmd[MAX_PATH + 16];
        GetModuleFileNameW(NULL, exe, MAX_PATH);
        wcscpy(cmd, L"\"");
        wcscat(cmd, exe);
        wcscat(cmd, L"\" /tray");
        rc = RegSetKeyValueW(HKEY_CURRENT_USER, RUN_KEY, APP_NAME, REG_SZ, cmd,
                             (DWORD)((wcslen(cmd) + 1) * sizeof(WCHAR)));
        if (!tray)
            launch_self(L"/tray");
        return rc == ERROR_SUCCESS;
    }

    rc = RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, APP_NAME);
    if (tray)
        PostMessageW(tray, WM_CLOSE, 0, 0);
    return rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND;
}

/* ---- Settings window ----------------------------------------------------- */

static INT_PTR CALLBACK settings_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
    (void)lp;
    switch (msg) {
    case WM_INITDIALOG:
        SendMessageW(dlg, WM_SETICON, ICON_BIG,
                     (LPARAM)LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_APP)));
        CheckDlgButton(dlg, IDC_DESKTOP, has_shortcut(CSIDL_DESKTOPDIRECTORY));
        CheckDlgButton(dlg, IDC_START, has_shortcut(CSIDL_PROGRAMS));
        CheckDlgButton(dlg, IDC_TRAY, has_tray());
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK) {
            BOOL ok = set_shortcut(CSIDL_DESKTOPDIRECTORY,
                                   IsDlgButtonChecked(dlg, IDC_DESKTOP) != 0);
            ok &= set_shortcut(CSIDL_PROGRAMS,
                               IsDlgButtonChecked(dlg, IDC_START) != 0);
            ok &= set_tray(IsDlgButtonChecked(dlg, IDC_TRAY) != 0);
            if (!ok)
                MessageBoxW(dlg, L"Windows didn't allow one of the changes. "
                                 L"Open the settings again to see which one.",
                            APP_NAME, MB_ICONWARNING);
            EndDialog(dlg, 0);
        } else if (LOWORD(wp) == IDCANCEL) {
            EndDialog(dlg, 0);
        }
        return TRUE;
    }
    return FALSE;
}

static int run_settings(void)
{
    HANDLE once = CreateMutexW(NULL, TRUE, L"Local\\LightsoutSettings");
    if (once && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND open = FindWindowW(L"#32770", L"lightsout settings");
        if (open)
            SetForegroundWindow(open);
        return 0;
    }
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INT_PTR rc = DialogBoxParamW(g_inst, MAKEINTRESOURCEW(IDD_SETTINGS), NULL,
                                 settings_proc, 0);
    CoUninitialize();
    return rc == -1;
}

/* ---- Icon near the clock ------------------------------------------------- */

static void tray_icon(HWND hwnd, DWORD action)
{
    NOTIFYICONDATAW nid = { 0 };
    nid.cbSize = sizeof nid;
    nid.hWnd = hwnd;
    nid.uID = 1;
    if (action == NIM_ADD) {
        nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
        nid.uCallbackMessage = WM_TRAY;
        nid.hIcon = LoadImageW(g_inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON,
                               GetSystemMetrics(SM_CXSMICON),
                               GetSystemMetrics(SM_CYSMICON), LR_SHARED);
        wcscpy(nid.szTip, L"Turn off the monitors");
    }
    Shell_NotifyIconW(action, &nid);
    if (action == NIM_ADD) {
        nid.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, &nid);
    }
}

static void request_off(HWND hwnd)
{
    g_requested_at = GetTickCount();
    SetTimer(hwnd, TIMER_OFF, 50, NULL);
}

static void tray_menu(HWND hwnd, int x, int y)
{
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, CMD_OFF, L"Turn off the monitors");
    AppendMenuW(menu, MF_STRING, CMD_SETTINGS, L"Settings...");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, CMD_EXIT, L"Exit");
    SetMenuDefaultItem(menu, CMD_OFF, FALSE);
    SetForegroundWindow(hwnd);   /* so the menu closes on an outside click */
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, x, y, 0, hwnd, NULL);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

static LRESULT CALLBACK tray_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == g_taskbar_created && msg) {   /* Explorer restarted */
        tray_icon(hwnd, NIM_ADD);
        return 0;
    }
    switch (msg) {
    case WM_CREATE:
        tray_icon(hwnd, NIM_ADD);
        return 0;
    case WM_TRAY:
        if (LOWORD(lp) == NIN_SELECT || LOWORD(lp) == NIN_KEYSELECT)
            request_off(hwnd);
        else if (LOWORD(lp) == WM_CONTEXTMENU)
            tray_menu(hwnd, GET_X_LPARAM(wp), GET_Y_LPARAM(wp));
        return 0;
    case WM_COMMAND:
        if (LOWORD(wp) == CMD_OFF)
            request_off(hwnd);
        else if (LOWORD(wp) == CMD_SETTINGS)
            launch_self(L"/settings");
        else if (LOWORD(wp) == CMD_EXIT)
            DestroyWindow(hwnd);
        return 0;
    case WM_TIMER:
        if (wp == TIMER_OFF && input_is_quiet(g_requested_at)) {
            KillTimer(hwnd, TIMER_OFF);
            monitors_off(hwnd);
        }
        return 0;
    case WM_DESTROY:
        tray_icon(hwnd, NIM_DELETE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static int run_tray(void)
{
    HANDLE once = CreateMutexW(NULL, TRUE, L"Local\\LightsoutTray");
    if (once && GetLastError() == ERROR_ALREADY_EXISTS)
        return 0;

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = tray_proc;
    wc.hInstance = g_inst;
    wc.lpszClassName = TRAY_CLASS;
    g_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    if (!RegisterClassW(&wc) ||
        !CreateWindowExW(0, TRAY_CLASS, APP_NAME, 0, 0, 0, 0, 0,
                         NULL, NULL, g_inst, NULL))
        return 1;

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    (void)prev; (void)show;
    g_inst = inst;
    if (wcsstr(cmd, L"/tray"))
        return run_tray();
    if (wcsstr(cmd, L"/settings"))
        return run_settings();
    return run_once();
}
