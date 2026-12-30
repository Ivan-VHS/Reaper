#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#define COBJMACROS

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <richedit.h>
#include <shobjidl.h>

#include "reaper/studio_shell.h"
#include "reaper/lexer.h"
#include "reaper/studio_theme.h"
#include "reaper/studio_spatial_renderer.h"

#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define APP_CLASS_NAME L"ReaperStudioNativeShell"
#define APP_TITLE L"Clo Reaper Studio"
#define APP_MAX_PATH 32768u
#define APP_MAX_SOURCE_BYTES (16u * 1024u * 1024u)
#define APP_MAX_OUTPUT_BYTES (2u * 1024u * 1024u)
#define WM_ENGINE_FINISHED (WM_APP + 17u)
#define PROJECT_TREE_ENTRY_LIMIT 2000u
#define PROJECT_TREE_MAX_DEPTH 4u
#define ID_SPATIAL_REFRESH_TIMER 3002u

#define ID_FILE_NEW 1000
#define ID_FILE_OPEN 1001
#define ID_FILE_SAVE 1002
#define ID_FILE_SAVE_AS 1003
#define ID_FILE_EXIT 1004
#define ID_PROJECT_OPEN_FOLDER 1301
#define ID_STUDIO_COMMAND_CENTER 1401
#define ID_EDIT_UNDO 1101
#define ID_EDIT_REDO 1102
#define ID_EDIT_FORMAT 1103
#define ID_RUN_CHECK 1201
#define ID_RUN_START 1202
#define ID_RUN_STOP 1203

#define ID_BUTTON_OPEN 2001
#define ID_BUTTON_SAVE 2002
#define ID_BUTTON_CHECK 2003
#define ID_BUTTON_RUN 2004
#define ID_BUTTON_FORMAT 2005
#define ID_BUTTON_FOLDER 2006
#define ID_BUTTON_STOP 2007
#define ID_PROJECT_TREE 2101
#define ID_EDITOR 2102
#define ID_OUTPUT 2103
#define ID_INSPECTOR 2104
#define ID_STATUS 2105
#define IDR_CLO_REAPER_SPATIAL_SCENE 3201

#define COLOR_BG RGB(REAPER_STUDIO_BG_R, REAPER_STUDIO_BG_G, REAPER_STUDIO_BG_B)
#define COLOR_PANEL RGB(REAPER_STUDIO_PANEL_R, REAPER_STUDIO_PANEL_G, REAPER_STUDIO_PANEL_B)
#define COLOR_PANEL_ELEVATED RGB(REAPER_STUDIO_RAISED_R, REAPER_STUDIO_RAISED_G, REAPER_STUDIO_RAISED_B)
#define COLOR_BORDER RGB(REAPER_STUDIO_BORDER_R, REAPER_STUDIO_BORDER_G, REAPER_STUDIO_BORDER_B)
#define COLOR_TEXT RGB(REAPER_STUDIO_TEXT_R, REAPER_STUDIO_TEXT_G, REAPER_STUDIO_TEXT_B)
#define COLOR_MUTED RGB(REAPER_STUDIO_MUTED_R, REAPER_STUDIO_MUTED_G, REAPER_STUDIO_MUTED_B)
#define COLOR_ACCENT RGB(REAPER_STUDIO_ACCENT_R, REAPER_STUDIO_ACCENT_G, REAPER_STUDIO_ACCENT_B)

static HINSTANCE g_instance;
static HBRUSH g_background_brush;
static HBRUSH g_panel_brush;
static HBRUSH g_elevated_brush;
static HFONT g_ui_font;
static HFONT g_editor_font;
static HMODULE g_richedit_module;
static int g_com_initialized;

typedef struct {
    HWND window;
    HWND project_tree;
    HWND editor;
    HWND output;
    HWND inspector;
    HWND status;
    HWND open_button;
    HWND save_button;
    HWND check_button;
    HWND run_button;
    HWND format_button;
    HWND folder_button;
    HWND stop_button;
    HANDLE runtime_cancel_event;
    HANDLE runtime_thread;
    wchar_t current_file[APP_MAX_PATH];
    wchar_t project_root[APP_MAX_PATH];
    uint64_t revision;
    int dirty;
    int loading;
    int running;
    int close_when_finished;
    double pointer_x;
    double pointer_y;
    int window_active;
    int reduced_motion;
    int show_project_tree;
    int show_inspector;
    ReaperStudioSpatialRenderer *spatial_renderer;
} StudioWindow;

typedef struct {
    HWND window;
    wchar_t file_path[APP_MAX_PATH];
    uint64_t revision;
    int check_only;
    HANDLE cancel_event;
} EngineWork;

typedef struct {
    char *output;
    size_t length;
    uint64_t revision;
    DWORD exit_code;
    int check_only;
    int cancelled;
} EngineResult;

static StudioWindow g_studio;
static ReaperStudioSpatialManifest g_spatial_manifest;
static int g_spatial_manifest_valid;

static int load_spatial_manifest_resource(void) {
    HRSRC resource = FindResourceW(g_instance,
        MAKEINTRESOURCEW(IDR_CLO_REAPER_SPATIAL_SCENE), RT_RCDATA);
    HGLOBAL loaded;
    DWORD size;
    const char *bytes;
    if (resource == NULL) return 0;
    loaded = LoadResource(g_instance, resource);
    if (loaded == NULL) return 0;
    size = SizeofResource(g_instance, resource);
    if (size == 0u || size > 65536u) return 0;
    bytes = (const char *)LockResource(loaded);
    if (bytes == NULL) return 0;
    return reaper_studio_spatial_manifest_parse(bytes, (size_t)size,
                                                &g_spatial_manifest);
}

static void update_spatial_pointer(void) {
    POINT point;
    RECT client;
    if (g_studio.window == NULL || !GetCursorPos(&point) ||
        !ScreenToClient(g_studio.window, &point) ||
        !GetClientRect(g_studio.window, &client)) return;
    if (client.right <= client.left || client.bottom <= client.top) return;
    g_studio.pointer_x = (double)point.x / (double)(client.right - client.left);
    g_studio.pointer_y = (double)point.y / (double)(client.bottom - client.top);
    if (g_studio.pointer_x < 0.0) g_studio.pointer_x = 0.0;
    if (g_studio.pointer_x > 1.0) g_studio.pointer_x = 1.0;
    if (g_studio.pointer_y < 0.0) g_studio.pointer_y = 0.0;
    if (g_studio.pointer_y > 1.0) g_studio.pointer_y = 1.0;
    InvalidateRect(g_studio.window, NULL, TRUE);
}

static LRESULT CALLBACK spatial_input_subclass_proc(
    HWND control, UINT message, WPARAM wparam, LPARAM lparam,
    UINT_PTR subclass_id, DWORD_PTR reference_data) {
    (void)wparam;
    (void)lparam;
    (void)subclass_id;
    (void)reference_data;
    if (message == WM_MOUSEMOVE) {
        TRACKMOUSEEVENT tracking;
        update_spatial_pointer();
        ZeroMemory(&tracking, sizeof tracking);
        tracking.cbSize = sizeof tracking;
        tracking.dwFlags = TME_LEAVE;
        tracking.hwndTrack = control;
        (void)TrackMouseEvent(&tracking);
    } else if (message == WM_MOUSELEAVE) {
        update_spatial_pointer();
    } else if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(control, spatial_input_subclass_proc, 1u);
    }
    return DefSubclassProc(control, message, wparam, lparam);
}

static void render_spatial_backdrop(HDC dc) {
    RECT client;
    BITMAPINFO bitmap;
    uint32_t width, height, render_width, render_height;
    uint32_t divisor;
    ReaperStudioSpatialFrame frame;
    ReaperStudioSpatialRenderResult result;
    const uint32_t *pixels;
    if (dc == NULL || g_studio.window == NULL ||
        !GetClientRect(g_studio.window, &client)) return;
    if (client.right <= client.left || client.bottom <= client.top) return;
    width = (uint32_t)(client.right - client.left);
    height = (uint32_t)(client.bottom - client.top);
    divisor = 2u;
    if (width / divisor > REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE ||
        height / divisor > REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE) {
        uint32_t by_width = (width + REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE - 1u) /
                           REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE;
        uint32_t by_height = (height + REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE - 1u) /
                             REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE;
        divisor = by_width > by_height ? by_width : by_height;
        if (divisor < 2u) divisor = 2u;
    }
    render_width = (width + divisor - 1u) / divisor;
    render_height = (height + divisor - 1u) / divisor;
    if (render_width == 0u) render_width = 1u;
    if (render_height == 0u) render_height = 1u;
    if (g_studio.spatial_renderer == NULL) {
        result = reaper_studio_spatial_renderer_create(
            render_width, render_height, &g_studio.spatial_renderer);
        if (result != REAPER_STUDIO_SPATIAL_RENDER_OK) {
            FillRect(dc, &client, g_background_brush);
            return;
        }
        if (g_spatial_manifest_valid &&
            reaper_studio_spatial_renderer_set_manifest(
                g_studio.spatial_renderer, &g_spatial_manifest) !=
                REAPER_STUDIO_SPATIAL_RENDER_OK) {
            reaper_studio_spatial_renderer_destroy(g_studio.spatial_renderer);
            g_studio.spatial_renderer = NULL;
            FillRect(dc, &client, g_background_brush);
            return;
        }
    } else if (reaper_studio_spatial_renderer_width(g_studio.spatial_renderer) != render_width ||
               reaper_studio_spatial_renderer_height(g_studio.spatial_renderer) != render_height) {
        result = reaper_studio_spatial_renderer_resize(
            g_studio.spatial_renderer, render_width, render_height);
        if (result != REAPER_STUDIO_SPATIAL_RENDER_OK) {
            FillRect(dc, &client, g_background_brush);
            return;
        }
    }
    frame.time_seconds = (double)GetTickCount() / 1000.0;
    frame.pointer_x = g_studio.pointer_x;
    frame.pointer_y = g_studio.pointer_y;
    frame.window_focused = g_studio.window_active;
    frame.reduced_motion = g_studio.reduced_motion;
    frame.show_project_tree = g_studio.show_project_tree;
    frame.show_inspector = g_studio.show_inspector;
    result = reaper_studio_spatial_renderer_render(g_studio.spatial_renderer, &frame);
    if (result != REAPER_STUDIO_SPATIAL_RENDER_OK) {
        FillRect(dc, &client, g_background_brush);
        return;
    }
    pixels = reaper_studio_spatial_renderer_pixels(g_studio.spatial_renderer);
    if (pixels == NULL) {
        FillRect(dc, &client, g_background_brush);
        return;
    }
    ZeroMemory(&bitmap, sizeof bitmap);
    bitmap.bmiHeader.biSize = sizeof bitmap.bmiHeader;
    bitmap.bmiHeader.biWidth = (LONG)render_width;
    bitmap.bmiHeader.biHeight = -(LONG)render_height;
    bitmap.bmiHeader.biPlanes = 1u;
    bitmap.bmiHeader.biBitCount = 32u;
    bitmap.bmiHeader.biCompression = BI_RGB;
    SetStretchBltMode(dc, HALFTONE);
    (void)SetBrushOrgEx(dc, 0, 0, NULL);
    (void)StretchDIBits(dc, 0, 0, (int)width, (int)height,
        0, 0, (int)render_width, (int)render_height,
        pixels, &bitmap, DIB_RGB_COLORS, SRCCOPY);
}

static void set_status(const wchar_t *message) {
    if (g_studio.status != NULL) SetWindowTextW(g_studio.status, message);
}

static void update_window_title(void) {
    wchar_t title[APP_MAX_PATH + 96u];
    const wchar_t *file_name = g_studio.current_file[0] != L'\0'
        ? wcsrchr(g_studio.current_file, L'\\') : NULL;
    file_name = file_name != NULL ? file_name + 1 :
        (g_studio.current_file[0] != L'\0' ? g_studio.current_file : L"Untitled.rpr");
    swprintf(title, sizeof title / sizeof title[0], L"%ls%ls - %ls",
             g_studio.dirty ? L"* " : L"", file_name, APP_TITLE);
    SetWindowTextW(g_studio.window, title);
}

