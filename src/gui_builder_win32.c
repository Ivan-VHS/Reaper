#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <stdio.h>
#include <stdlib.h>

#include "reaper/gui_builder_win32.h"

#include <math.h>
#include <string.h>

typedef struct {
    const RguiDocument *document;
    const RguiWin32Options *options;
    HWND window;
    double scale_x;
    double scale_y;
    RECT client;
    RguiRect frames[RGUI_MAX_NODES];
} RguiWin32Session;

static COLORREF to_color(uint32_t rgb) {
    return RGB((BYTE)((rgb >> 16) & 0xffu),
               (BYTE)((rgb >> 8) & 0xffu),
               (BYTE)(rgb & 0xffu));
}

static int draw_utf8_text(HDC dc, const char *text, RECT *frame, UINT format) {
    wchar_t wide_text[RGUI_NODE_TEXT_CAPACITY];
    int converted = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, text, -1,
        wide_text, (int)(sizeof(wide_text) / sizeof(wide_text[0]))
    );
    if (converted <= 0) {
        return DrawTextA(dc, text, -1, frame, format);
    }
    return DrawTextW(dc, wide_text, -1, frame, format);
}

static int is_button_kind(RguiComponentKind kind) {
    const RguiComponentDescriptor *descriptor = rgui_component_find(kind);
    return descriptor != NULL && (descriptor->flags & RGUI_COMPONENT_INTERACTIVE) != 0u;
}

static void draw_document(RguiWin32Session *session, HDC dc) {
    HBRUSH canvas_brush = CreateSolidBrush(to_color(session->options->theme.canvas));
    size_t index;
    FillRect(dc, &session->client, canvas_brush);
    DeleteObject(canvas_brush);
    SetBkMode(dc, TRANSPARENT);
    for (index = 0u; index < session->document->node_count; ++index) {
        const RguiNode *node = &session->document->nodes[index];
        const RguiComponentDescriptor *descriptor = rgui_component_find(node->kind);
        const RguiRect *layout_frame = &session->frames[index];
        RECT frame;
        HBRUSH brush;
        HPEN pen;
        HGDIOBJ previous_brush;
        HGDIOBJ previous_pen;
        char caption[RGUI_NODE_TEXT_CAPACITY];
        if (node->id == session->document->root_id ||
            (node->flags & RGUI_NODE_VISIBLE) == 0u || descriptor == NULL) continue;
        frame.left = (LONG)floor(layout_frame->x * session->scale_x);
        frame.top = (LONG)floor(layout_frame->y * session->scale_y);
        frame.right = (LONG)ceil((layout_frame->x + layout_frame->width) * session->scale_x);
        frame.bottom = (LONG)ceil((layout_frame->y + layout_frame->height) * session->scale_y);
        if (frame.right <= frame.left || frame.bottom <= frame.top) continue;

        brush = CreateSolidBrush(to_color(is_button_kind(node->kind) ?
                                          session->options->theme.accent :
                                          session->options->theme.surface));
        pen = CreatePen(PS_SOLID, 1, to_color(session->options->theme.border));
        previous_brush = SelectObject(dc, brush);
        previous_pen = SelectObject(dc, pen);
        RoundRect(dc, frame.left, frame.top, frame.right, frame.bottom, 8, 8);
        SelectObject(dc, previous_brush);
        SelectObject(dc, previous_pen);
        DeleteObject(brush);
        DeleteObject(pen);

        if (node->text[0] != '\0') {
            (void)snprintf(caption, sizeof(caption), "%s", node->text);
        } else {
            (void)snprintf(caption, sizeof(caption), "%s", descriptor->name);
        }
        SetTextColor(dc, to_color(is_button_kind(node->kind) ?
                                  session->options->theme.button_text :
                                  session->options->theme.text));
        InflateRect(&frame, -8, -4);
        (void)draw_utf8_text(
            dc, caption, &frame,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS
        );
    }
}

static uint32_t hit_test(RguiWin32Session *session, int x, int y) {
    size_t index = session->document->node_count;
    while (index > 1u) {
        const RguiNode *node = &session->document->nodes[--index];
        double left;
        double top;
        double right;
        double bottom;
        if ((node->flags & (RGUI_NODE_VISIBLE | RGUI_NODE_ENABLED)) !=
            (RGUI_NODE_VISIBLE | RGUI_NODE_ENABLED) || !is_button_kind(node->kind)) continue;
        left = session->frames[index].x * session->scale_x;
        top = session->frames[index].y * session->scale_y;
        right = (session->frames[index].x + session->frames[index].width) * session->scale_x;
        bottom = (session->frames[index].y + session->frames[index].height) * session->scale_y;
        if ((double)x >= left && (double)x < right &&
            (double)y >= top && (double)y < bottom) return node->id;
    }
    return 0u;
}

static size_t find_node_index(const RguiDocument *document, uint32_t node_id) {
    size_t index;
    for (index = 0u; index < document->node_count; ++index) {
        if (document->nodes[index].id == node_id) return index;
    }
    return RGUI_MAX_NODES;
}

