#include "reaper/ui_host_x11.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    ReaperUiX11Callbacks callbacks;
    ReaperUiX11Host *host = NULL;
    memset(&callbacks, 0, sizeof callbacks);
    assert(reaper_ui_x11_host_create("reaper-display-that-does-not-exist:99999",
        "Reaper X11 test", 320u, 180u, &callbacks, NULL, &host) == REAPER_UI_X11_NO_DISPLAY);
    assert(host == NULL);
    puts("Reaper X11 host unavailable-path test passed.");
    return 0;
}