static int utf8_to_wide(const char *source, size_t source_length,
                        wchar_t **destination, size_t *wide_length) {
    int required;
    wchar_t *buffer;
    if (source == NULL || destination == NULL || wide_length == NULL ||
        source_length > (size_t)INT_MAX) return 0;
    *destination = NULL;
    *wide_length = 0u;
    if (source_length == 0u) {
        buffer = (wchar_t *)malloc(sizeof *buffer);
        if (buffer == NULL) return 0;
        buffer[0] = L'\0';
        *destination = buffer;
        return 1;
    }
    required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source,
                                   (int)source_length, NULL, 0);
    if (required <= 0) return 0;
    if ((size_t)required > SIZE_MAX / sizeof *buffer - 1u) return 0;
    buffer = (wchar_t *)malloc(((size_t)required + 1u) * sizeof *buffer);
    if (buffer == NULL) return 0;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source,
                            (int)source_length, buffer, required) != required) {
        free(buffer);
        return 0;
    }
    buffer[required] = L'\0';
    *destination = buffer;
    *wide_length = (size_t)required;
    return 1;
}

static int wide_to_utf8(const wchar_t *source, size_t source_length,
                        char **destination, size_t *byte_length) {
    int required;
    char *buffer;
    if (source == NULL || destination == NULL || byte_length == NULL ||
        source_length > (size_t)INT_MAX) return 0;
    *destination = NULL;
    *byte_length = 0u;
    required = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, source,
                                   (int)source_length, NULL, 0, NULL, NULL);
    if (required < 0 || (required == 0 && source_length != 0u)) return 0;
    buffer = (char *)malloc((size_t)required + 1u);
    if (buffer == NULL) return 0;
    if (required > 0 && WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
            source, (int)source_length, buffer, required, NULL, NULL) != required) {
        free(buffer);
        return 0;
    }
    buffer[required] = '\0';
    *destination = buffer;
    *byte_length = (size_t)required;
    return 1;
}

static void append_output_wide(const wchar_t *message) {
    size_t current_length;
    size_t append_length;
    if (g_studio.output == NULL || message == NULL) return;
    current_length = (size_t)GetWindowTextLengthW(g_studio.output);
    append_length = wcslen(message);
    if (current_length > APP_MAX_OUTPUT_BYTES ||
        append_length > APP_MAX_OUTPUT_BYTES - current_length) {
        SetWindowTextW(g_studio.output, L"[Output truncated - clear the panel to continue]\r\n");
        current_length = (size_t)GetWindowTextLengthW(g_studio.output);
        if (append_length > APP_MAX_OUTPUT_BYTES - current_length) return;
    }
    SendMessageW(g_studio.output, EM_SETSEL, (WPARAM)current_length, (LPARAM)current_length);
    SendMessageW(g_studio.output, EM_REPLACESEL, FALSE, (LPARAM)message);
    SendMessageW(g_studio.output, EM_SCROLLCARET, 0, 0);
}

static void append_output_utf8(const char *message, size_t length) {
    wchar_t *wide = NULL;
    size_t wide_length = 0u;
    if (message == NULL || length == 0u) return;
    if (!utf8_to_wide(message, length, &wide, &wide_length)) {
        append_output_wide(L"[Output contains invalid UTF-8; undecodable bytes were omitted]\r\n");
        return;
    }
    (void)wide_length;
    append_output_wide(wide);
    free(wide);
}

static int confirm_discard_changes(void) {
    int answer;
    if (!g_studio.dirty) return 1;
    answer = MessageBoxW(g_studio.window,
        L"The current source has unsaved changes. Save before continuing?",
        L"Unsaved Reaper source", MB_ICONWARNING | MB_YESNOCANCEL);
    if (answer == IDCANCEL) return 0;
    if (answer == IDYES) {
        (void)SendMessageW(g_studio.window, WM_COMMAND, ID_FILE_SAVE, 0);
        return !g_studio.dirty;
    }
    return answer == IDNO;
}

static int read_source_file(const wchar_t *path, wchar_t **wide_text,
                            size_t *wide_length) {
    HANDLE file;
    LARGE_INTEGER size;
    DWORD read_count = 0u;
    char *bytes;
    size_t skip = 0u;
    int result;
    if (path == NULL || wide_text == NULL || wide_length == NULL) return 0;
    *wide_text = NULL;
    *wide_length = 0u;
    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 ||
        (uint64_t)size.QuadPart > APP_MAX_SOURCE_BYTES) {
        CloseHandle(file);
        SetLastError(ERROR_FILE_TOO_LARGE);
        return 0;
    }
    if ((uint64_t)size.QuadPart > SIZE_MAX - 1u) {
        CloseHandle(file);
        SetLastError(ERROR_FILE_TOO_LARGE);
        return 0;
    }
    bytes = (char *)malloc((size_t)size.QuadPart + 1u);
    if (bytes == NULL) {
        CloseHandle(file);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return 0;
    }
    result = ReadFile(file, bytes, (DWORD)size.QuadPart, &read_count, NULL) &&
             (uint64_t)read_count == (uint64_t)size.QuadPart;
    CloseHandle(file);
    if (!result) {
        free(bytes);
        return 0;
    }
    bytes[read_count] = '\0';
    if (read_count > 0u && memchr(bytes, '\0', (size_t)read_count) != NULL) {
        free(bytes);
        SetLastError(ERROR_INVALID_DATA);
        return 0;
    }
    if (read_count >= 3u && (unsigned char)bytes[0] == 0xefu &&
        (unsigned char)bytes[1] == 0xbbu && (unsigned char)bytes[2] == 0xbfu) skip = 3u;
    result = utf8_to_wide(bytes + skip, (size_t)read_count - skip,
                          wide_text, wide_length);
    free(bytes);
    if (!result) SetLastError(ERROR_NO_UNICODE_TRANSLATION);
    return result;
}

static int choose_source_file(wchar_t *path, size_t capacity, int save_dialog) {
    OPENFILENAMEW dialog;
    wchar_t file_name[APP_MAX_PATH] = L"";
    const wchar_t filter[] = L"Reaper source (*.rpr;*.most)\0*.rpr;*.most\0All files (*.*)\0*.*\0\0";
    if (capacity == 0u || capacity > APP_MAX_PATH) return 0;
    if (!save_dialog && g_studio.current_file[0] != L'\0')
        wcsncpy(file_name, g_studio.current_file, APP_MAX_PATH - 1u);
    ZeroMemory(&dialog, sizeof dialog);
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = g_studio.window;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = file_name;
    dialog.nMaxFile = APP_MAX_PATH;
    dialog.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    dialog.lpstrDefExt = L"rpr";
    if (save_dialog) {
        dialog.Flags |= OFN_OVERWRITEPROMPT | OFN_NOREADONLYRETURN;
        if (!GetSaveFileNameW(&dialog)) return 0;
    } else {
        dialog.Flags |= OFN_FILEMUSTEXIST;
        if (!GetOpenFileNameW(&dialog)) return 0;
    }
    wcsncpy(path, file_name, capacity - 1u);
    path[capacity - 1u] = L'\0';
    return 1;
}

static int project_entry_is_ignored(const WIN32_FIND_DATAW *entry) {
    const wchar_t *name;
    if (entry == NULL) return 1;
    if ((entry->dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN |
         FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_REPARSE_POINT)) != 0u) return 1;
    name = entry->cFileName;
    if (wcscmp(name, L".") == 0 || wcscmp(name, L"..") == 0) return 1;
    if ((entry->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u &&
        (_wcsicmp(name, L".git") == 0 || _wcsicmp(name, L".venv") == 0 ||
         _wcsicmp(name, L"venv") == 0 || _wcsicmp(name, L"node_modules") == 0 ||
         _wcsicmp(name, L"__pycache__") == 0 || _wcsicmp(name, L"build") == 0 ||
         _wcsicmp(name, L"dist") == 0 || _wcsicmp(name, L".pytest_cache") == 0 ||
         _wcsicmp(name, L".mypy_cache") == 0)) return 1;
    return 0;
}

static HTREEITEM insert_project_tree_item(HTREEITEM parent,
                                           const wchar_t *label,
                                           const wchar_t *path) {
    TVINSERTSTRUCTW item;
    wchar_t *stored_path = NULL;
    size_t length;
    if (label == NULL || path == NULL) return NULL;
    length = wcslen(path);
    if (length >= APP_MAX_PATH || length > (SIZE_MAX / sizeof *stored_path) - 1u)
        return NULL;
    stored_path = (wchar_t *)malloc((length + 1u) * sizeof *stored_path);
    if (stored_path == NULL) return NULL;
    memcpy(stored_path, path, (length + 1u) * sizeof *stored_path);
    ZeroMemory(&item, sizeof item);
    item.hParent = parent;
    item.hInsertAfter = TVI_SORT;
    item.item.mask = TVIF_TEXT | TVIF_PARAM;
    item.item.pszText = (LPWSTR)label;
    item.item.lParam = (LPARAM)stored_path;
    {
        HTREEITEM inserted = TreeView_InsertItem(g_studio.project_tree, &item);
        if (inserted == NULL) free(stored_path);
        return inserted;
    }
}

static void add_project_tree_children(HTREEITEM parent,
                                      const wchar_t *folder,
                                      unsigned int depth,
                                      size_t *remaining) {
    WIN32_FIND_DATAW entry;
    HANDLE search;
    wchar_t pattern[APP_MAX_PATH];
    int pattern_length;
    if (parent == NULL || folder == NULL || remaining == NULL ||
        *remaining == 0u || depth >= PROJECT_TREE_MAX_DEPTH) return;
    pattern_length = swprintf(pattern, APP_MAX_PATH, L"%ls\\*", folder);
    if (pattern_length < 0 || (size_t)pattern_length >= APP_MAX_PATH) return;
    search = FindFirstFileW(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) return;
    do {
        wchar_t full_path[APP_MAX_PATH];
        wchar_t display_name[MAX_PATH + 8u];
        size_t folder_length;
        size_t name_length;
        size_t separator;
        int path_length;
        int is_directory;
        HTREEITEM child;
        if (*remaining == 0u) break;
        if (project_entry_is_ignored(&entry)) continue;
        folder_length = wcslen(folder);
        name_length = wcslen(entry.cFileName);
        separator = folder_length > 0u &&
            folder[folder_length - 1u] != L'\\' ? 1u : 0u;
        if (folder_length + separator + name_length + 1u > APP_MAX_PATH) continue;
        path_length = swprintf(full_path, APP_MAX_PATH, L"%ls%ls%ls",
            folder, separator != 0u ? L"\\" : L"", entry.cFileName);
        if (path_length < 0 || (size_t)path_length >= APP_MAX_PATH) continue;
        is_directory = (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0u;
        if (is_directory) {
            (void)swprintf(display_name, sizeof display_name / sizeof display_name[0],
                           L"▸ %ls", entry.cFileName);
        } else {
            wcsncpy(display_name, entry.cFileName,
                    sizeof display_name / sizeof display_name[0] - 1u);
            display_name[sizeof display_name / sizeof display_name[0] - 1u] = L'\0';
        }
        child = insert_project_tree_item(parent, display_name, full_path);
        if (child == NULL) continue;
        --(*remaining);
        if (is_directory)
            add_project_tree_children(child, full_path, depth + 1u, remaining);
    } while (FindNextFileW(search, &entry));
    FindClose(search);
}


static void refresh_project_tree(void);

static void open_project_folder(void) {
    IFileOpenDialog *dialog = NULL;
    IShellItem *item = NULL;
    PWSTR selected_path = NULL;
    FILEOPENDIALOGOPTIONS options = 0u;
    HRESULT result;

    if (!g_com_initialized) {
        set_status(L"Windows COM apartment initialization failed; folder selection is unavailable");
        return;
    }
    result = CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER,
                              &IID_IFileOpenDialog, (void **)&dialog);
    if (FAILED(result) || dialog == NULL) {
        MessageBoxW(g_studio.window, L"The native folder picker could not be created.",
                    L"Open project folder", MB_ICONERROR);
        return;
    }
    result = dialog->lpVtbl->GetOptions(dialog, &options);
    if (SUCCEEDED(result)) {
        options |= FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST;
        result = dialog->lpVtbl->SetOptions(dialog, options);
    }
    if (SUCCEEDED(result))
        result = dialog->lpVtbl->SetTitle(dialog, L"Open Reaper project folder");
    if (SUCCEEDED(result)) result = dialog->lpVtbl->Show(dialog, g_studio.window);
    if (SUCCEEDED(result)) result = dialog->lpVtbl->GetResult(dialog, &item);
    if (SUCCEEDED(result) && item != NULL)
        result = item->lpVtbl->GetDisplayName(item, SIGDN_FILESYSPATH, &selected_path);

    if (SUCCEEDED(result) && selected_path != NULL) {
        const size_t path_length = wcslen(selected_path);
        if (path_length == 0u || path_length >= APP_MAX_PATH) {
            MessageBoxW(g_studio.window, L"The selected project folder path is too long.",
                        L"Open project folder", MB_ICONWARNING);
        } else {
            memcpy(g_studio.project_root, selected_path,
                   (path_length + 1u) * sizeof *selected_path);
            refresh_project_tree();
            set_status(L"Project folder indexed - depth 4 / at most 2000 entries");
        }
    } else if (result != HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
        MessageBoxW(g_studio.window, L"The selected project folder could not be resolved.",
                    L"Open project folder", MB_ICONERROR);
    }

    if (selected_path != NULL) CoTaskMemFree(selected_path);
    if (item != NULL) (void)item->lpVtbl->Release(item);
    (void)dialog->lpVtbl->Release(dialog);
}

