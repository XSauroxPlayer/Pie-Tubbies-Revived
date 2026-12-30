/* The game draws 520x340 pixels in a window of that size. The Click & Create runtime can stretch its picture to the window
   and convert the mouse back, an option its author left off: we turn it on, open the window larger, let it be resized
   and maximized with the picture's proportions kept, and add a borderless full screen (Alt+Enter). */
#include "common.h"
#include <stdlib.h>

/* Pie Tubbies.exe (timestamp checked in main.c) */
#define APP_FLAGS   (*(volatile DWORD *)0x0043D8E8)   /* application header; 0x10 = stretch the picture to the window */
#define RUN_FLAGS   (*(volatile DWORD *)0x0043E1A4)   /* the running game's copy of them, read when converting the mouse */
#define MOUSE_X     (*(volatile int *)0x0043DD38)     /* the mouse as the game sees it, in 520x340 pixels */
#define MOUSE_Y     (*(volatile int *)0x0043DD3C)
#define DESIGN_W    (*(volatile short *)0x0043D8F0)
#define DESIGN_H    (*(volatile short *)0x0043D8F2)
#define SURFACE     (*(void *volatile *)0x0043EDB4)   /* the picture's window object of cncs232.dll */
#define MAIN_WND    (*(HWND volatile *)0x0043EDB8)
#define PICTURE_WND (*(HWND volatile *)0x0043EDBC)
#define APP_STRETCH 0x10
#define SURFACE_STRETCH 2

static WORD (WINAPI *get_surface_flags)(void *);          /* cncs232.dll ordinals 16 and 58 */
static void (WINAPI *set_surface_flags)(void *, DWORD);

static BOOL g_enlarge = TRUE, g_smooth = TRUE;
static BOOL g_test_mouse;              /* PIETUB_TESTMOUSE=1: the cursor is where the last mouse message says (hidden tests) */
static POINT g_test_point;
static BOOL g_placed;                  /* the main window has had its first size */
static WNDPROC g_main_proc, g_picture_proc;

static struct { HWND hwnd; HFONT original, scaled; } g_buttons[32];
static int g_button_count;

static BOOL g_full;
static HMENU g_full_menu;
static LONG g_full_style;
static WINDOWPLACEMENT g_full_place = { sizeof(WINDOWPLACEMENT) };

static void enable_stretch(void)
{
    APP_FLAGS |= APP_STRETCH;
    if (SURFACE) {
        WORD flags = get_surface_flags(SURFACE);
        if (!(flags & SURFACE_STRETCH)) set_surface_flags(SURFACE, flags | SURFACE_STRETCH);
    }
}

/* the largest rectangle with the picture's proportions, centred in the main window */
static RECT picture_rect(void)
{
    RECT rc = { 0 }, out;
    GetClientRect(MAIN_WND, &rc);
    int w = rc.right, h = MulDiv(w, DESIGN_H, DESIGN_W);
    if (h > rc.bottom) {
        h = rc.bottom;
        w = MulDiv(h, DESIGN_W, DESIGN_H);
    }
    SetRect(&out, (rc.right - w) / 2, (rc.bottom - h) / 2, (rc.right - w) / 2 + w, (rc.bottom - h) / 2 + h);
    return out;
}

/* width and height the window adds around the picture */
static SIZE frame_size(HWND hwnd)
{
    RECT wr, cr;
    GetWindowRect(hwnd, &wr);
    GetClientRect(hwnd, &cr);
    SIZE s = { wr.right - wr.left - cr.right, wr.bottom - wr.top - cr.bottom };
    return s;
}

