#include "reaper/ui_host_x11.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_UI_X11_MAX_EDGE 16384u
#define REAPER_UI_X11_MAX_BYTES (256u * 1024u * 1024u)
#define REAPER_UI_X11_MAX_DAMAGE 64u
#define REAPER_UI_X11_KEY_BYTES 64

struct ReaperUiX11Host {
    Display *display;
    int screen;
    Window window;
    GC gc;
    Visual *visual;
    int depth;
    Atom close_atom;
    uint32_t width;
    uint32_t height;
    int closed;
    ReaperUiX11Callbacks callbacks;
    void *context;
};

static int surface_bounds_valid(uint32_t width, uint32_t height, size_t stride,
                                size_t *row_bytes, size_t *total_bytes) {
    if (width == 0u || height == 0u || width > REAPER_UI_X11_MAX_EDGE ||
        height > REAPER_UI_X11_MAX_EDGE) return 0;
    if ((size_t)width > SIZE_MAX / 4u) return 0;
    *row_bytes = (size_t)width * 4u;
    if (stride < *row_bytes || stride > SIZE_MAX / height) return 0;
    *total_bytes = stride * height;
    return *total_bytes <= REAPER_UI_X11_MAX_BYTES;
}

static unsigned long scale_channel(uint8_t channel, unsigned long mask) {
    unsigned int shift = 0u;
    unsigned long maximum;
    while (shift < sizeof(mask) * CHAR_BIT && ((mask >> shift) & 1ul) == 0ul) ++shift;
    maximum = mask >> shift;
    if (maximum == 0ul) return 0ul;
    return ((((unsigned long)channel * maximum + 127ul) / 255ul) << shift) & mask;
}

static unsigned long pixel_from_rgba(const ReaperUiX11Host *host, const uint8_t *rgba) {
    return scale_channel(rgba[0], host->visual->red_mask) |
           scale_channel(rgba[1], host->visual->green_mask) |
           scale_channel(rgba[2], host->visual->blue_mask);
}

static int rect_to_bounds(const ReaperUiRect *rect, uint32_t width, uint32_t height,
                          int *x, int *y, unsigned int *w, unsigned int *h) {
    double left, top, right, bottom;
    if (rect == NULL || !isfinite(rect->x) || !isfinite(rect->y) ||
        !isfinite(rect->width) || !isfinite(rect->height) ||
        rect->width <= 0.0 || rect->height <= 0.0) return 0;
    left = floor(rect->x);
    top = floor(rect->y);
    right = ceil(rect->x + rect->width);
    bottom = ceil(rect->y + rect->height);
    if (left < 0.0) left = 0.0;
    if (top < 0.0) top = 0.0;
    if (right > (double)width) right = (double)width;
    if (bottom > (double)height) bottom = (double)height;
    if (right <= left || bottom <= top) return 0;
    *x = (int)left;
    *y = (int)top;
    *w = (unsigned int)(right - left);
    *h = (unsigned int)(bottom - top);
    return 1;
}