static void refresh_project_tree(void) {
    wchar_t root_path[APP_MAX_PATH];
    wchar_t root_label[MAX_PATH];
    const wchar_t *leaf;
    HTREEITEM root_item;
    size_t remaining = PROJECT_TREE_ENTRY_LIMIT - 1u;
    if (g_studio.project_tree == NULL) return;
    TreeView_DeleteAllItems(g_studio.project_tree);
    root_path[0] = L'\0';
    if (g_studio.project_root[0] != L'\0') {
        wcsncpy(root_path, g_studio.project_root, APP_MAX_PATH - 1u);
        root_path[APP_MAX_PATH - 1u] = L'\0';
    } else if (g_studio.current_file[0] != L'\0') {
        wcsncpy(root_path, g_studio.current_file, APP_MAX_PATH - 1u);
        root_path[APP_MAX_PATH - 1u] = L'\0';
        leaf = wcsrchr(root_path, L'\\');
        if (leaf != NULL && leaf != root_path) {
            root_path[(size_t)(leaf - root_path)] = L'\0';
            wcsncpy(g_studio.project_root, root_path, APP_MAX_PATH - 1u);
            g_studio.project_root[APP_MAX_PATH - 1u] = L'\0';
        } else {
            root_path[0] = L'\0';
        }
    }
    if (root_path[0] == L'\0') {
        TVINSERTSTRUCTW empty_root;
        wcscpy(root_label, L"PROJECT");
        ZeroMemory(&empty_root, sizeof empty_root);
        empty_root.hParent = TVI_ROOT;
        empty_root.hInsertAfter = TVI_LAST;
        empty_root.item.mask = TVIF_TEXT;
        empty_root.item.pszText = root_label;
        root_item = TreeView_InsertItem(g_studio.project_tree, &empty_root);
        (void)root_item;
        return;
    }
    leaf = wcsrchr(root_path, L'\\');
    leaf = leaf != NULL ? leaf + 1 : root_path;
    if (*leaf == L'\0') leaf = root_path;
    wcsncpy(root_label, leaf, MAX_PATH - 1u);
    root_label[MAX_PATH - 1u] = L'\0';
    root_item = insert_project_tree_item(TVI_ROOT, root_label, root_path);
    if (root_item == NULL) return;
    add_project_tree_children(root_item, root_path, 0u, &remaining);
    TreeView_Expand(g_studio.project_tree, root_item, TVE_EXPAND);
}

static void update_inspector(void) {
    wchar_t details[1024];
    wchar_t file_label[384];
    DWORD selection_start = 0u;
    DWORD selection_end = 0u;
    DWORD line_number;
    DWORD line_start;
    DWORD column;
    const wchar_t *path = L"No file open";
    if (g_studio.current_file[0] != L'\0') {
        const wchar_t *name = wcsrchr(g_studio.current_file, L'\\');
        name = name != NULL ? name + 1 : g_studio.current_file;
        wcsncpy(file_label, name, sizeof file_label / sizeof file_label[0] - 1u);
        file_label[sizeof file_label / sizeof file_label[0] - 1u] = L'\0';
        path = file_label;
    }
    SendMessageW(g_studio.editor, EM_GETSEL,
                 (WPARAM)&selection_start, (LPARAM)&selection_end);
    line_number = (DWORD)SendMessageW(g_studio.editor, EM_LINEFROMCHAR,
                                       (WPARAM)selection_start, 0) + 1u;
    line_start = (DWORD)SendMessageW(g_studio.editor, EM_LINEINDEX,
                                      (WPARAM)(line_number - 1u), 0);
    column = selection_start >= line_start ? selection_start - line_start + 1u : 1u;
    swprintf(details, sizeof details / sizeof details[0],
        L"DOCUMENT\r\n%ls\r\n\r\nENCODING\r\nUTF-8\r\n\r\nCURSOR\r\nLn %lu, Col %lu\r\n\r\nENGINE\r\nReaper reference runtime\r\n\r\nNATIVE SHELL\r\nC17 + Win32\r\n\r\nREVISION\r\n%llu",
        path, (unsigned long)line_number, (unsigned long)column,
        (unsigned long long)g_studio.revision);
    SetWindowTextW(g_studio.inspector, details);
}

static int save_source_file(void) {
    wchar_t target[APP_MAX_PATH];
    wchar_t temporary[APP_MAX_PATH];
    wchar_t *wide_text;
    char *utf8_text = NULL;
    size_t byte_length = 0u;
    int text_length;
    int temp_length;
    HANDLE file;
    DWORD written = 0u;
    if (g_studio.current_file[0] == L'\0') {
        if (!choose_source_file(target, APP_MAX_PATH, 1)) return 0;
    } else {
        wcsncpy(target, g_studio.current_file, APP_MAX_PATH - 1u);
        target[APP_MAX_PATH - 1u] = L'\0';
    }
    text_length = GetWindowTextLengthW(g_studio.editor);
    if (text_length < 0 || (unsigned int)text_length > APP_MAX_SOURCE_BYTES) {
        MessageBoxW(g_studio.window, L"The source buffer exceeds the 16 MiB editor limit.",
                    L"Save rejected", MB_ICONERROR);
        return 0;
    }
    wide_text = (wchar_t *)malloc(((size_t)text_length + 1u) * sizeof *wide_text);
    if (wide_text == NULL) return 0;
    GetWindowTextW(g_studio.editor, wide_text, text_length + 1);
    if (!wide_to_utf8(wide_text, (size_t)text_length, &utf8_text, &byte_length) ||
        byte_length > APP_MAX_SOURCE_BYTES) {
        free(wide_text);
        free(utf8_text);
        MessageBoxW(g_studio.window, L"The editor buffer cannot be encoded as bounded UTF-8.",
                    L"Save rejected", MB_ICONERROR);
        return 0;
    }
    free(wide_text);
    temp_length = swprintf(temporary, APP_MAX_PATH, L"%ls.tmp", target);
    if (temp_length < 0 || (size_t)temp_length >= APP_MAX_PATH) {
        free(utf8_text);
        return 0;
    }
    file = CreateFileW(temporary, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        free(utf8_text);
        MessageBoxW(g_studio.window, L"Unable to create a temporary source file.",
                    L"Save failed", MB_ICONERROR);
        return 0;
    }
    if (byte_length > 0u &&
        (!WriteFile(file, utf8_text, (DWORD)byte_length, &written, NULL) ||
         (size_t)written != byte_length || !FlushFileBuffers(file))) {
        CloseHandle(file);
        DeleteFileW(temporary);
        free(utf8_text);
        MessageBoxW(g_studio.window, L"Unable to write the complete source file.",
                    L"Save failed", MB_ICONERROR);
        return 0;
    }
    CloseHandle(file);
    free(utf8_text);
    if (!MoveFileExW(temporary, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temporary);
        MessageBoxW(g_studio.window, L"Unable to replace the destination source file.",
                    L"Save failed", MB_ICONERROR);
        return 0;
    }
    wcsncpy(g_studio.current_file, target, APP_MAX_PATH - 1u);
    g_studio.current_file[APP_MAX_PATH - 1u] = L'\0';
    if (g_studio.project_root[0] == L'\0') {
        const wchar_t *slash;
        wcsncpy(g_studio.project_root, g_studio.current_file, APP_MAX_PATH - 1u);
        g_studio.project_root[APP_MAX_PATH - 1u] = L'\0';
        slash = wcsrchr(g_studio.project_root, L'\\');
        if (slash != NULL && slash != g_studio.project_root)
            g_studio.project_root[(size_t)(slash - g_studio.project_root)] = L'\0';
        else
            g_studio.project_root[0] = L'\0';
    }
    g_studio.dirty = 0;
    SendMessageW(g_studio.editor, EM_SETMODIFY, FALSE, 0);
    update_window_title();
    refresh_project_tree();
    update_inspector();
    set_status(L"Saved - UTF-8 - atomic replace");
    return 1;
}

static void load_source_path(const wchar_t *path) {
    wchar_t *text = NULL;
    size_t text_length = 0u;
    DWORD error;
    if (path == NULL || path[0] == L'\0') return;
    if (!read_source_file(path, &text, &text_length)) {
        error = GetLastError();
        if (error == ERROR_NO_UNICODE_TRANSLATION)
            MessageBoxW(g_studio.window, L"The file is not valid UTF-8. Convert it to UTF-8 before opening.",
                        L"Open failed", MB_ICONERROR);
        else
            MessageBoxW(g_studio.window, L"The file could not be read or exceeds the 16 MiB editor limit.",
                        L"Open failed", MB_ICONERROR);
        return;
    }
    (void)text_length;
    g_studio.loading = 1;
    SetWindowTextW(g_studio.editor, text);
    g_studio.loading = 0;
    free(text);
    wcsncpy(g_studio.current_file, path, APP_MAX_PATH - 1u);
    g_studio.current_file[APP_MAX_PATH - 1u] = L'\0';
    if (g_studio.project_root[0] == L'\0') {
        const wchar_t *slash;
        wcsncpy(g_studio.project_root, g_studio.current_file, APP_MAX_PATH - 1u);
        g_studio.project_root[APP_MAX_PATH - 1u] = L'\0';
        slash = wcsrchr(g_studio.project_root, L'\\');
        if (slash != NULL && slash != g_studio.project_root)
            g_studio.project_root[(size_t)(slash - g_studio.project_root)] = L'\0';
        else
            g_studio.project_root[0] = L'\0';
    }
    g_studio.dirty = 0;
    ++g_studio.revision;
    SendMessageW(g_studio.editor, EM_SETMODIFY, FALSE, 0);
    update_window_title();
    refresh_project_tree();
    update_inspector();
    schedule_syntax_highlight();
    set_status(L"Opened source - Reaper .rpr / UTF-8");
}

static void open_source_file(void) {
    wchar_t path[APP_MAX_PATH];
    if (!confirm_discard_changes()) return;
    if (!choose_source_file(path, APP_MAX_PATH, 0)) return;
    load_source_path(path);
}

static void append_result_bytes(EngineResult *result, const char *data, size_t length) {
    size_t required;
    char *grown;
    if (result == NULL || data == NULL || length == 0u ||
        result->length >= APP_MAX_OUTPUT_BYTES) return;
    if (length > APP_MAX_OUTPUT_BYTES - result->length)
        length = APP_MAX_OUTPUT_BYTES - result->length;
    if (result->length > SIZE_MAX - length - 1u) return;
    required = result->length + length + 1u;
    grown = (char *)realloc(result->output, required);
    if (grown == NULL) return;
    result->output = grown;
    memcpy(result->output + result->length, data, length);
    result->length += length;
    result->output[result->length] = '\0';
}