/* ---- buttons (Play, High Scores, Exit): kcbutton.cox already moves and sizes them with the picture; not their font ---- */
/* what a font really looks like on screen: a bitmap font asked for at 8 pixels comes out at 13, System comes out bold */
static TEXTMETRICA font_metrics(HFONT font)
{
    TEXTMETRICA tm;
    HDC dc = GetDC(NULL);
    HGDIOBJ old = SelectObject(dc, font);
    GetTextMetricsA(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(NULL, dc);
    return tm;
}

static void scale_button_font(int i)
{
    RECT rc;
    LOGFONTA lf = { 0 };
    GetClientRect(PICTURE_WND, &rc);
    HFONT original = g_buttons[i].original, scaled = NULL;
    HFONT shown = original ? original : GetStockObject(SYSTEM_FONT);
    if (rc.right != DESIGN_W && GetObjectA(shown, sizeof lf, &lf)) {
        if (!lstrcmpiA(lf.lfFaceName, "System") || !lstrcmpiA(lf.lfFaceName, "MS Sans Serif"))
            lstrcpyA(lf.lfFaceName, "Microsoft Sans Serif");   /* bitmap fonts have only a few sizes */
        TEXTMETRICA tm = font_metrics(shown);
        lf.lfHeight = MulDiv(tm.tmHeight, rc.right, DESIGN_W);
        lf.lfWeight = tm.tmWeight;
        lf.lfWidth = 0;
        lf.lfOutPrecision = OUT_TT_PRECIS;
        lf.lfQuality = CLEARTYPE_QUALITY;
        scaled = CreateFontIndirectA(&lf);
    }
    log_debug("button font: %ld in a picture %ld wide", lf.lfHeight, rc.right);
    SendMessageA(g_buttons[i].hwnd, WM_SETFONT, (WPARAM)(scaled ? scaled : original), TRUE);
    if (g_buttons[i].scaled) DeleteObject(g_buttons[i].scaled);
    g_buttons[i].scaled = scaled;
}

static void forget_closed_buttons(void)
{
    for (int i = 0; i < g_button_count; i++) {
        if (IsWindow(g_buttons[i].hwnd)) continue;
        if (g_buttons[i].scaled) DeleteObject(g_buttons[i].scaled);
        g_buttons[i--] = g_buttons[--g_button_count];
    }
}

static LRESULT WINAPI my_button_SendMessageA(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg != WM_SETFONT) return SendMessageA(hwnd, msg, wp, lp);
    forget_closed_buttons();
    int i = 0;
    while (i < g_button_count && g_buttons[i].hwnd != hwnd) i++;
    if (i == ARRAYSIZE(g_buttons)) return SendMessageA(hwnd, msg, wp, lp);
    if (i == g_button_count) {
        g_button_count++;
        g_buttons[i].hwnd = hwnd;
        g_buttons[i].scaled = NULL;
    }
    g_buttons[i].original = (HFONT)wp;
    scale_button_font(i);
    return 0;
}

/* ---- main window ---- */
static void toggle_full_screen(void)
{
    HWND hwnd = MAIN_WND;
    if (!g_full) {
        MONITORINFO mi = { sizeof mi };
        GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
        GetWindowPlacement(hwnd, &g_full_place);
        g_full_style = GetWindowLongA(hwnd, GWL_STYLE);
        g_full_menu = GetMenu(hwnd);
        g_full = TRUE;
        SetWindowLongA(hwnd, GWL_STYLE, g_full_style & ~(WS_OVERLAPPEDWINDOW | WS_MAXIMIZE));
        SetMenu(hwnd, NULL);
        SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED);
    } else {
        g_full = FALSE;
        SetWindowLongA(hwnd, GWL_STYLE, g_full_style);
        if (g_full_menu) SetMenu(hwnd, g_full_menu);
        SetWindowPlacement(hwnd, &g_full_place);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}

static BOOL full_screen_key(UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg != WM_SYSKEYDOWN || wp != VK_RETURN) return FALSE;
    if (!(lp & (1 << 30))) toggle_full_screen();
    return TRUE;
}

