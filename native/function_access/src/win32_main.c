#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "ivh/function_access.h"

enum {
    ID_SEARCH = 1001,
    ID_RESULTS = 1002,
    ID_DETAILS = 1003
};

static HWND g_search;
static HWND g_results;
static HWND g_details;

static int utf8_to_wide(const char *source, wchar_t *destination, int capacity)
{
    if (source == NULL || destination == NULL || capacity <= 0) {
        return 0;
    }
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source, -1,
                               destination, capacity);
}

static int wide_to_utf8(const wchar_t *source, char *destination, int capacity)
{
    if (source == NULL || destination == NULL || capacity <= 0) {
        return 0;
    }
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, source, -1,
                               destination, capacity, NULL, NULL);
}

static void show_selected(void)
{
    const LRESULT selected = SendMessageW(g_results, LB_GETCURSEL, 0, 0);
    LRESULT stored_index;
    size_t count;
    const fa_item *items = fa_registry_items(&count);
    const fa_item *item;
    char text[4096];
    wchar_t wide_text[4096];

    if (selected == LB_ERR) {
        return;
    }
    stored_index = SendMessageW(g_results, LB_GETITEMDATA,
                                (WPARAM)selected, 0);
    if (stored_index == LB_ERR || (size_t)stored_index >= count) {
        return;
    }

    item = &items[(size_t)stored_index];
    (void)snprintf(text, sizeof(text),
        "FUNCTION: %s\r\n"
        "AREA: %s\r\n"
        "MATURITY: %s\r\n"
        "ROUTE: %s\r\n"
        "ENTRY POINT: %s\r\n\r\n"
        "BOUNDARY / LIMITATION:\r\n%s\r\n\r\n"
        "The catalogue reports an existing route. It does not execute a "
        "backend without a tested C action adapter.",
        item->name, item->area, fa_status_name(item->status),
        fa_route_name(item->route), item->entry_point, item->boundary);

    if (utf8_to_wide(text, wide_text,
                     (int)(sizeof(wide_text) / sizeof(wide_text[0]))) > 0) {
        SetWindowTextW(g_details, wide_text);
    }
}

static void refresh_results(void)
{
    wchar_t wide_query[256];
    char query[1024];
    const fa_item *matches[256];
    const size_t found;
    const size_t visible = (size_t)(sizeof(matches) / sizeof(matches[0]));
    size_t index;

    GetWindowTextW(g_search, wide_query,
                   (int)(sizeof(wide_query) / sizeof(wide_query[0])));
    if (!wide_to_utf8(wide_query, query, (int)sizeof(query))) {
        query[0] = '\0';
    }

    SendMessageW(g_results, LB_RESETCONTENT, 0, 0);
    found = fa_registry_find_matches(query, matches, visible);
    for (index = 0u; index < found && index < visible; ++index) {
        char line[1024];
        wchar_t wide_line[1024];
        const fa_item *item = matches[index];
        LRESULT row;

        (void)snprintf(line, sizeof(line), "%s  [%s]  %s",
                       item->id, fa_status_name(item->status), item->name);
        if (!utf8_to_wide(line, wide_line,
                          (int)(sizeof(wide_line) / sizeof(wide_line[0])))) {
            continue;
        }
        row = SendMessageW(g_results, LB_ADDSTRING, 0,
                           (LPARAM)wide_line);
        if (row != LB_ERR && row != LB_ERRSPACE) {
            const fa_item *all_items;
            size_t all_count;
            size_t item_index;
            all_items = fa_registry_items(&all_count);
            for (item_index = 0u; item_index < all_count; ++item_index) {
                if (&all_items[item_index] == item) {
                    SendMessageW(g_results, LB_SETITEMDATA,
                                 (WPARAM)row, (LPARAM)item_index);
                    break;
                }
            }
        }
    }

    if (found > visible) {
        wchar_t note[128];
        (void)swprintf(note, sizeof(note) / sizeof(note[0]),
                       L"Showing first %zu of %zu matches", visible, found);
        SetWindowTextW(g_details, note);
    } else if (found == 0u) {
        SetWindowTextW(g_details, L"No matching functions.");
    } else {
        SendMessageW(g_results, LB_SETCURSEL, 0, 0);
        show_selected();
    }
}

static void layout_controls(HWND window)
{
    RECT client;
    int width;
    int height;
    int left_width;

    GetClientRect(window, &client);
    width = client.right - client.left;
    height = client.bottom - client.top;
    left_width = width * 52 / 100;

    MoveWindow(g_search, 16, 16, width - 32, 30, TRUE);
    MoveWindow(g_results, 16, 58, left_width - 24, height - 74, TRUE);
    MoveWindow(g_details, left_width, 58, width - left_width - 16,
               height - 74, TRUE);
}

static LRESULT CALLBACK window_proc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE: {
        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        g_search = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
            0, 0, 10, 10, window, (HMENU)(INT_PTR)ID_SEARCH,
            GetModuleHandleW(NULL), NULL);
        g_results = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
            LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
            0, 0, 10, 10, window, (HMENU)(INT_PTR)ID_RESULTS,
            GetModuleHandleW(NULL), NULL);
        g_details = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
            ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            0, 0, 10, 10, window, (HMENU)(INT_PTR)ID_DETAILS,
            GetModuleHandleW(NULL), NULL);
        if (g_search == NULL || g_results == NULL || g_details == NULL) {
            return -1;
        }
        SendMessageW(g_search, WM_SETFONT, (WPARAM)font, TRUE);
        SendMessageW(g_results, WM_SETFONT, (WPARAM)font, TRUE);
        SendMessageW(g_details, WM_SETFONT, (WPARAM)font, TRUE);
        SetWindowTextW(g_search, L"Search by function id, name or area...");
        refresh_results();
        return 0;
    }
    case WM_SIZE:
        if (g_search != NULL && g_results != NULL && g_details != NULL) {
            layout_controls(window);
        }
        return 0;
    case WM_COMMAND:
        if (LOWORD(wparam) == ID_SEARCH && HIWORD(wparam) == EN_CHANGE) {
            refresh_results();
            return 0;
        }
        if (LOWORD(wparam) == ID_RESULTS &&
            (HIWORD(wparam) == LBN_SELCHANGE ||
             HIWORD(wparam) == LBN_DBLCLK)) {
            show_selected();
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous,
                   LPSTR command_line, int show_command)
{
    WNDCLASSW window_class;
    HWND window;
    MSG message;
    (void)previous;
    (void)command_line;

    if (!fa_registry_validate()) {
        MessageBoxW(NULL, L"The function registry failed validation.",
                    L"Function Access", MB_ICONERROR | MB_OK);
        return 2;
    }

    ZeroMemory(&window_class, sizeof(window_class));
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = L"IVHFunctionAccessWindow";
    if (RegisterClassW(&window_class) == 0) {
        return 2;
    }

    window = CreateWindowExW(0, window_class.lpszClassName,
        L"Function Access // Native C11",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        1120, 760, NULL, NULL, instance, NULL);
    if (window == NULL) {
        return 2;
    }
    ShowWindow(window, show_command);
    UpdateWindow(window);

    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return (int)message.wParam;
}
