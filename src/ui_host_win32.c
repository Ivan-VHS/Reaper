#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "reaper/ui_host_win32.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_UI_WIN32_MAX_EDGE 16384u
#define REAPER_UI_WIN32_MAX_BYTES (256u * 1024u * 1024u)
#define REAPER_UI_WIN32_MAX_DAMAGE 64u
#define REAPER_UI_WIN32_CLASS L"ReaperUiRuntimeWindowV1"

struct ReaperUiWin32Host {
    HWND window;
    ReaperUiWin32Callbacks callbacks;
    void *context;
    int closed;
};

static LRESULT CALLBACK reaper_window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

static INIT_ONCE class_once = INIT_ONCE_STATIC_INIT;
static ATOM class_atom;

static BOOL CALLBACK register_window_class(PINIT_ONCE once, PVOID parameter, PVOID *context) {
    WNDCLASSEXW descriptor;
    (void)once; (void)parameter; (void)context;
    memset(&descriptor, 0, sizeof descriptor);
    descriptor.cbSize = sizeof descriptor;
    descriptor.style = CS_HREDRAW | CS_VREDRAW;
    descriptor.lpfnWndProc = reaper_window_proc;
    descriptor.hInstance = GetModuleHandleW(NULL);
    descriptor.hCursor = LoadCursorW(NULL, IDC_ARROW);
    descriptor.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    descriptor.lpszClassName = REAPER_UI_WIN32_CLASS;
    class_atom = RegisterClassExW(&descriptor);
    if (class_atom == 0 && GetLastError() == ERROR_CLASS_ALREADY_EXISTS) class_atom = 1;
    return class_atom != 0;
}

static wchar_t *utf8_to_wide(const char *text) {
    int count;
    wchar_t *wide;
    if (text == NULL) text = "Reaper UI";
    count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0);
    if (count <= 0) return NULL;
    wide = (wchar_t *)calloc((size_t)count, sizeof *wide);
    if (wide == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide, count) != count) {
        free(wide); return NULL;
    }
    return wide;
}

static uint32_t modifiers_from_state(WPARAM keys) {
    uint32_t result = 0u;
    if ((GetKeyState(VK_SHIFT) & 0x8000) != 0) result |= 1u;
    if ((GetKeyState(VK_CONTROL) & 0x8000) != 0) result |= 2u;
    if ((GetKeyState(VK_MENU) & 0x8000) != 0) result |= 4u;
    if ((keys & MK_LBUTTON) != 0u) result |= 8u;
    if ((keys & MK_RBUTTON) != 0u) result |= 16u;
    return result;
}

static LRESULT CALLBACK reaper_window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    ReaperUiWin32Host *host = (ReaperUiWin32Host *)GetWindowLongPtrW(window, GWLP_USERDATA);
    if (message == WM_NCCREATE) {
        const CREATESTRUCTW *creation = (const CREATESTRUCTW *)lparam;
        host = (ReaperUiWin32Host *)creation->lpCreateParams;
        SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR)host);
        if (host != NULL) host->window = window;
    }
    if (host == NULL) return DefWindowProcW(window, message, wparam, lparam);
    switch (message) {
        case WM_SIZE:
            if (host->callbacks.resized != NULL)
                host->callbacks.resized(host->context, (uint32_t)LOWORD(lparam), (uint32_t)HIWORD(lparam));
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(window, &paint);
            if (host->callbacks.exposed != NULL) {
                ReaperUiRect region = {(double)paint.rcPaint.left, (double)paint.rcPaint.top,
                    (double)(paint.rcPaint.right - paint.rcPaint.left),
                    (double)(paint.rcPaint.bottom - paint.rcPaint.top)};
                host->callbacks.exposed(host->context, &region);
            }
            EndPaint(window, &paint);
            (void)dc;
            return 0;
        }
        case WM_MOUSEMOVE:
            if (host->callbacks.pointer != NULL)
                host->callbacks.pointer(host->context, 0u, (double)(short)LOWORD(lparam),
                    (double)(short)HIWORD(lparam), 0u, modifiers_from_state(wparam));
            return 0;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            if (host->callbacks.pointer != NULL) {
                uint32_t button = (message == WM_LBUTTONDOWN || message == WM_LBUTTONUP) ? 1u :
                                  (message == WM_RBUTTONDOWN || message == WM_RBUTTONUP) ? 2u : 3u;
                uint32_t kind = (message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN ||
                                 message == WM_MBUTTONDOWN) ? 1u : 2u;
                host->callbacks.pointer(host->context, kind, (double)(short)LOWORD(lparam),
                    (double)(short)HIWORD(lparam), button, modifiers_from_state(wparam));
            }
            return 0;
        case WM_KEYDOWN:
            if (host->callbacks.key != NULL)
                host->callbacks.key(host->context, (uint32_t)wparam, modifiers_from_state(wparam));
            return 0;
        case WM_CHAR:
            if (host->callbacks.key != NULL)
                host->callbacks.key(host->context, (uint32_t)wparam, modifiers_from_state(wparam));
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            host->closed = 1;
            if (host->callbacks.closed != NULL) host->callbacks.closed(host->context);
            return 0;
        default:
            return DefWindowProcW(window, message, wparam, lparam);
    }
}