/* resizing by the border keeps the picture's proportions */
static void keep_proportions(HWND hwnd, WPARAM edge, RECT *r)
{
    SIZE f = frame_size(hwnd);
    int w = r->right - r->left - f.cx, h = r->bottom - r->top - f.cy;
    if (edge == WMSZ_TOP || edge == WMSZ_BOTTOM) {
        r->right = r->left + MulDiv(h, DESIGN_W, DESIGN_H) + f.cx;
        return;
    }
    h = MulDiv(w, DESIGN_H, DESIGN_W) + f.cy;
    if (edge == WMSZ_TOPLEFT || edge == WMSZ_TOPRIGHT) r->top = r->bottom - h;
    else r->bottom = r->top + h;
}

static LRESULT CALLBACK main_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (full_screen_key(msg, wp, lp)) return 0;
    if (msg == WM_GETMINMAXINFO) {      /* the game's own limits assume a window that never grows */
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        SIZE f = frame_size(hwnd);
        if (g_placed && !g_full) {
            mm->ptMinTrackSize.x = DESIGN_W / 2 + f.cx;
            mm->ptMinTrackSize.y = DESIGN_H / 2 + f.cy;
        }
        return 0;
    }
    if (msg == WM_SIZING) {
        keep_proportions(hwnd, wp, (RECT *)lp);
        return TRUE;
    }
    LRESULT r = CallWindowProcA(g_main_proc, hwnd, msg, wp, lp);
    if (msg == WM_SIZE && wp != SIZE_MINIMIZED && PICTURE_WND) {
        forget_closed_buttons();
        for (int i = 0; i < g_button_count; i++) scale_button_font(i);
        log_debug("window %dx%d", LOWORD(lp), HIWORD(lp));
    }
    if (msg == WM_EXITSIZEMOVE && !g_full && !IsZoomed(hwnd)) {   /* the next start uses the size chosen now */
        RECT rc = picture_rect();
        char v[16];
        wsprintfA(v, "%d", MulDiv(rc.right - rc.left, 100, DESIGN_W));
        WritePrivateProfileStringA("Window", "Zoom", v, g_ini);
    }
    return r;
}

static LRESULT CALLBACK picture_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (full_screen_key(msg, wp, lp)) return 0;
    if (g_test_mouse && msg == WM_MOUSEMOVE) {
        g_test_point.x = (short)LOWORD(lp);
        g_test_point.y = (short)HIWORD(lp);
        ClientToScreen(hwnd, &g_test_point);
    }
    LRESULT r = CallWindowProcA(g_picture_proc, hwnd, msg, wp, lp);
    if (msg == WM_LBUTTONDOWN) log_debug("click at %d,%d: the game sees %d,%d", (short)LOWORD(lp), (short)HIWORD(lp), MOUSE_X, MOUSE_Y);
    return r;
}

/* the game converts the mouse right after this call, if its running copy of the flags says so; the copy is remade at every frame */
static BOOL WINAPI my_GetCursorPos(POINT *pt)
{
    RUN_FLAGS |= APP_STRETCH;
    if (!g_test_mouse) return GetCursorPos(pt);
    *pt = g_test_point;
    return TRUE;
}

/* the first size: [Window] Zoom percent, or (0) about four fifths of the screen */
static BOOL place_main(HWND hwnd)
{
    MONITORINFO mi = { sizeof mi };
    GetMonitorInfoA(MonitorFromPoint((POINT){ 0, 0 }, MONITOR_DEFAULTTOPRIMARY), &mi);
    int room_w = mi.rcWork.right - mi.rcWork.left, room_h = mi.rcWork.bottom - mi.rcWork.top;
    SIZE f = frame_size(hwnd);
    int zoom = GetPrivateProfileIntA("Window", "Zoom", 0, g_ini);
    int h = zoom > 0 ? MulDiv(DESIGN_H, zoom, 100) : MulDiv(room_h, 4, 5) - f.cy;
    int w = zoom > 0 ? MulDiv(DESIGN_W, zoom, 100) : MulDiv(h, DESIGN_W, DESIGN_H);
    if (h > room_h - f.cy) {
        h = room_h - f.cy;
        w = MulDiv(h, DESIGN_W, DESIGN_H);
    }
    if (w > room_w - f.cx) {
        w = room_w - f.cx;
        h = MulDiv(w, DESIGN_H, DESIGN_W);
    }
    g_placed = TRUE;
    log_line("picture %dx%d -> %dx%d", DESIGN_W, DESIGN_H, w, h);
    return SetWindowPos(hwnd, NULL, mi.rcWork.left + (room_w - w - f.cx) / 2, mi.rcWork.top + (room_h - h - f.cy) / 2,
                        w + f.cx, h + f.cy, SWP_NOZORDER);
}