ReaperUiX11Result reaper_ui_x11_host_create(const char *display_name, const char *title,
                                            uint32_t width, uint32_t height,
                                            const ReaperUiX11Callbacks *callbacks,
                                            void *context, ReaperUiX11Host **out_host) {
    ReaperUiX11Host *host;
    XSetWindowAttributes attributes;
    if (out_host == NULL || callbacks == NULL || width == 0u || height == 0u ||
        width > REAPER_UI_X11_MAX_EDGE || height > REAPER_UI_X11_MAX_EDGE)
        return REAPER_UI_X11_INVALID_ARGUMENT;
    *out_host = NULL;
    host = (ReaperUiX11Host *)calloc(1u, sizeof *host);
    if (host == NULL) return REAPER_UI_X11_CAPACITY_EXCEEDED;
    host->display = XOpenDisplay(display_name);
    if (host->display == NULL) {
        free(host);
        return REAPER_UI_X11_NO_DISPLAY;
    }
    host->screen = DefaultScreen(host->display);
    host->visual = DefaultVisual(host->display, host->screen);
    host->depth = DefaultDepth(host->display, host->screen);
    host->width = width;
    host->height = height;
    host->callbacks = *callbacks;
    host->context = context;

    attributes.event_mask = ExposureMask | StructureNotifyMask | PointerMotionMask |
                            ButtonPressMask | ButtonReleaseMask | KeyPressMask;
    attributes.background_pixel = BlackPixel(host->display, host->screen);
    host->window = XCreateWindow(host->display, RootWindow(host->display, host->screen),
        0, 0, width, height, 0, host->depth, InputOutput, host->visual,
        CWEventMask | CWBackPixel, &attributes);
    if (host->window == None) {
        XCloseDisplay(host->display);
        free(host);
        return REAPER_UI_X11_SYSTEM_ERROR;
    }
    host->gc = XCreateGC(host->display, host->window, 0, NULL);
    if (host->gc == NULL) {
        XDestroyWindow(host->display, host->window);
        XCloseDisplay(host->display);
        free(host);
        return REAPER_UI_X11_SYSTEM_ERROR;
    }
    host->close_atom = XInternAtom(host->display, "WM_DELETE_WINDOW", False);
    (void)XSetWMProtocols(host->display, host->window, &host->close_atom, 1);
    XStoreName(host->display, host->window, title != NULL ? title : "Reaper UI");
    XMapWindow(host->display, host->window);
    XFlush(host->display);
    *out_host = host;
    return REAPER_UI_X11_OK;
}

void reaper_ui_x11_host_destroy(ReaperUiX11Host *host) {
    if (host == NULL) return;
    if (host->display != NULL) {
        if (host->gc != NULL) XFreeGC(host->display, host->gc);
        if (host->window != None) XDestroyWindow(host->display, host->window);
        XCloseDisplay(host->display);
    }
    free(host);
}

static uint32_t modifiers_from_state(unsigned int state) {
    uint32_t result = 0u;
    if ((state & ShiftMask) != 0u) result |= 1u;
    if ((state & ControlMask) != 0u) result |= 2u;
    if ((state & Mod1Mask) != 0u) result |= 4u;
    if ((state & Mod4Mask) != 0u) result |= 8u;
    return result;
}

ReaperUiX11Result reaper_ui_x11_host_pump(ReaperUiX11Host *host, size_t maximum_events,
                                           size_t *out_processed) {
    size_t processed = 0u;
    if (host == NULL || out_processed == NULL) return REAPER_UI_X11_INVALID_ARGUMENT;
    *out_processed = 0u;
    while (processed < maximum_events && XPending(host->display) > 0) {
        XEvent event;
        XNextEvent(host->display, &event);
        ++processed;
        switch (event.type) {
            case ConfigureNotify:
                if (event.xconfigure.width > 0 && event.xconfigure.height > 0 &&
                    ((uint32_t)event.xconfigure.width != host->width ||
                     (uint32_t)event.xconfigure.height != host->height)) {
                    host->width = (uint32_t)event.xconfigure.width;
                    host->height = (uint32_t)event.xconfigure.height;
                    if (host->callbacks.resized != NULL)
                        host->callbacks.resized(host->context, host->width, host->height);
                }
                break;
            case Expose:
                if (host->callbacks.exposed != NULL) {
                    ReaperUiRect region = {(double)event.xexpose.x, (double)event.xexpose.y,
                                           (double)event.xexpose.width, (double)event.xexpose.height};
                    host->callbacks.exposed(host->context, &region);
                }
                break;
            case MotionNotify:
                if (host->callbacks.pointer != NULL)
                    host->callbacks.pointer(host->context, REAPER_UI_X11_POINTER_MOVE,
                        event.xmotion.x, event.xmotion.y, 0u, modifiers_from_state(event.xmotion.state));
                break;
            case ButtonPress:
            case ButtonRelease:
                if (host->callbacks.pointer != NULL)
                    host->callbacks.pointer(host->context,
                        event.type == ButtonPress ? REAPER_UI_X11_POINTER_DOWN : REAPER_UI_X11_POINTER_UP,
                        event.xbutton.x, event.xbutton.y, event.xbutton.button,
                        modifiers_from_state(event.xbutton.state));
                break;
            case KeyPress: {
                char text[REAPER_UI_X11_KEY_BYTES];
                KeySym symbol = NoSymbol;
                XComposeStatus compose = {0};
                int bytes = XLookupString(&event.xkey, text, (int)sizeof text, &symbol, &compose);
                if (host->callbacks.key != NULL)
                    host->callbacks.key(host->context, (uint64_t)symbol, text,
                        bytes > 0 ? (size_t)bytes : 0u, modifiers_from_state(event.xkey.state));
                break;
            }
            case ClientMessage:
                if ((Atom)event.xclient.data.l[0] == host->close_atom) {
                    host->closed = 1;
                    if (host->callbacks.closed != NULL) host->callbacks.closed(host->context);
                }
                break;
            default:
                break;
        }
    }
    *out_processed = processed;
    return REAPER_UI_X11_OK;
}

