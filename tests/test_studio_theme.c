#include "reaper/studio_theme.h"

int main(void)
{
    if (REAPER_STUDIO_ACCENT_R != 255 ||
        REAPER_STUDIO_ACCENT_G != 230 ||
        REAPER_STUDIO_ACCENT_B != 0) return 1;
    if (REAPER_STUDIO_CONTROL_MIN_HEIGHT < 40) return 2;
    if (REAPER_STUDIO_FOCUS_WIDTH != 2) return 3;
    if (REAPER_STUDIO_BG_R >= REAPER_STUDIO_PANEL_R) return 4;
    return 0;
}