static int resolve_document_layout(RguiWin32Session *session) {
    unsigned char resolved[RGUI_MAX_NODES] = {0};
    size_t root_index = find_node_index(session->document, session->document->root_id);
    size_t pass;
    size_t index;
    if (root_index == RGUI_MAX_NODES) return 0;
    session->frames[root_index] = (RguiRect){0.0, 0.0,
        session->document->viewport_width, session->document->viewport_height};
    resolved[root_index] = 1u;

    for (pass = 0u; pass < session->document->node_count; ++pass) {
        int progress = 0;
        for (index = 0u; index < session->document->node_count; ++index) {
            const RguiNode *parent = &session->document->nodes[index];
            const RguiComponentDescriptor *descriptor = rgui_component_find(parent->kind);
            RguiLayoutItem children[RGUI_MAX_NODES];
            size_t child_count = 0u;
            size_t child_index;
            if (resolved[index] == 0u) continue;
            if (descriptor == NULL) return 0;
            if ((descriptor->flags & RGUI_COMPONENT_CONTAINER) == 0u) continue;
            if (rgui_layout_children(session->document, parent->id,
                                     &session->frames[index], children,
                                     RGUI_MAX_NODES, &child_count) != RGUI_STATUS_OK) {
                return 0;
            }
            for (child_index = 0u; child_index < child_count; ++child_index) {
                size_t node_index = find_node_index(session->document, children[child_index].id);
                if (node_index == RGUI_MAX_NODES) return 0;
                if (resolved[node_index] == 0u) {
                    session->frames[node_index] = children[child_index].frame;
                    resolved[node_index] = 1u;
                    progress = 1;
                }
            }
        }
        if (!progress) break;
    }
    for (index = 0u; index < session->document->node_count; ++index) {
        if (resolved[index] == 0u) return 0;
    }
    return 1;
}

static const RguiNode *find_node(const RguiDocument *document, uint32_t node_id) {
    size_t index;
    for (index = 0u; index < document->node_count; ++index) {
        if (document->nodes[index].id == node_id) return &document->nodes[index];
    }
    return NULL;
}

static LRESULT CALLBACK rgui_window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    RguiWin32Session *session = (RguiWin32Session *)GetWindowLongPtrA(window, GWLP_USERDATA);
    if (message == WM_NCCREATE) {
        const CREATESTRUCTA *create = (const CREATESTRUCTA *)lparam;
        session = (RguiWin32Session *)create->lpCreateParams;
        session->window = window;
        SetWindowLongPtrA(window, GWLP_USERDATA, (LONG_PTR)session);
    }
    if (session == NULL) return DefWindowProcA(window, message, wparam, lparam);
    switch (message) {
        case WM_SIZE: {
            RECT client;
            if (GetClientRect(window, &client)) {
                session->client = client;
                session->scale_x = (double)(client.right - client.left) /
                                   session->document->viewport_width;
                session->scale_y = (double)(client.bottom - client.top) /
                                   session->document->viewport_height;
                InvalidateRect(window, NULL, FALSE);
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(window, &paint);
            draw_document(session, dc);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_LBUTTONUP: {
            uint32_t node_id = hit_test(session, GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
            const RguiNode *node = find_node(session->document, node_id);
            if (node != NULL && node->on_click[0] != '\0' && session->options->on_action != NULL) {
                (void)session->options->on_action(session->options->context, node->id,
                                                  node->on_click, node->event_message);
            }
            return 0;
        }
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE) {
                DestroyWindow(window);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

int rgui_win32_run(const RguiDocument *document, const RguiWin32Options *options) {
    static const char class_name[] = "ReaperGuiBuilderNativeWindowV1";
    WNDCLASSA window_class;
    HINSTANCE instance = GetModuleHandleA(NULL);
    RguiWin32Session session;
    RECT window_rect;
    HWND window;
    MSG message;
    int result;

    if (document == NULL || options == NULL || options->title == NULL ||
        options->struct_size != (uint32_t)sizeof(*options) ||
        (options->resizable != 0u && options->resizable != 1u) ||
        rgui_document_validate(document) != RGUI_STATUS_OK ||
        rgui_native_theme_validate(&options->theme) != RGUI_NATIVE_STATUS_OK) {
        return 2;
    }
    if (document->viewport_width > 16384.0 || document->viewport_height > 16384.0 ||
        document->viewport_width < 1.0 || document->viewport_height < 1.0) return 2;

    memset(&session, 0, sizeof(session));
    session.document = document;
    session.options = options;
    session.scale_x = 1.0;
    session.scale_y = 1.0;
    if (!resolve_document_layout(&session)) return 4;

    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = rgui_window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorA(NULL, IDC_ARROW);
    window_class.hbrBackground = NULL;
    window_class.lpszClassName = class_name;
    if (RegisterClassA(&window_class) == 0u && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return 3;
    }

    SetRect(&window_rect, 0, 0, (LONG)document->viewport_width,
            (LONG)document->viewport_height);
    {
        DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        if (options->resizable != 0u) style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
        if (!AdjustWindowRect(&window_rect, style, FALSE)) return 3;
        window = CreateWindowExA(0u, class_name, options->title, style,
                                 CW_USEDEFAULT, CW_USEDEFAULT,
                                 window_rect.right - window_rect.left,
                                 window_rect.bottom - window_rect.top,
                                 NULL, NULL, instance, &session);
    }
    if (window == NULL) return 3;
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);

    while ((result = GetMessageA(&message, NULL, 0u, 0u)) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    if (IsWindow(window)) DestroyWindow(window);
    if (result < 0) return 4;
    return (int)message.wParam;
}
