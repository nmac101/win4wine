/* Checks of Wine's common controls. Build with MinGW, run under Wine or Windows:
 *   i686-w64-mingw32-gcc -municode -o common-controls.exe tests/common-controls.c -lcomctl32 -lgdi32 -luser32
 * (Under Wine with WIN4WINE_EXTERNAL_SHELL=1: the focus cues are only kept in a session.)
 * Every line says PASS or FAIL; the exit code is the number of failures. */
#define _WIN32_IE 0x0600
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>

static int failures;
static void check(BOOL ok, const char *what, int got)
{
    printf("%s %s (%d)\n", ok ? "PASS" : "FAIL", what, got);
    failures += !ok;
}

static HANDLE version6(void)
{
    static const char manifest[] =
        "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\"><dependency><dependentAssembly>"
        "<assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\" "
        "processorArchitecture=\"*\" publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/>"
        "</dependentAssembly></dependency></assembly>";
    WCHAR dir[MAX_PATH], path[MAX_PATH];
    ACTCTXW ctx = {sizeof(ctx)};
    DWORD written;
    HANDLE file;
    GetTempPathW(MAX_PATH, dir);
    GetTempFileNameW(dir, L"cc6", 0, path);
    file = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    WriteFile(file, manifest, sizeof(manifest) - 1, &written, NULL);
    CloseHandle(file);
    ctx.lpSource = path;
    file = CreateActCtxW(&ctx);
    DeleteFileW(path);
    return file;
}

static void list_box(HWND parent)
{
    static const WCHAR *const items[] = {L"alpha", L"beta", L"lemon", L"pear"};
    HWND list = CreateWindowW(L"ListBox", NULL, WS_CHILD | WS_VISIBLE | LBS_SORT | LBS_HASSTRINGS, 0, 0, 100, 80, parent, NULL, NULL, NULL);
    int i;
    for (i = 0; i < 4; i++) SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)items[i]);
    SendMessageW(list, WM_CHAR, 'a', 0);
    SendMessageW(list, WM_CHAR, 'l', 0);
    i = SendMessageW(list, LB_GETCURSEL, 0, 0);
    check(i == 0, "typing 'al' in a sorted list box selects 'alpha'", i);
    i = SendMessageW(list, LB_SETTOPINDEX, 99, 0);
    check(i == LB_ERR, "LB_SETTOPINDEX refuses an index past the end", i);
    DestroyWindow(list);
}

static void list_view(HWND parent)
{
    HWND list = CreateWindowW(WC_LISTVIEWW, NULL, WS_CHILD | WS_VISIBLE | LVS_REPORT, 0, 0, 200, 100, parent, NULL, NULL, NULL);
    LVCOLUMNW column = {LVCF_WIDTH | LVCF_TEXT, 0, 100, (WCHAR *)L"Name"};
    LVHITTESTINFO hit = {{10, 5}};
    SendMessageW(list, LVM_INSERTCOLUMNW, 0, (LPARAM)&column);
    SendMessageW(list, LVM_HITTEST, 0, (LPARAM)&hit);
    check(hit.flags == LVHT_NOWHERE && hit.iItem == -1, "a point over the header is not above the list view", hit.flags);
    DestroyWindow(list);
}

static void rebar(HWND parent)
{
    HWND bar = CreateWindowW(REBARCLASSNAMEW, NULL, WS_CHILD | WS_VISIBLE | CCS_NORESIZE | CCS_NOPARENTALIGN, 0, 0, 200, 30, parent, NULL, NULL, NULL);
    HWND child = CreateWindowW(L"Static", NULL, WS_CHILD, 0, 0, 50, 20, bar, NULL, NULL, NULL);
    REBARBANDINFOW band = {REBARBANDINFOW_V3_SIZE, RBBIM_CHILD | RBBIM_CHILDSIZE | RBBIM_SIZE};
    RECT rect = {0, 0, 200, 300}, client;
    band.hwndChild = child; band.cyMinChild = 20; band.cx = 100;
    SendMessageW(bar, RB_INSERTBANDW, -1, (LPARAM)&band);
    SendMessageW(bar, RB_SIZETORECT, 1 /* RBSTR_CHANGERECT */, (LPARAM)&rect);
    GetClientRect(bar, &client);
    check(rect.bottom == client.bottom, "RB_SIZETORECT reports the height it chose", rect.bottom);
    DestroyWindow(bar);
}