static DWORD WINAPI run_engine_worker(LPVOID parameter) {
    EngineWork *work = (EngineWork *)parameter;
    EngineResult *result = (EngineResult *)calloc(1u, sizeof *result);
    SECURITY_ATTRIBUTES security;
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    HANDLE read_pipe = NULL;
    HANDLE write_pipe = NULL;
    HANDLE input_handle = INVALID_HANDLE_VALUE;
    wchar_t python[APP_MAX_PATH] = L"python.exe";
    wchar_t command_line[APP_MAX_PATH];
    wchar_t working_directory[APP_MAX_PATH];
    DWORD exit_code = 1u;
    DWORD error_code = ERROR_SUCCESS;
    char chunk[8192];
    if (work == NULL) {
        free(result);
        return 0u;
    }
    if (result == NULL) {
        (void)PostMessageW(work->window, WM_ENGINE_FINISHED, 0, 0);
        free(work);
        return 0u;
    }
    result->check_only = work->check_only;
    result->revision = work->revision;
    {
        const DWORD python_length = GetEnvironmentVariableW(L"REAPER_PYTHON", python, APP_MAX_PATH);
        if (python_length == 0u || python_length >= APP_MAX_PATH)
            wcscpy(python, L"python.exe");
    }
    ZeroMemory(&security, sizeof security);
    security.nLength = sizeof security;
    security.bInheritHandle = TRUE;
    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0u) ||
        !SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0u)) {
        error_code = GetLastError();
        goto finished;
    }
    ZeroMemory(&startup, sizeof startup);
    startup.cb = sizeof startup;
    startup.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    startup.hStdOutput = write_pipe;
    startup.hStdError = write_pipe;
    input_handle = CreateFileW(L"NUL", GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (input_handle == INVALID_HANDLE_VALUE) {
        error_code = GetLastError();
        goto finished;
    }
    startup.hStdInput = input_handle;
    ZeroMemory(&process, sizeof process);
    {
        int command_length;
        if (work->check_only) {
            command_length = swprintf(command_line, sizeof command_line / sizeof command_line[0],
                L"\"%ls\" -m reaper --check \"%ls\"",
                python, work->file_path);
        } else {
            command_length = swprintf(command_line, sizeof command_line / sizeof command_line[0],
                L"\"%ls\" -m reaper --engine vm \"%ls\"",
                python, work->file_path);
        }
        if (command_length < 0 || (size_t)command_length >=
                sizeof command_line / sizeof command_line[0]) {
            error_code = ERROR_FILENAME_EXCED_RANGE;
            goto finished;
        }
    }
    wcsncpy(working_directory, work->file_path, APP_MAX_PATH - 1u);
    working_directory[APP_MAX_PATH - 1u] = L'\0';
    {
        wchar_t *separator = wcsrchr(working_directory, L'\\');
        if (separator != NULL) *separator = L'\0';
        else wcscpy(working_directory, L".");
    }
    if (!CreateProcessW(NULL, command_line, NULL, NULL, TRUE,
                        CREATE_NO_WINDOW, NULL, working_directory,
                        &startup, &process)) {
        error_code = GetLastError();
        goto finished;
    }
    CloseHandle(write_pipe);
    write_pipe = NULL;
    CloseHandle(input_handle);
    input_handle = INVALID_HANDLE_VALUE;
    {
        int pipe_open = 1;
        for (;;) {
            DWORD available = 0u;
            DWORD wait_result;
            if (work->cancel_event != NULL &&
                WaitForSingleObject(work->cancel_event, 0u) == WAIT_OBJECT_0) {
                result->cancelled = 1;
                (void)TerminateProcess(process.hProcess, ERROR_CANCELLED);
            }
            if (pipe_open) {
                if (!PeekNamedPipe(read_pipe, NULL, 0u, NULL, &available, NULL)) {
                    const DWORD pipe_error = GetLastError();
                    if (pipe_error == ERROR_BROKEN_PIPE) {
                        CloseHandle(read_pipe);
                        read_pipe = NULL;
                        pipe_open = 0;
                    } else {
                        error_code = pipe_error;
                        (void)TerminateProcess(process.hProcess, ERROR_GEN_FAILURE);
                        CloseHandle(read_pipe);
                        read_pipe = NULL;
                        pipe_open = 0;
                    }
                } else if (available > 0u) {
                    DWORD bytes_read = 0u;
                    const DWORD request = available > (DWORD)sizeof chunk
                        ? (DWORD)sizeof chunk : available;
                    if (!ReadFile(read_pipe, chunk, request, &bytes_read, NULL)) {
                        const DWORD pipe_error = GetLastError();
                        if (pipe_error == ERROR_BROKEN_PIPE) {
                            CloseHandle(read_pipe);
                            read_pipe = NULL;
                            pipe_open = 0;
                        } else {
                            error_code = pipe_error;
                            (void)TerminateProcess(process.hProcess, ERROR_GEN_FAILURE);
                            CloseHandle(read_pipe);
                            read_pipe = NULL;
                            pipe_open = 0;
                        }
                    } else if (bytes_read == 0u) {
                        CloseHandle(read_pipe);
                        read_pipe = NULL;
                        pipe_open = 0;
                    } else {
                        append_result_bytes(result, chunk, (size_t)bytes_read);
                        continue;
                    }
                }
            }
            wait_result = WaitForSingleObject(process.hProcess, 50u);
            if (wait_result == WAIT_OBJECT_0) break;
            if (wait_result == WAIT_FAILED) {
                error_code = GetLastError();
                (void)TerminateProcess(process.hProcess, ERROR_GEN_FAILURE);
                (void)WaitForSingleObject(process.hProcess, INFINITE);
                break;
            }
        }
    }
    (void)WaitForSingleObject(process.hProcess, INFINITE);
    (void)GetExitCodeProcess(process.hProcess, &exit_code);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    result->exit_code = exit_code;
    goto finished;

finished:
    if (write_pipe != NULL) CloseHandle(write_pipe);
    if (read_pipe != NULL) CloseHandle(read_pipe);
    if (input_handle != INVALID_HANDLE_VALUE) CloseHandle(input_handle);
    if (error_code != ERROR_SUCCESS) {
        char message[160];
        int written = snprintf(message, sizeof message,
            "Reaper runtime setup or output-pipe failure (Win32 error %lu).\r\n",
            (unsigned long)error_code);
        if (written > 0) append_result_bytes(result, message, (size_t)written);
        result->exit_code = 1u;
    }
    if (result->output == NULL) {
        result->output = (char *)malloc(1u);
        if (result->output != NULL) result->output[0] = '\0';
    }
    if (result->output != NULL && result->length < APP_MAX_OUTPUT_BYTES) {
        const char *summary = result->cancelled
            ? "\r\nEXECUTION STOPPED - cancellation acknowledged\r\n"
            : (result->exit_code == 0u
                ? (result->check_only ? "\r\nCHECK PASSED - Reaper reference runtime\r\n"
                                      : "\r\nRUN FINISHED - Reaper reference runtime\r\n")
                : "\r\nENGINE FAILED - See diagnostics above\r\n");
        append_result_bytes(result, summary, strlen(summary));
    }
    if (!PostMessageW(work->window, WM_ENGINE_FINISHED, 0, (LPARAM)result)) {
        free(result->output);
        free(result);
    }
    free(work);
    return 0u;
}


static void format_source(void) {
    int text_length;
    wchar_t *source_wide = NULL;
    wchar_t *formatted_wide = NULL;
    size_t wide_output_length = 0u;
    size_t source_bytes = 0u;
    size_t formatted_bytes = 0u;
    char *source_utf8 = NULL;
    char *formatted_utf8 = NULL;
    ReaperStudioFormatError error;

    text_length = GetWindowTextLengthW(g_studio.editor);
    if (text_length < 0) {
        set_status(L"Unable to read the editor buffer");
        return;
    }
    if ((size_t)text_length > REAPER_STUDIO_FORMAT_SOURCE_MAX) {
        MessageBoxW(g_studio.window,
            L"The source exceeds the native formatter's 2 MiB UTF-16 character limit.",
            L"Format rejected", MB_ICONWARNING);
        return;
    }
    source_wide = (wchar_t *)malloc(((size_t)text_length + 1u) * sizeof *source_wide);
    if (source_wide == NULL) {
        set_status(L"Unable to allocate source formatting buffer");
        return;
    }
    GetWindowTextW(g_studio.editor, source_wide, text_length + 1);

    if (!wide_to_utf8(source_wide, (size_t)text_length, &source_utf8, &source_bytes) ||
        source_bytes > REAPER_STUDIO_FORMAT_SOURCE_MAX) {
        free(source_wide);
        free(source_utf8);
        MessageBoxW(g_studio.window,
            L"The source cannot be encoded within the native formatter's 2 MiB UTF-8 input limit.",
            L"Format rejected", MB_ICONWARNING);
        return;
    }

    if (!reaper_studio_format_source(source_utf8, source_bytes, 4u, NULL, 0u,
                                     &formatted_bytes, &error)) {
        wchar_t *error_wide = NULL;
        size_t error_wide_length = 0u;
        wchar_t message[512];
        (void)utf8_to_wide(error.message, strlen(error.message),
                           &error_wide, &error_wide_length);
        swprintf(message, sizeof message / sizeof message[0],
                 L"Formatting failed at line %llu, column %llu:\r\n%ls",
                 (unsigned long long)error.line,
                 (unsigned long long)error.column,
                 error_wide != NULL ? error_wide : L"Unknown formatter error");
        MessageBoxW(g_studio.window, message, L"Format failed", MB_ICONERROR);
        free(error_wide);
        free(source_wide);
        free(source_utf8);
        return;
    }

    if (formatted_bytes > REAPER_STUDIO_FORMAT_OUTPUT_MAX) {
        free(source_wide);
        free(source_utf8);
        set_status(L"Formatted source exceeds the 16 MiB output limit");
        return;
    }
    formatted_utf8 = (char *)malloc(formatted_bytes + 1u);
    if (formatted_utf8 == NULL) {
        free(source_wide);
        free(source_utf8);
        set_status(L"Unable to allocate formatted source output");
        return;
    }
    if (!reaper_studio_format_source(source_utf8, source_bytes, 4u,
                                     formatted_utf8, formatted_bytes + 1u,
                                     &formatted_bytes, &error) ||
        !utf8_to_wide(formatted_utf8, formatted_bytes,
                      &formatted_wide, &wide_output_length)) {
        MessageBoxW(g_studio.window,
            L"The native formatter could not produce a valid output buffer.",
            L"Format failed", MB_ICONERROR);
        free(formatted_wide);
        free(formatted_utf8);
        free(source_utf8);
        free(source_wide);
        return;
    }

    if (wcscmp(source_wide, formatted_wide) != 0) {
        g_studio.loading = 1;
        SendMessageW(g_studio.editor, EM_SETSEL, 0, -1);
        SendMessageW(g_studio.editor, EM_REPLACESEL, TRUE, (LPARAM)formatted_wide);
        g_studio.loading = 0;
        g_studio.dirty = 1;
        ++g_studio.revision;
        SendMessageW(g_studio.editor, EM_SETMODIFY, TRUE, 0);
        update_window_title();
        update_inspector();
        set_status(L"Formatted with native C17 lexer - unsaved changes");
        append_output_wide(L"Source formatted with the native Reaper tokenizer.\r\n");
    } else {
        set_status(L"Source already matches native formatting");
    }

    free(formatted_wide);
    free(formatted_utf8);
    free(source_utf8);
    free(source_wide);
}

static void stop_engine(void) {
    if (!g_studio.running || g_studio.runtime_cancel_event == NULL) {
        set_status(L"No active Reaper runtime process");
        return;
    }
    if (SetEvent(g_studio.runtime_cancel_event)) {
        set_status(L"Stopping the Reaper runtime...");
        append_output_wide(L"\r\n> Stop requested by the user\r\n");
        EnableWindow(g_studio.stop_button, FALSE);
    } else {
        set_status(L"Unable to signal runtime cancellation");
    }
}

static void start_engine(int check_only) {
    EngineWork *work;
    HANDLE thread;
    HANDLE cancel_event;
    if (g_studio.running) {
        set_status(L"The Reaper runtime is already active");
        return;
    }
    if (!check_only && MessageBoxW(g_studio.window,
            L"Run the saved source with the Reaper VM reference runtime?",
            L"Confirm program execution", MB_ICONQUESTION | MB_YESNO) != IDYES) return;
    if (g_studio.current_file[0] == L'\0' || g_studio.dirty) {
        if (!save_source_file()) return;
    }
    if (reaper_studio_command_decide(REAPER_STUDIO_PAGE_EDITOR,
            check_only ? REAPER_STUDIO_ACTION_CHECK : REAPER_STUDIO_ACTION_RUN,
            REAPER_STUDIO_SCOPE_SESSION, REAPER_STUDIO_CAP_SOURCE_EDIT,
            check_only ? 0 : 1) != REAPER_STUDIO_DECISION_DISPATCH) {
        set_status(L"The editor capability policy denied the request");
        return;
    }
    work = (EngineWork *)calloc(1u, sizeof *work);
    if (work == NULL) {
        set_status(L"Unable to allocate the runtime worker context");
        return;
    }
    cancel_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (cancel_event == NULL) {
        free(work);
        set_status(L"Unable to create runtime cancellation event");
        return;
    }
    work->window = g_studio.window;
    work->check_only = check_only;
    work->revision = g_studio.revision;
    work->cancel_event = cancel_event;
    wcsncpy(work->file_path, g_studio.current_file, APP_MAX_PATH - 1u);
    work->file_path[APP_MAX_PATH - 1u] = L'\0';
    g_studio.runtime_cancel_event = cancel_event;
    g_studio.running = 1;
    EnableWindow(g_studio.check_button, FALSE);
    EnableWindow(g_studio.run_button, FALSE);
    EnableWindow(g_studio.stop_button, TRUE);
    append_output_wide(check_only
        ? L"\r\n> Reaper reference runtime - static check\r\n"
        : L"\r\n> Reaper reference runtime - VM execution\r\n");
    set_status(check_only ? L"Checking with the reference runtime..." :
                            L"Running on the reference VM...");
    thread = CreateThread(NULL, 0u, run_engine_worker, work, 0u, NULL);
    if (thread == NULL) {
        g_studio.running = 0;
        g_studio.runtime_cancel_event = NULL;
        CloseHandle(cancel_event);
        EnableWindow(g_studio.check_button, TRUE);
        EnableWindow(g_studio.run_button, TRUE);
        EnableWindow(g_studio.stop_button, FALSE);
        free(work);
        set_status(L"Unable to start the runtime worker thread");
        return;
    }
    g_studio.runtime_thread = thread;
}