ReaperUiX11Result reaper_ui_x11_host_invalidate(ReaperUiX11Host *host,
                                                 const ReaperUiRect *region) {
    int x, y;
    unsigned int width, height;
    if (host == NULL || !rect_to_bounds(region, host->width, host->height, &x, &y, &width, &height))
        return REAPER_UI_X11_INVALID_ARGUMENT;
    XClearArea(host->display, host->window, x, y, width, height, True);
    XFlush(host->display);
    return REAPER_UI_X11_OK;
}

ReaperUiX11Result reaper_ui_x11_host_present_rgba8(ReaperUiX11Host *host,
                                                    const uint8_t *pixels,
                                                    uint32_t width, uint32_t height,
                                                    size_t stride,
                                                    const ReaperUiRect *dirty_regions,
                                                    size_t dirty_count) {
    size_t row_bytes, total_bytes, index;
    ReaperUiRect full = {0.0, 0.0, (double)width, (double)height};
    if (host == NULL || pixels == NULL || dirty_count > REAPER_UI_X11_MAX_DAMAGE ||
        (dirty_count != 0u && dirty_regions == NULL) ||
        !surface_bounds_valid(width, height, stride, &row_bytes, &total_bytes))
        return REAPER_UI_X11_INVALID_ARGUMENT;
    (void)row_bytes;
    (void)total_bytes;
    for (index = 0u; index < (dirty_count == 0u ? 1u : dirty_count); ++index) {
        const ReaperUiRect *region = dirty_count == 0u ? &full : &dirty_regions[index];
        int left, top;
        unsigned int w, h, x, y;
        XImage *image;
        size_t allocation;
        if (!rect_to_bounds(region, width, height, &left, &top, &w, &h)) continue;
        image = XCreateImage(host->display, host->visual, (unsigned int)host->depth,
                             ZPixmap, 0, NULL, w, h, 32, 0);
        if (image == NULL) return REAPER_UI_X11_SYSTEM_ERROR;
        if (image->bytes_per_line <= 0 ||
            (size_t)image->bytes_per_line > SIZE_MAX / h) {
            image->data = NULL;
            XDestroyImage(image);
            return REAPER_UI_X11_CAPACITY_EXCEEDED;
        }
        allocation = (size_t)image->bytes_per_line * h;
        image->data = (char *)calloc(1u, allocation);
        if (image->data == NULL) {
            XDestroyImage(image);
            return REAPER_UI_X11_CAPACITY_EXCEEDED;
        }
        for (y = 0u; y < h; ++y) for (x = 0u; x < w; ++x) {
            const uint8_t *rgba = pixels + (size_t)(top + (int)y) * stride +
                                  (size_t)(left + (int)x) * 4u;
            XPutPixel(image, (int)x, (int)y, pixel_from_rgba(host, rgba));
        }
        XPutImage(host->display, host->window, host->gc, image, 0, 0, left, top, w, h);
        XDestroyImage(image);
    }
    XFlush(host->display);
    return REAPER_UI_X11_OK;
}

uint64_t reaper_ui_x11_host_window_id(const ReaperUiX11Host *host) {
    return host == NULL ? 0u : (uint64_t)host->window;
}

const char *reaper_ui_x11_result_name(ReaperUiX11Result result) {
    switch (result) {
        case REAPER_UI_X11_OK: return "ok";
        case REAPER_UI_X11_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_UI_X11_NO_DISPLAY: return "no-display";
        case REAPER_UI_X11_SYSTEM_ERROR: return "system-error";
        case REAPER_UI_X11_CAPACITY_EXCEEDED: return "capacity-exceeded";
        default: return "unknown";
    }
}