ReaperUiWin32Result reaper_ui_win32_host_create(const char *title, uint32_t width,
                                                 uint32_t height,
                                                 const ReaperUiWin32Callbacks *callbacks,
                                                 void *context, ReaperUiWin32Host **out_host) {
    ReaperUiWin32Host *host;
    wchar_t *wide_title;
    RECT rectangle = {0, 0, (LONG)width, (LONG)height};
    DWORD style = WS_OVERLAPPEDWINDOW;
    if (out_host == NULL || callbacks == NULL || width == 0u || height == 0u ||
        width > REAPER_UI_WIN32_MAX_EDGE || height > REAPER_UI_WIN32_MAX_EDGE)
        return REAPER_UI_WIN32_INVALID_ARGUMENT;
    *out_host = NULL;
    if (!InitOnceExecuteOnce(&class_once, register_window_class, NULL, NULL))
        return REAPER_UI_WIN32_SYSTEM_ERROR;
    host = (ReaperUiWin32Host *)calloc(1u, sizeof *host);
    if (host == NULL) return REAPER_UI_WIN32_CAPACITY_EXCEEDED;
    host->callbacks = *callbacks;
    host->context = context;
    wide_title = utf8_to_wide(title);
    if (wide_title == NULL) { free(host); return REAPER_UI_WIN32_INVALID_ARGUMENT; }
    (void)AdjustWindowRectEx(&rectangle, style, FALSE, 0u);
    host->window = CreateWindowExW(0u, REAPER_UI_WIN32_CLASS, wide_title, style,
        CW_USEDEFAULT, CW_USEDEFAULT, rectangle.right - rectangle.left,
        rectangle.bottom - rectangle.top, NULL, NULL, GetModuleHandleW(NULL), host);
    free(wide_title);
    if (host->window == NULL) { free(host); return REAPER_UI_WIN32_SYSTEM_ERROR; }
    ShowWindow(host->window, SW_SHOW);
    UpdateWindow(host->window);
    *out_host = host;
    return REAPER_UI_WIN32_OK;
}

void reaper_ui_win32_host_destroy(ReaperUiWin32Host *host) {
    if (host == NULL) return;
    if (host->window != NULL && IsWindow(host->window)) DestroyWindow(host->window);
    free(host);
}