#define ID_SYNTAX_HIGHLIGHT_TIMER 3001u
#define STUDIO_HIGHLIGHT_MAX_BYTES (256u * 1024u)

static int syntax_word_in(const char *word, const char *const *items, size_t count) {
    if (word == NULL) return 0;
    for (size_t index = 0u; index < count; ++index) {
        if (strcmp(word, items[index]) == 0) return 1;
    }
    return 0;
}

static COLORREF syntax_keyword_color(const char *word, DWORD *effects) {
    static const char *const declarations[] = {
        "make", "vary", "change", "craft", "reg", "scenario"
    };
    static const char *const controls[] = {
        "yield", "emit", "when", "otherwise", "each", "in", "loop", "while",
        "continue", "and", "or", "not", "attempt", "recover", "finally",
        "throw", "raise", "fail", "match", "case"
    };
    static const char *const imports[] = {"import", "export", "as"};
    static const char *const constants[] = {"true", "false", "nothing"};
    static const char *const types[] = {
        "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "isize",
        "usize", "f32", "f64", "bool", "string", "unit", "option", "result",
        "Int", "Float", "Number", "Text", "Bool", "Unit", "Result", "Option",
        "List", "Map", "String"
    };
    if (effects != NULL) *effects = 0u;
    if (syntax_word_in(word, declarations, sizeof declarations / sizeof declarations[0])) {
        if (effects != NULL) *effects = CFE_BOLD;
        return RGB(199, 146, 234);
    }
    if (syntax_word_in(word, controls, sizeof controls / sizeof controls[0])) {
        if (effects != NULL) *effects = CFE_BOLD;
        return RGB(255, 158, 100);
    }
    if (syntax_word_in(word, imports, sizeof imports / sizeof imports[0]))
        return RGB(180, 160, 245);
    if (syntax_word_in(word, constants, sizeof constants / sizeof constants[0])) {
        if (effects != NULL) *effects = CFE_BOLD;
        return RGB(255, 203, 107);
    }
    if (syntax_word_in(word, types, sizeof types / sizeof types[0]))
        return RGB(86, 214, 201);
    if (effects != NULL) *effects = CFE_ITALIC;
    return RGB(183, 161, 200);
}

static int syntax_is_builtin(const char *word) {
    static const char *const builtins[] = {
        "app_run",
        "ask",
        "assert",
        "caridean",
        "chunk",
        "consent_check",
        "consent_revoke",
        "contains",
        "crangon",
        "crevette",
        "crustacean",
        "decapod",
        "distribute",
        "divmod_euclidean",
        "drop",
        "ends_with",
        "err",
        "euclidean_divmod",
        "ffi_bind",
        "ffi_close",
        "ffi_open",
        "file_backend",
        "file_close",
        "file_format",
        "file_format_registry",
        "file_is_artifact",
        "file_is_generated",
        "file_is_secret",
        "file_is_test",
        "file_is_text",
        "file_kind",
        "file_open",
        "file_read",
        "file_write",
        "filter",
        "first",
        "flatten",
        "fold",
        "freshwater",
        "functionalitet",
        "functionalitet_disable",
        "functionalitet_enable",
        "functionalitet_extend",
        "functionalitet_get",
        "functionalitet_kinds",
        "functionalitet_list",
        "functionalitet_register",
        "functionalitet_supports",
        "gambas",
        "get",
        "grass",
        "has_key",
        "heap_collect",
        "heap_stats",
        "is_divisible",
        "join",
        "keep",
        "kind",
        "king",
        "krill",
        "len",
        "lower",
        "mantis",
        "map",
        "map_err",
        "map_ok",
        "marine",
        "maza_detach",
        "maza_links",
        "maza_refresh",
        "maza_status",
        "none",
        "number",
        "ok",
        "option_is_none",
        "option_is_some",
        "option_or",
        "option_value",
        "partition",
        "prawn",
        "prawnlet",
        "proportional_split",
        "push",
        "pytyliki_open",
        "quotient",
        "range",
        "read_json",
        "reduce",
        "region_begin",
        "region_end",
        "remainder",
        "replace",
        "resource_stats",
        "rest",
        "result_error",
        "result_is_err",
        "result_is_ok",
        "result_value",
        "reverse",
        "rock",
        "sand",
        "say",
        "scampi",
        "seafood",
        "shellfish",
        "size",
        "some",
        "sort_by",
        "sorted",
        "split",
        "starts_with",
        "sum",
        "take",
        "text",
        "tiger",
        "to_int",
        "to_str",
        "token_catalog",
        "token_info",
        "token_is_reserved",
        "trim",
        "unique",
        "upper",
        "with_file",
        "write_json",
        "zip_ok"
    };
    return syntax_word_in(word, builtins, sizeof builtins / sizeof builtins[0]);
}

static int syntax_is_upper_constant(const char *word) {
    int has_letter = 0;
    if (word == NULL || word[0] == 0) return 0;
    for (const unsigned char *cursor = (const unsigned char *)word; *cursor != 0u; ++cursor) {
        if (*cursor >= 0x80u) return 0;
        if (*cursor >= (unsigned char)'a' && *cursor <= (unsigned char)'z') return 0;
        if (*cursor >= (unsigned char)'A' && *cursor <= (unsigned char)'Z') has_letter = 1;
    }
    return has_letter;
}

static int syntax_is_pascal_type(const char *word) {
    if (word == NULL || word[0] < 'A' || word[0] > 'Z') return 0;
    for (const unsigned char *cursor = (const unsigned char *)word; *cursor != 0u; ++cursor) {
        if (*cursor >= 0x80u) return 0;
        if (*cursor >= (unsigned char)'A' && *cursor <= (unsigned char)'Z') continue;
        if (*cursor >= (unsigned char)'a' && *cursor <= (unsigned char)'z') continue;
        if (*cursor >= (unsigned char)'0' && *cursor <= (unsigned char)'9') continue;
        if (*cursor == (unsigned char)'_') continue;
        return 0;
    }
    return !syntax_is_upper_constant(word);
}

static void apply_syntax_format(LONG start, LONG end, COLORREF color,
                                DWORD effects) {
    CHARFORMAT2W format;
    if (start < 0 || end <= start) return;
    ZeroMemory(&format, sizeof format);
    format.cbSize = sizeof format;
    format.dwMask = CFM_COLOR | CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE;
    format.dwEffects = effects;
    format.crTextColor = color;
    SendMessageW(g_studio.editor, EM_SETSEL, (WPARAM)start, (LPARAM)end);
    SendMessageW(g_studio.editor, EM_SETCHARFORMAT, SCF_SELECTION,
                 (LPARAM)&format);
}

static int build_utf8_utf16_offsets(const char *source, size_t source_bytes,
                                    size_t *offsets) {
    size_t byte_index = 0u;
    size_t wide_index = 0u;
    if (source == NULL || offsets == NULL) return 0;
    while (byte_index < source_bytes) {
        const unsigned char lead = (unsigned char)source[byte_index];
        size_t width;
        size_t units;
        if (lead < 0x80u) {
            width = 1u;
            units = 1u;
        } else if (lead >= 0xC2u && lead <= 0xDFu) {
            width = 2u;
            units = 1u;
        } else if (lead >= 0xE0u && lead <= 0xEFu) {
            width = 3u;
            units = 1u;
        } else if (lead >= 0xF0u && lead <= 0xF4u) {
            width = 4u;
            units = 2u;
        } else {
            return 0;
        }
        if (width > source_bytes - byte_index) return 0;
        for (size_t byte = 0u; byte < width; ++byte)
            offsets[byte_index + byte] = wide_index;
        byte_index += width;
        if (wide_index > SIZE_MAX - units) return 0;
        wide_index += units;
        offsets[byte_index] = wide_index;
    }
    offsets[source_bytes] = wide_index;
    return 1;
}

static void highlight_comment_gaps(const char *source,
                                   const ReaperTokenArray *tokens,
                                   const size_t *offsets,
                                   size_t source_bytes) {
    size_t cursor = 0u;
    for (size_t index = 0u; index <= tokens->length; ++index) {
        const size_t gap_end = index < tokens->length
            ? tokens->items[index].byte_start : source_bytes;
        if (gap_end > source_bytes || gap_end < cursor) return;
        for (size_t byte = cursor; byte < gap_end; ++byte) {
            if (source[byte] == '#') {
                size_t end = byte;
                while (end < source_bytes && source[end] != '\n') ++end;
                if (offsets[byte] <= (size_t)LONG_MAX &&
                    offsets[end] <= (size_t)LONG_MAX) {
                    apply_syntax_format((LONG)offsets[byte], (LONG)offsets[end],
                                        RGB(161, 173, 184), CFE_ITALIC);
                }
                byte = end;
            }
        }
        if (index < tokens->length) {
            const ReaperToken *token = &tokens->items[index];
            if (token->byte_end < cursor || token->byte_end > source_bytes) return;
            cursor = token->byte_end;
        }
    }
}