static void status_bar(HWND parent)
{
    HWND frame = CreateWindowW(L"Static", NULL, WS_CHILD | WS_VISIBLE, 0, 0, 200, 100, parent, NULL, NULL, NULL);
    HWND bar = CreateWindowW(STATUSCLASSNAMEW, NULL, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, frame, NULL, NULL, NULL);
    SetWindowPos(frame, NULL, 0, 0, 200, 200, SWP_NOMOVE | SWP_NOZORDER | SWP_NOREDRAW);
    ValidateRect(frame, NULL);
    SendMessageW(bar, WM_SIZE, 0, 0);
    check(GetUpdateRect(frame, NULL, FALSE), "the place a status bar leaves is painted again", 0);
    DestroyWindow(frame);
}

static void print(HWND hwnd, DWORD *pixels)
{
    BITMAPINFO info = {{sizeof(info.bmiHeader), 100, -40, 1, 32}};
    HDC dc = CreateCompatibleDC(NULL);
    void *bits;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, NULL, 0);
    SelectObject(dc, bitmap);
    SendMessageW(hwnd, WM_PRINTCLIENT, (WPARAM)dc, PRF_CLIENT);
    GdiFlush();
    memcpy(pixels, bits, 100 * 40 * 4);
    DeleteDC(dc);
    DeleteObject(bitmap);
}

static void tree_view(HWND parent)
{
    static DWORD shown[100 * 40], hidden[100 * 40];
    HWND tree = CreateWindowW(WC_TREEVIEWW, NULL, WS_CHILD | WS_VISIBLE, 0, 0, 100, 40, parent, NULL, NULL, NULL);
    TVINSERTSTRUCTW item = {TVI_ROOT, TVI_LAST, {{TVIF_TEXT}}};
    item.item.pszText = (WCHAR *)L"item";
    SendMessageW(tree, TVM_SELECTITEM, TVGN_CARET, SendMessageW(tree, TVM_INSERTITEMW, 0, (LPARAM)&item));
    BOOL cues = FALSE;
    SystemParametersInfoW(SPI_GETKEYBOARDCUES, 0, &cues, 0);
    SystemParametersInfoW(SPI_SETKEYBOARDCUES, 0, FALSE, 0); /* hiding is refused while they are always shown */
    SetFocus(tree);
    SendMessageW(tree, WM_UPDATEUISTATE, MAKELONG(UIS_CLEAR, UISF_HIDEFOCUS), 0);
    print(tree, shown);
    SendMessageW(tree, WM_UPDATEUISTATE, MAKELONG(UIS_SET, UISF_HIDEFOCUS), 0);
    print(tree, hidden);
    check(GetFocus() == tree && memcmp(shown, hidden, sizeof(shown)), "a tree view hides its focus rectangle when told to", (GetFocus() == tree) | SendMessageW(tree, WM_QUERYUISTATE, 0, 0) << 4);
    SystemParametersInfoW(SPI_SETKEYBOARDCUES, 0, IntToPtr(cues), 0);
    DestroyWindow(tree);
}

int wmain(void)
{
    INITCOMMONCONTROLSEX init = {sizeof(init), ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES | ICC_BAR_CLASSES | ICC_COOL_CLASSES};
    ULONG_PTR cookie;
    HANDLE context = version6();
    HWND parent;
    InitCommonControlsEx(&init);
    parent = CreateWindowW(L"Static", L"common-controls", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 1600, 400, NULL, NULL, NULL, NULL);
    list_view(parent);
    rebar(parent);
    status_bar(parent);
    tree_view(parent);
    check(context != INVALID_HANDLE_VALUE && ActivateActCtx(context, &cookie), "the version 6 controls load", GetLastError());
    LoadLibraryW(L"comctl32.dll");
    list_box(parent);
    return failures;
}