static BOOL WINAPI my_SetWindowPos(HWND hwnd, HWND after, int x, int y, int cx, int cy, UINT flags)
{
    if (hwnd && hwnd == MAIN_WND) {
        enable_stretch();
        if (!(flags & SWP_NOSIZE) && !g_placed) return place_main(hwnd);
    } else if (hwnd && hwnd == PICTURE_WND) {
        enable_stretch();
        RECT rc = picture_rect();
        return SetWindowPos(hwnd, after, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
                            flags & ~(SWP_NOSIZE | SWP_NOMOVE));
    }
    return SetWindowPos(hwnd, after, x, y, cx, cy, flags);
}

static HWND WINAPI my_CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int cx, int cy,
                                      HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
    HWND hwnd = CreateWindowExA(ex, cls, title, style, x, y, cx, cy, parent, menu, inst, param);
    if (!hwnd || IS_INTRESOURCE(cls)) return hwnd;
    if (!lstrcmpA(cls, "Cc2MainClassTh") && !g_main_proc)
        g_main_proc = (WNDPROC)SetWindowLongA(hwnd, GWL_WNDPROC, (LONG)main_proc);
    else if (!lstrcmpA(cls, "Cc2EditClassTh") && !g_picture_proc)
        g_picture_proc = (WNDPROC)SetWindowLongA(hwnd, GWL_WNDPROC, (LONG)picture_proc);
    return hwnd;
}

static BOOL WINAPI my_StretchBlt(HDC dst, int x, int y, int w, int h, HDC src, int sx, int sy, int sw, int sh, DWORD rop)
{
    if (GetObjectType(dst) == OBJ_DC) {      /* a window, not one of the runtime's own bitmaps */
        SetStretchBltMode(dst, g_smooth ? HALFTONE : COLORONCOLOR);
        SetBrushOrgEx(dst, 0, 0, NULL);
    }
    return StretchBlt(dst, x, y, w, h, src, sx, sy, sw, sh, rop);
}

void window_hook_exe(HMODULE exe)
{
    g_enlarge = GetPrivateProfileIntA("Window", "Enlarge", 1, g_ini) != 0;
    g_smooth = GetPrivateProfileIntA("Window", "Smooth", 1, g_ini) != 0;
    if (!g_enlarge) return;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);   /* real pixels: no blurring by Windows */
    hook_iat(exe, "USER32.dll", "SetWindowPos", my_SetWindowPos);
    hook_iat(exe, "USER32.dll", "GetCursorPos", my_GetCursorPos);
    g_test_mouse = env_int("PIETUB_TESTMOUSE", 0);
}

void window_hook_runtime(HMODULE cncs)
{
    if (!g_enlarge) return;
    get_surface_flags = (void *)GetProcAddress(cncs, (LPCSTR)16);
    set_surface_flags = (void *)GetProcAddress(cncs, (LPCSTR)58);
    hook_iat(cncs, "USER32.dll", "CreateWindowExA", my_CreateWindowExA);
    hook_iat(cncs, "GDI32.dll", "StretchBlt", my_StretchBlt);
}

void window_hook_extension(HMODULE cox)
{
    char path[MAX_PATH];
    int n = GetModuleFileNameA(cox, path, MAX_PATH);
    if (g_enlarge && n > 12 && !lstrcmpiA(path + n - 12, "kcbutton.cox"))
        hook_iat(cox, "USER32.dll", "SendMessageA", my_button_SendMessageA);
}