static void highlight_source_tokens(void) {
    int text_length;
    wchar_t *wide_source = NULL;
    char *source = NULL;
    size_t source_bytes = 0u;
    size_t *offsets = NULL;
    ReaperTokenArray tokens = {0};
    ReaperLexError error = {{0}, 0u, 0u};
    CHARRANGE selection;
    CHARFORMAT2W normal;
    const LONG maximum_selection = LONG_MAX;

    if (g_studio.editor == NULL) return;
    SendMessageW(g_studio.editor, EM_EXGETSEL, 0, (LPARAM)&selection);
    ZeroMemory(&normal, sizeof normal);
    normal.cbSize = sizeof normal;
    normal.dwMask = CFM_COLOR | CFM_BOLD | CFM_ITALIC;
    normal.dwEffects = 0u;
    normal.crTextColor = COLOR_TEXT;
    SendMessageW(g_studio.editor, EM_SETSEL, 0, -1);
    SendMessageW(g_studio.editor, EM_SETCHARFORMAT, SCF_SELECTION,
                 (LPARAM)&normal);
    SendMessageW(g_studio.editor, EM_EXSETSEL, 0, (LPARAM)&selection);

    text_length = GetWindowTextLengthW(g_studio.editor);
    if (text_length < 0 || (unsigned int)text_length > STUDIO_HIGHLIGHT_MAX_BYTES) {
        return;
    }
    wide_source = (wchar_t *)malloc(((size_t)text_length + 1u) * sizeof *wide_source);
    if (wide_source == NULL) return;
    GetWindowTextW(g_studio.editor, wide_source, text_length + 1);
    if (!wide_to_utf8(wide_source, (size_t)text_length, &source, &source_bytes) ||
        source_bytes > STUDIO_HIGHLIGHT_MAX_BYTES ||
        source_bytes > (SIZE_MAX / sizeof *offsets) - 1u) {
        free(source);
        free(wide_source);
        return;
    }
    offsets = (size_t *)malloc((source_bytes + 1u) * sizeof *offsets);
    if (offsets == NULL || !build_utf8_utf16_offsets(source, source_bytes, offsets)) {
        free(offsets);
        free(source);
        free(wide_source);
        return;
    }
    if (!reaper_lex(source, &tokens, &error)) {
        free(offsets);
        free(source);
        free(wide_source);
        reaper_tokens_free(&tokens);
        return;
    }

    for (size_t index = 0u; index < tokens.length; ++index) {
        const ReaperToken *token = &tokens.items[index];
        const ReaperToken *previous = index > 0u ? &tokens.items[index - 1u] : NULL;
        const ReaperToken *next = index + 1u < tokens.length ? &tokens.items[index + 1u] : NULL;
        const char *word = token->text;
        const char *canonical = reaper_token_canonical_text(token);
        COLORREF color = COLOR_TEXT;
        DWORD effects = 0u;
        if (canonical != NULL && canonical[0] != 0) word = canonical;
        if (token->byte_start > source_bytes || token->byte_end > source_bytes ||
            token->byte_end < token->byte_start) continue;

        switch (token->kind) {
            case REAPER_TOK_KEYWORD:
                color = syntax_keyword_color(word, &effects);
                break;
            case REAPER_TOK_STRING:
                color = RGB(195, 232, 141);
                break;
            case REAPER_TOK_NUMBER:
                color = RGB(247, 140, 108);
                break;
            case REAPER_TOK_CATALOG_OPERATOR:
                color = RGB(86, 214, 201);
                effects = CFE_BOLD;
                break;
            case REAPER_TOK_OPERATOR:
                color = RGB(214, 222, 235);
                break;
            case REAPER_TOK_PUNCTUATION:
                color = RGB(174, 185, 197);
                break;
            case REAPER_TOK_IDENTIFIER: {
                const char *previous_word = previous != NULL ? previous->text : NULL;
                const int parameter_boundary = previous_word != NULL &&
                    (strcmp(previous_word, "(") == 0 || strcmp(previous_word, ",") == 0);
                const int next_is_type_colon = next != NULL &&
                    next->kind == REAPER_TOK_PUNCTUATION && strcmp(next->text, ":") == 0;
                const int after_type_marker = previous_word != NULL &&
                    (strcmp(previous_word, ":") == 0 || strcmp(previous_word, "->") == 0);
                const int after_type_declaration = previous_word != NULL &&
                    (strcmp(previous_word, "struct") == 0 || strcmp(previous_word, "enum") == 0 ||
                     strcmp(previous_word, "trait") == 0 || strcmp(previous_word, "type") == 0);
                const int after_member_separator = previous_word != NULL &&
                    strcmp(previous_word, ".") == 0;
                const int after_function_declaration = previous_word != NULL &&
                    (strcmp(previous_word, "craft") == 0 || strcmp(previous_word, "scenario") == 0);
                const int next_is_call = next != NULL &&
                    next->kind == REAPER_TOK_PUNCTUATION && strcmp(next->text, "(") == 0;

                if (syntax_is_upper_constant(word)) {
                    color = RGB(255, 203, 107);
                    effects = CFE_BOLD;
                } else if (parameter_boundary && next_is_type_colon) {
                    color = RGB(227, 203, 165);
                } else if (after_type_marker || after_type_declaration || syntax_is_pascal_type(word)) {
                    color = RGB(86, 214, 201);
                } else if (after_member_separator) {
                    color = RGB(168, 200, 179);
                } else if (syntax_is_builtin(word)) {
                    color = RGB(79, 193, 255);
                } else if (after_function_declaration || next_is_call) {
                    color = RGB(130, 170, 255);
                }
                break;
            }
            default:
                continue;
        }
        if (offsets[token->byte_start] <= (size_t)maximum_selection &&
            offsets[token->byte_end] <= (size_t)maximum_selection) {
            apply_syntax_format((LONG)offsets[token->byte_start],
                                (LONG)offsets[token->byte_end], color, effects);
        }
    }
    highlight_comment_gaps(source, &tokens, offsets, source_bytes);
    SendMessageW(g_studio.editor, EM_EXSETSEL, 0, (LPARAM)&selection);
    free(offsets);
    free(source);
    free(wide_source);
    reaper_tokens_free(&tokens);
}

static void schedule_syntax_highlight(void) {
    if (g_studio.window != NULL)
        (void)SetTimer(g_studio.window, ID_SYNTAX_HIGHLIGHT_TIMER, 180u, NULL);
}

static void mark_editor_changed(void) {
    if (g_studio.loading) return;
    if (SendMessageW(g_studio.editor, EM_GETMODIFY, 0, 0) != 0) {
        g_studio.dirty = 1;
        ++g_studio.revision;
        update_window_title();
        update_inspector();
        schedule_syntax_highlight();
        set_status(L"Modified - not saved");
    }
}

static COLORREF blend_color(COLORREF first, COLORREF second, unsigned int step,
                            unsigned int steps) {
    const unsigned int inverse = steps - step;
    const unsigned int red = ((unsigned int)GetRValue(first) * inverse +
                              (unsigned int)GetRValue(second) * step) / steps;
    const unsigned int green = ((unsigned int)GetGValue(first) * inverse +
                                (unsigned int)GetGValue(second) * step) / steps;
    const unsigned int blue = ((unsigned int)GetBValue(first) * inverse +
                               (unsigned int)GetBValue(second) * step) / steps;
    return RGB(red, green, blue);
}

static void draw_toolbar_button(const DRAWITEMSTRUCT *draw) {
    COLORREF top_color = RGB(39, 43, 47);
    COLORREF bottom_color = RGB(13, 16, 19);
    COLORREF border_color = RGB(74, 80, 84);
    COLORREF text_color = COLOR_TEXT;
    RECT rect, band, label;
    HRGN clip;
    HBRUSH brush;
    HPEN pen, old_pen;
    HGDIOBJ old_brush;
    wchar_t caption[64];
    unsigned int index;
    int disabled, pressed, hot, focused;
    int saved_state;

    if (draw == NULL || draw->hDC == NULL) return;
    disabled = (draw->itemState & ODS_DISABLED) != 0u;
    pressed = (draw->itemState & ODS_SELECTED) != 0u;
    hot = (draw->itemState & ODS_HOTLIGHT) != 0u;
    focused = (draw->itemState & ODS_FOCUS) != 0u;
    rect = draw->rcItem;
    if (rect.right <= rect.left || rect.bottom <= rect.top) return;
    saved_state = SaveDC(draw->hDC);
    if (saved_state == 0) return;

    if (draw->CtlID == ID_BUTTON_RUN) {
        top_color = RGB(255, 231, 120);
        bottom_color = RGB(188, 131, 17);
        border_color = RGB(255, 244, 183);
        text_color = RGB(16, 15, 10);
    } else if (draw->CtlID == ID_BUTTON_CHECK) {
        top_color = RGB(75, 83, 87);
        bottom_color = RGB(24, 30, 34);
        border_color = RGB(151, 160, 163);
    } else if (draw->CtlID == ID_BUTTON_STOP) {
        top_color = RGB(119, 47, 48);
        bottom_color = RGB(48, 18, 22);
        border_color = RGB(181, 85, 77);
    } else if (hot) {
        top_color = RGB(67, 71, 72);
        bottom_color = RGB(25, 29, 31);
        border_color = COLOR_ACCENT;
    }

    if (disabled) {
        top_color = blend_color(top_color, RGB(28, 31, 33), 2u, 3u);
        bottom_color = blend_color(bottom_color, RGB(15, 17, 19), 2u, 3u);
        border_color = RGB(49, 54, 56);
        text_color = COLOR_MUTED;
    }

    if (pressed) {
        OffsetRect(&rect, 0, 2);
        top_color = blend_color(top_color, bottom_color, 1u, 3u);
        border_color = blend_color(border_color, RGB(8, 9, 10), 1u, 2u);
    }

    /* Physical shadow and dark undercut make the control read as an extruded part. */
    band = rect;
    OffsetRect(&band, 0, pressed ? 1 : 4);
    brush = CreateSolidBrush(RGB(2, 3, 4));
    if (brush != NULL) {
        HGDIOBJ previous = SelectObject(draw->hDC, brush);
        RoundRect(draw->hDC, band.left, band.top, band.right, band.bottom, 12, 12);
        SelectObject(draw->hDC, previous);
        DeleteObject(brush);
    }

    clip = CreateRoundRectRgn(rect.left, rect.top, rect.right, rect.bottom, 12, 12);
    if (clip != NULL) {
        const int gradient_state = SaveDC(draw->hDC);
        if (gradient_state != 0) (void)SelectClipRgn(draw->hDC, clip);
        for (index = 0u; index < 8u; ++index) {
            const int height = rect.bottom - rect.top;
            const int y0 = rect.top + (int)((unsigned int)height * index / 8u);
            const int y1 = rect.top + (int)((unsigned int)height * (index + 1u) / 8u);
            COLORREF color = blend_color(top_color, bottom_color, index, 7u);
            band.left = rect.left;
            band.right = rect.right;
            band.top = y0;
            band.bottom = y1 > y0 ? y1 : y0 + 1;
            brush = CreateSolidBrush(color);
            if (brush != NULL) {
                FillRect(draw->hDC, &band, brush);
                DeleteObject(brush);
            }
        }
        if (gradient_state != 0) (void)RestoreDC(draw->hDC, gradient_state);
        DeleteObject(clip);
    }

    pen = CreatePen(PS_SOLID, focused ? 2 : 1, border_color);
    old_pen = pen != NULL ? (HPEN)SelectObject(draw->hDC, pen) : NULL;
    old_brush = SelectObject(draw->hDC, GetStockObject(NULL_BRUSH));
    RoundRect(draw->hDC, rect.left, rect.top, rect.right, rect.bottom, 12, 12);
    SelectObject(draw->hDC, old_brush);
    if (old_pen != NULL) SelectObject(draw->hDC, old_pen);
    if (pen != NULL) DeleteObject(pen);

    /* Thin bevel catches the key light; focus remains independent of bloom. */
    if (!pressed && rect.bottom - rect.top >= 8) {
        pen = CreatePen(PS_SOLID, 1, blend_color(top_color, RGB(255, 255, 255), 1u, 3u));
        if (pen != NULL) {
            old_pen = (HPEN)SelectObject(draw->hDC, pen);
            MoveToEx(draw->hDC, rect.left + 7, rect.top + 2, NULL);
            LineTo(draw->hDC, rect.right - 8, rect.top + 2);
            SelectObject(draw->hDC, old_pen);
            DeleteObject(pen);
        }
    }

    GetWindowTextW(draw->hwndItem, caption, (int)(sizeof caption / sizeof caption[0]));
    label = rect;
    if (!pressed) OffsetRect(&label, 0, -1);
    SetBkMode(draw->hDC, TRANSPARENT);
    SelectObject(draw->hDC, g_ui_font);
    if (!disabled) {
        RECT shadow_label = label;
        OffsetRect(&shadow_label, 0, 1);
        SetTextColor(draw->hDC, RGB(0, 0, 0));
        DrawTextW(draw->hDC, caption, -1, &shadow_label,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    SetTextColor(draw->hDC, text_color);
    DrawTextW(draw->hDC, caption, -1, &label,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    (void)RestoreDC(draw->hDC, saved_state);
}
static void layout_children(HWND window) {
    RECT client;
    unsigned int width;
    unsigned int height;
    ReaperStudioLayout layout;
    int tree_width;
    int inspector_width;
    int output_height;
    int editor_left;
    int editor_right;
    int workspace_top = 56;
    const int panel_inset = 7;
    int workspace_bottom;
    int editor_width;
    GetClientRect(window, &client);
    width = (unsigned int)(client.right - client.left);
    height = (unsigned int)(client.bottom - client.top);
    if (!reaper_studio_layout_for_viewport(width, height, &layout)) return;
    g_studio.show_project_tree = layout.show_project_tree;
    g_studio.show_inspector = layout.show_inspector;
    tree_width = (int)layout.project_width;
    inspector_width = (int)layout.inspector_width;
    output_height = (int)layout.output_height;
    workspace_bottom = (int)height - 28;
    if (workspace_bottom < workspace_top + 80) workspace_bottom = workspace_top + 80;
    editor_left = layout.show_project_tree ? tree_width + 20 : 12;
    editor_right = (int)width - (layout.show_inspector ? inspector_width + 20 : 12);
    if (editor_right < editor_left + 240) editor_right = editor_left + 240;
    editor_width = editor_right - editor_left;
    if (g_studio.project_tree != NULL) {
        ShowWindow(g_studio.project_tree, layout.show_project_tree ? SW_SHOW : SW_HIDE);
        if (layout.show_project_tree)
            MoveWindow(g_studio.project_tree, panel_inset + 11, workspace_top + panel_inset,
                       tree_width > 12 ? tree_width - 12 : tree_width,
                       workspace_bottom - workspace_top - 2 * panel_inset, TRUE);
    }
    if (g_studio.inspector != NULL) {
        ShowWindow(g_studio.inspector, layout.show_inspector ? SW_SHOW : SW_HIDE);
        if (layout.show_inspector)
            MoveWindow(g_studio.inspector, (int)width - inspector_width - 6,
                       workspace_top + panel_inset,
                       inspector_width > 12 ? inspector_width - 12 : inspector_width,
                       workspace_bottom - workspace_top - 2 * panel_inset, TRUE);
    }
    MoveWindow(g_studio.editor, editor_left, workspace_top + panel_inset,
               editor_width, workspace_bottom - workspace_top - output_height - 8 - panel_inset, TRUE);
    MoveWindow(g_studio.output, editor_left,
               workspace_bottom - output_height + panel_inset,
               editor_width, output_height - 2 * panel_inset, TRUE);
    MoveWindow(g_studio.status, 0, (int)height - 28, (int)width, 28, TRUE);
    MoveWindow(g_studio.open_button, 12, 6, 80, 44, TRUE);
    MoveWindow(g_studio.save_button, 100, 6, 80, 44, TRUE);
    ShowWindow(g_studio.check_button, width >= 280u ? SW_SHOW : SW_HIDE);
    ShowWindow(g_studio.run_button, width >= 370u ? SW_SHOW : SW_HIDE);
    ShowWindow(g_studio.format_button, width >= 460u ? SW_SHOW : SW_HIDE);
    MoveWindow(g_studio.check_button, 188, 6, 84, 44, TRUE);
    MoveWindow(g_studio.run_button, 280, 6, 74, 44, TRUE);
    MoveWindow(g_studio.format_button, 362, 6, 84, 44, TRUE);
    ShowWindow(g_studio.folder_button, width >= 550u ? SW_SHOW : SW_HIDE);
    MoveWindow(g_studio.folder_button, 454, 6, 84, 44, TRUE);
    ShowWindow(g_studio.stop_button, width >= 640u ? SW_SHOW : SW_HIDE);
    MoveWindow(g_studio.stop_button, 546, 6, 74, 44, TRUE);
}

static HMENU create_main_menu(void) {
    HMENU menu = CreateMenu();
    HMENU file_menu = CreatePopupMenu();
    HMENU edit_menu = CreatePopupMenu();
    HMENU run_menu = CreatePopupMenu();
    HMENU studio_menu = CreatePopupMenu();
    if (menu == NULL || file_menu == NULL || edit_menu == NULL ||
        run_menu == NULL || studio_menu == NULL) return NULL;
    AppendMenuW(file_menu, MF_STRING, ID_FILE_NEW, L"New source\tCtrl+N");
    AppendMenuW(file_menu, MF_STRING, ID_FILE_OPEN, L"Open Source...\tCtrl+O");
    AppendMenuW(file_menu, MF_STRING, ID_PROJECT_OPEN_FOLDER, L"Open Project Folder...\tCtrl+Shift+O");
    AppendMenuW(file_menu, MF_STRING, ID_FILE_SAVE, L"Save\tCtrl+S");
    AppendMenuW(file_menu, MF_STRING, ID_FILE_SAVE_AS, L"Save As...\tCtrl+Shift+S");
    AppendMenuW(file_menu, MF_SEPARATOR, 0u, NULL);
    AppendMenuW(file_menu, MF_STRING, ID_FILE_EXIT, L"Exit");
    AppendMenuW(edit_menu, MF_STRING, ID_EDIT_UNDO, L"Undo\tCtrl+Z");
    AppendMenuW(edit_menu, MF_STRING, ID_EDIT_REDO, L"Redo\tCtrl+Y");
    AppendMenuW(edit_menu, MF_STRING, ID_EDIT_FORMAT, L"Format source\tCtrl+Shift+F");
    AppendMenuW(run_menu, MF_STRING, ID_RUN_CHECK, L"Check source\tShift+F5");
    AppendMenuW(run_menu, MF_STRING, ID_RUN_START, L"Run source\tF5");
    AppendMenuW(run_menu, MF_STRING, ID_RUN_STOP, L"Stop execution\tCtrl+F6");
    AppendMenuW(studio_menu, MF_STRING, ID_STUDIO_COMMAND_CENTER, L"Command Center...\\tCtrl+K");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)studio_menu, L"Studio");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)file_menu, L"File");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)edit_menu, L"Edit");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)run_menu, L"Run");
    return menu;
}