ReaperUiWin32Result reaper_ui_win32_host_pump(ReaperUiWin32Host *host,
                                               size_t maximum_messages,
                                               size_t *out_processed) {
    MSG message;
    size_t processed = 0u;
    if (host == NULL || out_processed == NULL) return REAPER_UI_WIN32_INVALID_ARGUMENT;
    while (processed < maximum_messages && PeekMessageW(&message, NULL, 0u, 0u, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            host->closed = 1;
            if (host->callbacks.closed != NULL) host->callbacks.closed(host->context);
            ++processed;
            break;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
        ++processed;
    }
    *out_processed = processed;
    return REAPER_UI_WIN32_OK;
}

static int region_bounds(const ReaperUiRect *region, uint32_t width, uint32_t height,
                         int *x, int *y, int *w, int *h) {
    double l, t, r, b;
    if (region == NULL || !isfinite(region->x) || !isfinite(region->y) ||
        !isfinite(region->width) || !isfinite(region->height) ||
        region->width <= 0.0 || region->height <= 0.0) return 0;
    l = floor(region->x); t = floor(region->y);
    r = ceil(region->x + region->width); b = ceil(region->y + region->height);
    if (l < 0.0) l = 0.0;
    if (t < 0.0) t = 0.0;
    if (r > width) r = width;
    if (b > height) b = height;
    if (r <= l || b <= t) return 0;
    *x = (int)l; *y = (int)t; *w = (int)(r-l); *h = (int)(b-t);
    return 1;
}

ReaperUiWin32Result reaper_ui_win32_host_invalidate(ReaperUiWin32Host *host,
                                                     const ReaperUiRect *region) {
    RECT rect;
    int x, y, w, h;
    if (host == NULL || !region_bounds(region, REAPER_UI_WIN32_MAX_EDGE,
        REAPER_UI_WIN32_MAX_EDGE, &x, &y, &w, &h)) return REAPER_UI_WIN32_INVALID_ARGUMENT;
    rect.left = x; rect.top = y; rect.right = x+w; rect.bottom = y+h;
    return InvalidateRect(host->window, &rect, FALSE) ? REAPER_UI_WIN32_OK : REAPER_UI_WIN32_SYSTEM_ERROR;
}

ReaperUiWin32Result reaper_ui_win32_host_present_rgba8(ReaperUiWin32Host *host,
                                                        const uint8_t *pixels,
                                                        uint32_t width, uint32_t height,
                                                        size_t stride,
                                                        const ReaperUiRect *dirty_regions,
                                                        size_t dirty_count) {
    BITMAPINFO info;
    size_t row_bytes, total_bytes, index;
    ReaperUiRect full = {0.0, 0.0, (double)width, (double)height};
    HDC dc;
    if (host == NULL || pixels == NULL || width == 0u || height == 0u ||
        width > REAPER_UI_WIN32_MAX_EDGE || height > REAPER_UI_WIN32_MAX_EDGE ||
        dirty_count > REAPER_UI_WIN32_MAX_DAMAGE ||
        (dirty_count != 0u && dirty_regions == NULL) ||
        (size_t)width > SIZE_MAX / 4u) return REAPER_UI_WIN32_INVALID_ARGUMENT;
    row_bytes = (size_t)width * 4u;
    if (stride < row_bytes || stride > SIZE_MAX / height) return REAPER_UI_WIN32_INVALID_ARGUMENT;
    total_bytes = stride * height;
    if (total_bytes > REAPER_UI_WIN32_MAX_BYTES) return REAPER_UI_WIN32_CAPACITY_EXCEEDED;
    memset(&info, 0, sizeof info);
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biPlanes = 1u;
    info.bmiHeader.biBitCount = 32u;
    info.bmiHeader.biCompression = BI_RGB;
    dc = GetDC(host->window);
    if (dc == NULL) return REAPER_UI_WIN32_SYSTEM_ERROR;
    for (index = 0u; index < (dirty_count == 0u ? 1u : dirty_count); ++index) {
        const ReaperUiRect *region = dirty_count == 0u ? &full : &dirty_regions[index];
        int x, y, w, h;
        uint8_t *bgra;
        size_t bytes, row;
        int px, py;
        if (!region_bounds(region, width, height, &x, &y, &w, &h)) continue;
        row = (size_t)w * 4u;
        bytes = row * (size_t)h;
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        bgra = (uint8_t *)malloc(bytes);
        if (bgra == NULL) { ReleaseDC(host->window, dc); return REAPER_UI_WIN32_CAPACITY_EXCEEDED; }
        for (py = 0; py < h; ++py) for (px = 0; px < w; ++px) {
            const uint8_t *src = pixels + (size_t)(y+py) * stride + (size_t)(x+px) * 4u;
            uint8_t *dst = bgra + (size_t)py * row + (size_t)px * 4u;
            dst[0] = src[2]; dst[1] = src[1]; dst[2] = src[0]; dst[3] = src[3];
        }
        if (StretchDIBits(dc, x, y, w, h, 0, 0, w, h, bgra, &info,
                          DIB_RGB_COLORS, SRCCOPY) == GDI_ERROR) {
            free(bgra); ReleaseDC(host->window, dc); return REAPER_UI_WIN32_SYSTEM_ERROR;
        }
        free(bgra);
    }
    ReleaseDC(host->window, dc);
    return REAPER_UI_WIN32_OK;
}

uintptr_t reaper_ui_win32_host_native_window(const ReaperUiWin32Host *host) {
    return host == NULL ? (uintptr_t)0 : (uintptr_t)host->window;
}

const char *reaper_ui_win32_result_name(ReaperUiWin32Result result) {
    switch (result) {
        case REAPER_UI_WIN32_OK: return "ok";
        case REAPER_UI_WIN32_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_UI_WIN32_SYSTEM_ERROR: return "system-error";
        case REAPER_UI_WIN32_CAPACITY_EXCEEDED: return "capacity-exceeded";
        default: return "unknown";
    }
}
