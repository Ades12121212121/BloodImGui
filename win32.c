#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

static HWND window;
static HDC canvas;
static HBITMAP bitmap, original;
static int state[7], width, height, dirty;
static const wchar_t cls[] = L"BloodImGui010";

static LRESULT CALLBACK events(HWND h, UINT msg, WPARAM key, LPARAM data) {
    switch (msg) {
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)data)->ptMinTrackSize = (POINT){460, 360};
        return 0;
    case WM_PAINT:
        ValidateRect(h, NULL);
        dirty = 1;
        return 0;
    case WM_SIZE:
        dirty = 1;
        return 0;
    case WM_SETFOCUS:
        state[3] = dirty = 1;
        return 0;
    case WM_KILLFOCUS:
        state[2] = state[3] = 0;
        if (GetCapture() == h) ReleaseCapture();
        dirty = 1;
        return 0;
    case WM_CAPTURECHANGED:
        if (state[2]) {
            state[2] = state[3] = 0;
            dirty = 1;
        }
        return 0;
    case WM_MOUSELEAVE:
        state[0] = state[1] = -1;
        dirty = 1;
        return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP: {
        TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, h, 0};
        TrackMouseEvent(&track);
        state[0] = GET_X_LPARAM(data);
        state[1] = GET_Y_LPARAM(data);
        state[3] = GetFocus() == h;
        if (msg == WM_LBUTTONDOWN) {
            SetCapture(h);
            state[2] = 1;
        } else if (msg == WM_LBUTTONUP) {
            state[2] = 0;
            if (GetCapture() == h) ReleaseCapture();
        }
        dirty = 1;
        return 0;
    }
    case WM_KEYDOWN:
        if (key == VK_ESCAPE) DestroyWindow(h);
        if (key == VK_SPACE && !(data & (1L << 30))) state[6] = dirty = 1;
        return 0;
    case WM_DESTROY:
        window = NULL;
        return 0;
    }
    return DefWindowProcW(h, msg, key, data);
}

void bui_close(void) {
    if (window) DestroyWindow(window);
    if (original) SelectObject(canvas, original);
    if (bitmap) DeleteObject(bitmap);
    if (canvas) DeleteDC(canvas);
    canvas = NULL;
    bitmap = original = NULL;
    width = height = 0;
    UnregisterClassW(cls, GetModuleHandleW(NULL));
}

int bui_open(void) {
    HINSTANCE instance = GetModuleHandleW(NULL);
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = events;
    wc.lpszClassName = cls;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    if (window || !RegisterClassW(&wc)) return 0;
    ZeroMemory(state, sizeof(state));
    window = CreateWindowExW(0, cls, L"BloodImGui 0.1.0", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 740, 490, NULL, NULL, instance, NULL);
    canvas = CreateCompatibleDC(NULL);
    if (!window || !canvas) { bui_close(); return 0; }
    ShowWindow(window, SW_SHOW);
    dirty = 1;
    return 1;
}

int bui_frame(void) {
    state[6] = 0;
    while (window) {
        if (dirty && !IsIconic(window)) {
            RECT r;
            if (!GetClientRect(window, &r)) return -1;
            if (r.right > 0 && r.bottom > 0) {
                if (width != r.right || height != r.bottom) {
                    HDC dc = GetDC(window);
                    if (!dc) return -1;
                    HBITMAP next = CreateCompatibleBitmap(dc, r.right, r.bottom);
                    ReleaseDC(window, dc);
                    if (!next) return -1;
                    HBITMAP old = SelectObject(canvas, next);
                    if (!old) { DeleteObject(next); return -1; }
                    if (!original) original = old;
                    else DeleteObject(old);
                    bitmap = next;
                    width = r.right;
                    height = r.bottom;
                }
                state[4] = width;
                state[5] = height;
                dirty = 0;
                return 1;
            }
        }
        MSG m;
        int result = GetMessageW(&m, NULL, 0, 0);
        if (result <= 0) return result;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}

int bui_read(int index) { return (unsigned)index < 7 ? state[index] : 0; }

static COLORREF color(int rgb) { return RGB(rgb >> 16, rgb >> 8, rgb); }

void bui_rect(int x, int y, int w, int h, int rgb) {
    RECT r = {x, y, x+w, y+h};
    SetDCBrushColor(canvas, color(rgb));
    FillRect(canvas, &r, GetStockObject(DC_BRUSH));
}

void bui_label(int x, int y, const char *text, int rgb, int size) {
    HFONT font = CreateFontW(-size,0,0,0,size >= 20 ? FW_BOLD : FW_NORMAL,
        0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    HGDIOBJ old = font ? SelectObject(canvas, font) : NULL;
    SetBkMode(canvas, TRANSPARENT);
    SetTextColor(canvas, color(rgb));
    TextOutA(canvas, x, y, text, lstrlenA(text));
    if (old) SelectObject(canvas, old);
    if (font) DeleteObject(font);
}

int bui_present(void) {
    HDC dc = GetDC(window);
    if (!dc) return 0;
    int ok = BitBlt(dc, 0, 0, width, height, canvas, 0, 0, SRCCOPY);
    ReleaseDC(window, dc);
    return ok;
}