static void create_controls(HWND window) {
    DWORD edit_style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
        WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_NOHIDESEL;
    DWORD output_style = WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE |
        ES_AUTOVSCROLL | ES_READONLY;
    g_studio.window = window;
    g_studio.project_tree = CreateWindowExW(WS_EX_CLIENTEDGE, WC_TREEVIEWW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | TVS_HASLINES | TVS_LINESATROOT |
        TVS_HASBUTTONS | TVS_SHOWSELALWAYS, 0, 50, 220, 600,
        window, (HMENU)(INT_PTR)ID_PROJECT_TREE, g_instance, NULL);
    g_studio.editor = CreateWindowExW(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS, L"",
        edit_style, 240, 50, 800, 500, window,
        (HMENU)(INT_PTR)ID_EDITOR, g_instance, NULL);
    g_studio.output = CreateWindowExW(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS,
        L"Clo Reaper Studio native session ready.\r\nThe shell is native; language execution uses the installed Reaper reference runtime.",
        output_style, 240, 560, 800, 180, window,
        (HMENU)(INT_PTR)ID_OUTPUT, g_instance, NULL);
    g_studio.inspector = CreateWindowExW(WS_EX_CLIENTEDGE, MSFTEDIT_CLASS,
        L"DOCUMENT\r\nNo file open\r\n\r\nENGINE\r\nReaper reference runtime\r\n\r\nSHELL\r\nC17 + Win32",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
        1040, 50, 220, 600, window, (HMENU)(INT_PTR)ID_INSPECTOR, g_instance, NULL);
    g_studio.status = CreateWindowExW(0, L"STATIC", L"Ready - Reaper spatial shell",
        WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP,
        0, 760, 1200, 26, window, (HMENU)(INT_PTR)ID_STATUS, g_instance, NULL);
    g_studio.open_button = CreateWindowExW(0, L"BUTTON", L"Open",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | BS_NOTIFY,
        12, 6, 80, 44, window, (HMENU)(INT_PTR)ID_BUTTON_OPEN, g_instance, NULL);
    g_studio.save_button = CreateWindowExW(0, L"BUTTON", L"Save",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | BS_NOTIFY,
        100, 6, 80, 44, window, (HMENU)(INT_PTR)ID_BUTTON_SAVE, g_instance, NULL);
    g_studio.check_button = CreateWindowExW(0, L"BUTTON", L"Check",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        188, 6, 84, 44, window, (HMENU)(INT_PTR)ID_BUTTON_CHECK, g_instance, NULL);
    g_studio.run_button = CreateWindowExW(0, L"BUTTON", L"Run",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        280, 6, 74, 44, window, (HMENU)(INT_PTR)ID_BUTTON_RUN, g_instance, NULL);
    g_studio.format_button = CreateWindowExW(0, L"BUTTON", L"Format",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        362, 6, 84, 44, window, (HMENU)(INT_PTR)ID_BUTTON_FORMAT, g_instance, NULL);
    g_studio.folder_button = CreateWindowExW(0, L"BUTTON", L"Folder",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        454, 6, 84, 44, window, (HMENU)(INT_PTR)ID_BUTTON_FOLDER, g_instance, NULL);
    g_studio.stop_button = CreateWindowExW(0, L"BUTTON", L"Stop",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        546, 6, 74, 44, window, (HMENU)(INT_PTR)ID_BUTTON_STOP, g_instance, NULL);
    EnableWindow(g_studio.stop_button, FALSE);
    if (g_ui_font != NULL) {
        HWND controls[] = {g_studio.project_tree, g_studio.inspector, g_studio.status,
                           g_studio.open_button, g_studio.save_button,
                           g_studio.check_button, g_studio.run_button, g_studio.format_button, g_studio.folder_button, g_studio.stop_button};
        size_t index;
        for (index = 0u; index < sizeof controls / sizeof controls[0]; ++index)
            SendMessageW(controls[index], WM_SETFONT, (WPARAM)g_ui_font, TRUE);
    }
    if (g_editor_font != NULL) {
        SendMessageW(g_studio.editor, WM_SETFONT, (WPARAM)g_editor_font, TRUE);
        SendMessageW(g_studio.output, WM_SETFONT, (WPARAM)g_editor_font, TRUE);
    }
    TreeView_SetBkColor(g_studio.project_tree, COLOR_PANEL);
    TreeView_SetTextColor(g_studio.project_tree, COLOR_TEXT);
    TreeView_SetLineColor(g_studio.project_tree, COLOR_MUTED);
    SendMessageW(g_studio.editor, EM_SETLIMITTEXT, APP_MAX_SOURCE_BYTES, 0);
    SendMessageW(g_studio.editor, EM_SETEVENTMASK, 0, ENM_CHANGE | ENM_SELCHANGE);
    SendMessageW(g_studio.output, EM_SETLIMITTEXT, APP_MAX_OUTPUT_BYTES, 0);
    SendMessageW(g_studio.inspector, EM_SETLIMITTEXT, 32768u, 0);
    SendMessageW(g_studio.editor, EM_SETMODIFY, FALSE, 0);
    {
        HWND input_controls[] = {
            g_studio.project_tree, g_studio.editor, g_studio.output, g_studio.inspector,
            g_studio.status, g_studio.open_button, g_studio.save_button,
            g_studio.check_button, g_studio.run_button, g_studio.format_button,
            g_studio.folder_button, g_studio.stop_button
        };
        size_t index;
        for (index = 0u; index < sizeof input_controls / sizeof input_controls[0]; ++index) {
            if (input_controls[index] != NULL)
                (void)SetWindowSubclass(input_controls[index],
                    spatial_input_subclass_proc, 1u, 0u);
        }
    }
    refresh_project_tree();
    update_inspector();
}

static int show_command_center(void) {
    HMENU actions = CreatePopupMenu();
    POINT cursor;
    int selected;
    if (actions == NULL) return 0;

    AppendMenuW(actions, MF_STRING, ID_FILE_NEW, L"New source");
    AppendMenuW(actions, MF_STRING, ID_FILE_OPEN, L"Open source...");
    AppendMenuW(actions, MF_STRING, ID_PROJECT_OPEN_FOLDER, L"Open project folder...");
    AppendMenuW(actions, MF_SEPARATOR, 0u, NULL);
    AppendMenuW(actions, MF_STRING, ID_FILE_SAVE, L"Save source");
    AppendMenuW(actions, MF_STRING, ID_FILE_SAVE_AS, L"Save source as...");
    AppendMenuW(actions, MF_SEPARATOR, 0u, NULL);
    AppendMenuW(actions, MF_STRING, ID_EDIT_UNDO, L"Undo");
    AppendMenuW(actions, MF_STRING, ID_EDIT_REDO, L"Redo");
    AppendMenuW(actions, MF_STRING, ID_EDIT_FORMAT, L"Format source");
    AppendMenuW(actions, MF_SEPARATOR, 0u, NULL);
    AppendMenuW(actions, MF_STRING, ID_RUN_CHECK, L"Check source");
    AppendMenuW(actions, MF_STRING, ID_RUN_START, L"Run source");
    AppendMenuW(actions, MF_STRING, ID_RUN_STOP, L"Stop execution");

    if (!GetCursorPos(&cursor)) {
        cursor.x = 24;
        cursor.y = 72;
        ClientToScreen(g_studio.window, &cursor);
    }
    selected = (int)TrackPopupMenu(
        actions,
        TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
        cursor.x, cursor.y, 0, g_studio.window, NULL
    );
    DestroyMenu(actions);
    return selected;
}

static void handle_command(HWND window, int command_id) {
    switch (command_id) {
        case ID_STUDIO_COMMAND_CENTER: {
            const int selected = show_command_center();
            if (selected != 0) handle_command(window, selected);
            break;
        }
        case ID_FILE_NEW:
            if (confirm_discard_changes()) {
                g_studio.loading = 1;
                SetWindowTextW(g_studio.editor, L"");
                g_studio.loading = 0;
                g_studio.current_file[0] = L'\0';
                g_studio.dirty = 0;
                ++g_studio.revision;
                SendMessageW(g_studio.editor, EM_SETMODIFY, FALSE, 0);
                update_window_title();
                refresh_project_tree();
                update_inspector();
                schedule_syntax_highlight();
                set_status(L"New source buffer - Reaper .rpr");
            }
            break;
        case ID_FILE_OPEN:
        case ID_BUTTON_OPEN:
            open_source_file();
            break;
        case ID_PROJECT_OPEN_FOLDER:
        case ID_BUTTON_FOLDER:
            open_project_folder();
            break;
        case ID_FILE_SAVE:
        case ID_BUTTON_SAVE:
            (void)save_source_file();
            break;
        case ID_FILE_SAVE_AS: {
            wchar_t old_path[APP_MAX_PATH];
            wcsncpy(old_path, g_studio.current_file, APP_MAX_PATH - 1u);
            old_path[APP_MAX_PATH - 1u] = L'\0';
            g_studio.current_file[0] = L'\0';
            if (!save_source_file()) {
                wcsncpy(g_studio.current_file, old_path, APP_MAX_PATH - 1u);
                g_studio.current_file[APP_MAX_PATH - 1u] = L'\0';
                update_window_title();
            }
            break;
        }
        case ID_FILE_EXIT:
            SendMessageW(window, WM_CLOSE, 0, 0);
            break;
        case ID_EDIT_UNDO:
            SendMessageW(g_studio.editor, EM_UNDO, 0, 0);
            break;
        case ID_EDIT_REDO:
            SendMessageW(g_studio.editor, EM_REDO, 0, 0);
            break;
        case ID_RUN_CHECK:
        case ID_BUTTON_CHECK:
            start_engine(1);
            break;
        case ID_RUN_START:
        case ID_BUTTON_RUN:
            start_engine(0);
            break;
        case ID_RUN_STOP:
        case ID_BUTTON_STOP:
            stop_engine();
            break;
        case ID_EDIT_FORMAT:
        case ID_BUTTON_FORMAT:
            format_source();
            break;
        default:
            break;
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message,
                                    WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_CREATE: {
            BOOL animations_enabled = TRUE;
            create_controls(window);
            g_studio.pointer_x = 0.5;
            g_studio.pointer_y = 0.5;
            g_studio.window_active = 1;
            if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0,
                                      &animations_enabled, 0u))
                g_studio.reduced_motion = animations_enabled ? 0 : 1;
            if (!g_studio.reduced_motion)
                (void)SetTimer(window, ID_SPATIAL_REFRESH_TIMER, 50u, NULL);
            return 0;
        }
        case WM_SIZE:
            layout_children(window);
            InvalidateRect(window, NULL, TRUE);
            return 0;
        case WM_MOUSEMOVE:
            update_spatial_pointer();
            return 0;
        case WM_ACTIVATE:
            g_studio.window_active = LOWORD(wparam) != WA_INACTIVE;
            InvalidateRect(window, NULL, TRUE);
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(window, &paint);
            render_spatial_backdrop(dc);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_TIMER:
            if (wparam == ID_SPATIAL_REFRESH_TIMER) {
                if (!IsIconic(window)) InvalidateRect(window, NULL, TRUE);
                return 0;
            }
            if (wparam == ID_SYNTAX_HIGHLIGHT_TIMER) {
                KillTimer(window, ID_SYNTAX_HIGHLIGHT_TIMER);
                highlight_source_tokens();
                return 0;
            }
            break;
        case WM_COMMAND:
            if (HIWORD(wparam) == EN_CHANGE && LOWORD(wparam) == ID_EDITOR) {
                mark_editor_changed();
                return 0;
            }
            handle_command(window, LOWORD(wparam));
            return 0;
        case WM_NOTIFY: {
            const NMHDR *header = (const NMHDR *)lparam;
            if (header != NULL && header->idFrom == ID_PROJECT_TREE) {
                if (header->code == TVN_DELETEITEMW) {
                    const NMTREEVIEWW *tree_event = (const NMTREEVIEWW *)lparam;
                    free((void *)tree_event->itemOld.lParam);
                    return 0;
                }
                if (header->code == NM_DBLCLK) {
                    HTREEITEM selected = TreeView_GetSelection(g_studio.project_tree);
                    TVITEMW item;
                    const wchar_t *selected_path;
                    DWORD attributes;
                    ZeroMemory(&item, sizeof item);
                    item.mask = TVIF_PARAM;
                    item.hItem = selected;
                    if (selected != NULL &&
                        TreeView_GetItem(g_studio.project_tree, &item) &&
                        item.lParam != 0) {
                        selected_path = (const wchar_t *)item.lParam;
                        attributes = GetFileAttributesW(selected_path);
                        if (attributes != INVALID_FILE_ATTRIBUTES &&
                            (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u) {
                            (void)TreeView_Expand(g_studio.project_tree, selected, TVE_TOGGLE);
                        } else if (attributes != INVALID_FILE_ATTRIBUTES) {
                            const wchar_t *extension = wcsrchr(selected_path, L'.');
                            if (extension != NULL &&
                                (_wcsicmp(extension, L".rpr") == 0 ||
                                 _wcsicmp(extension, L".most") == 0)) {
                                if (confirm_discard_changes())
                                    load_source_path(selected_path);
                            } else {
                                set_status(L"Select a Reaper .rpr or .most source file");
                            }
                        }
                    }
                    return 0;
                }
            }
            if (header != NULL && header->idFrom == ID_EDITOR) {
                if (header->code == EN_CHANGE) mark_editor_changed();
                else if (header->code == EN_SELCHANGE) update_inspector();
                return 0;
            }
            break;
        }
        case WM_DRAWITEM:
            draw_toolbar_button((const DRAWITEMSTRUCT *)lparam);
            return TRUE;
        case WM_CTLCOLOREDIT:
            SetTextColor((HDC)wparam, COLOR_TEXT);
            SetBkColor((HDC)wparam, COLOR_PANEL);
            return (LRESULT)g_panel_brush;
        case WM_CTLCOLORSTATIC:
            SetTextColor((HDC)wparam, COLOR_TEXT);
            SetBkColor((HDC)wparam, COLOR_PANEL_ELEVATED);
            return (LRESULT)g_elevated_brush;
        case WM_CTLCOLORBTN:
            SetTextColor((HDC)wparam, COLOR_TEXT);
            SetBkColor((HDC)wparam, COLOR_PANEL_ELEVATED);
            return (LRESULT)g_elevated_brush;
        case WM_ERASEBKGND:
            return 1;
        case WM_ENGINE_FINISHED: {
            EngineResult *result = (EngineResult *)lparam;
            if (result != NULL) {
                if (reaper_studio_worker_result_is_current(
                        g_studio.revision, result->revision, 1)) {
                    if (result->output != NULL)
                        append_output_utf8(result->output, result->length);
                } else {
                    append_output_wide(L"Worker output discarded because the source changed while the task was running.\r\n");
                }
                if (result->cancelled) {
                    set_status(L"Execution stopped - cancellation acknowledged");
                } else if (result->exit_code == 0u) {
                    set_status(result->check_only
                        ? L"Static check complete - reference runtime"
                        : L"Execution complete - reference runtime");
                } else {
                    set_status(L"Runtime task failed - inspect diagnostics");
                }
                free(result->output);
                free(result);
            } else {
                append_output_wide(L"Runtime worker could not allocate its result buffer.\r\n");
                set_status(L"Runtime worker failed before execution");
            }
            g_studio.running = 0;
            if (g_studio.runtime_thread != NULL) {
                (void)WaitForSingleObject(g_studio.runtime_thread, INFINITE);
                CloseHandle(g_studio.runtime_thread);
                g_studio.runtime_thread = NULL;
            }
            if (g_studio.runtime_cancel_event != NULL) {
                CloseHandle(g_studio.runtime_cancel_event);
                g_studio.runtime_cancel_event = NULL;
            }
            EnableWindow(g_studio.check_button, TRUE);
            EnableWindow(g_studio.run_button, TRUE);
            EnableWindow(g_studio.stop_button, FALSE);
            if (g_studio.close_when_finished) {
                g_studio.close_when_finished = 0;
                (void)PostMessageW(window, WM_CLOSE, 0, 0);
            }
            return 0;
        }
        case WM_CLOSE:
            if (g_studio.running) {
                g_studio.close_when_finished = 1;
                stop_engine();
                return 0;
            }
            if (!confirm_discard_changes()) return 0;
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            KillTimer(window, ID_SPATIAL_REFRESH_TIMER);
            if (g_studio.spatial_renderer != NULL) {
                reaper_studio_spatial_renderer_destroy(g_studio.spatial_renderer);
                g_studio.spatial_renderer = NULL;
            }
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window, message, wparam, lparam);
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous,
                    PWSTR command_line, int show_command) {
    WNDCLASSEXW window_class;
    HWND window;
    MSG message;
    HACCEL accelerators;
    INITCOMMONCONTROLSEX common_controls;
    (void)previous;
    (void)command_line;
    {
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        if (user32 != NULL) {
            typedef BOOL (WINAPI *SetDpiContextFunction)(HANDLE);
            SetDpiContextFunction set_dpi = (SetDpiContextFunction)(void *)
                GetProcAddress(user32, "SetProcessDpiAwarenessContext");
            if (set_dpi != NULL) (void)set_dpi((HANDLE)(INT_PTR)-4);
        }
    }
    g_instance = instance;
    g_spatial_manifest_valid = load_spatial_manifest_resource();
    if (!g_spatial_manifest_valid) {
        reaper_studio_spatial_manifest_default(&g_spatial_manifest);
    }
    g_com_initialized = SUCCEEDED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED));
    ZeroMemory(&common_controls, sizeof common_controls);
    common_controls.dwSize = sizeof common_controls;
    common_controls.dwICC = ICC_TREEVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&common_controls);
    g_richedit_module = LoadLibraryW(L"Msftedit.dll");
    if (g_richedit_module == NULL) {
        MessageBoxW(NULL, L"Windows Rich Edit (Msftedit.dll) is required.",
                    APP_TITLE, MB_ICONERROR);
        if (g_com_initialized) CoUninitialize();
        return 1;
    }
    g_background_brush = CreateSolidBrush(COLOR_BG);
    g_panel_brush = CreateSolidBrush(COLOR_PANEL);
    g_elevated_brush = CreateSolidBrush(COLOR_PANEL_ELEVATED);
    g_ui_font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    g_editor_font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Cascadia Code");
    ZeroMemory(&window_class, sizeof window_class);
    window_class.cbSize = sizeof window_class;
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    window_class.hbrBackground = g_background_brush;
    window_class.lpszClassName = APP_CLASS_NAME;
    if (!RegisterClassExW(&window_class)) return 1;
    window = CreateWindowExW(0, APP_CLASS_NAME, APP_TITLE,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1600, 900,
        NULL, create_main_menu(), instance, NULL);
    if (window == NULL) return 1;
    {
        ACCEL keys[] = {
            {FVIRTKEY | FCONTROL, 'N', ID_FILE_NEW},
            {FVIRTKEY | FCONTROL, 'O', ID_FILE_OPEN},
            {FVIRTKEY | FCONTROL | FSHIFT, 'O', ID_PROJECT_OPEN_FOLDER},
            {FVIRTKEY | FCONTROL, 'S', ID_FILE_SAVE},
            {FVIRTKEY | FCONTROL | FSHIFT, 'S', ID_FILE_SAVE_AS},
            {FVIRTKEY | FCONTROL, 'Z', ID_EDIT_UNDO},
            {FVIRTKEY | FCONTROL, 'Y', ID_EDIT_REDO},
            {FVIRTKEY | FCONTROL | FSHIFT, 'F', ID_EDIT_FORMAT},
            {FVIRTKEY | FCONTROL, 'K', ID_STUDIO_COMMAND_CENTER},
            {FVIRTKEY | FCONTROL, VK_F6, ID_RUN_STOP},
            {FVIRTKEY, VK_F5, ID_RUN_START},
            {FVIRTKEY | FSHIFT, VK_F5, ID_RUN_CHECK}
        };
        accelerators = CreateAcceleratorTableW(keys, (int)(sizeof keys / sizeof keys[0]));
    }
    ShowWindow(window, show_command);
    UpdateWindow(window);
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        if (accelerators == NULL ||
            (!TranslateAcceleratorW(window, accelerators, &message) &&
             !IsDialogMessageW(window, &message))) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (accelerators != NULL) DestroyAcceleratorTable(accelerators);
    if (g_editor_font != NULL) DeleteObject(g_editor_font);
    if (g_ui_font != NULL) DeleteObject(g_ui_font);
    if (g_background_brush != NULL) DeleteObject(g_background_brush);
    if (g_panel_brush != NULL) DeleteObject(g_panel_brush);
    if (g_elevated_brush != NULL) DeleteObject(g_elevated_brush);
    if (g_richedit_module != NULL) FreeLibrary(g_richedit_module);
    if (g_com_initialized) CoUninitialize();
    return (int)message.wParam;
}
