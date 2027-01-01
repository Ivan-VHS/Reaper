#ifndef REAPER_VISUAL_SHELL_H
#define REAPER_VISUAL_SHELL_H

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_VISUAL_TRIAD22_TOKEN_COUNT 22u
#define REAPER_VISUAL_GLASS_MAX_BLUR_PX 18.0
#define REAPER_VISUAL_FRAME_BUDGET_60_US 16666u
#define REAPER_VISUAL_FRAME_BUDGET_120_US 8333u

#include <stddef.h>

typedef struct { double lightness, chroma, hue_degrees; } ReaperVisualOklch;
typedef struct { double red, green, blue; } ReaperVisualSrgb;

typedef enum {
    REAPER_VISUAL_CVD_PROTANOPIA = 0,
    REAPER_VISUAL_CVD_DEUTERANOPIA = 1,
    REAPER_VISUAL_CVD_TRITANOPIA = 2
} ReaperVisualCvdType;

typedef enum {
    REAPER_VISUAL_BUTTON_IDLE = 0,
    REAPER_VISUAL_BUTTON_HOVER = 1,
    REAPER_VISUAL_BUTTON_PRESSED = 2,
    REAPER_VISUAL_BUTTON_DISABLED = 3
} ReaperVisualButtonState;

typedef struct {
    double index_of_refraction, blur_radius_px, edge_highlight, volumetric_emission;
} ReaperVisualGlassProfile;

typedef struct {
    double scale, emission, z_offset, shadow_strength;
    int haptic_pulse, focus_ring_visible;
} ReaperVisualButtonProfile;

typedef struct { double position, velocity; } ReaperVisualSpringState;

/* Outputs are modified only after every input has passed validation. */
int reaper_visual_oklch_to_srgb(const ReaperVisualOklch *source, ReaperVisualSrgb *output);
/* Equal-weight sRGB palette blend performed in linear-light space. */
int reaper_visual_blend_srgb_linear(const ReaperVisualSrgb *samples, size_t sample_count,
                                    ReaperVisualSrgb *output);
/* Local SAPC/APCA 0.0.98G-4g measurement adapter; not the official APCA-W3 package. */
int reaper_visual_apca_lc_098g(const ReaperVisualSrgb *text, const ReaperVisualSrgb *background, double *lc);
int reaper_visual_contrast_gate(double lc, double minimum_lc, int *passed);
/* Machado, Oliveira & Fernandes (2009), severity 1.0 matrices; distance is CIE76 Delta E. */
int reaper_visual_cvd_delta_e76(const ReaperVisualSrgb *first, const ReaperVisualSrgb *second,
                                ReaperVisualCvdType deficiency, double *delta_e);
/* Material and button profiles are renderer descriptors, not GPU render operations. */
int reaper_visual_glass_profile(double data_density, double background_luminance, double motion_speed,
                                int focused, ReaperVisualGlassProfile *profile);
int reaper_visual_button_profile(ReaperVisualButtonState state, int focused, int reduce_motion,
                                 ReaperVisualButtonProfile *profile);
/* Bounded semi-implicit spring step; the caller owns UI scheduling and timestamps. */
int reaper_visual_spring_step(const ReaperVisualSpringState *current, double target, double mass,
                              double stiffness, double damping, double delta_seconds,
                              ReaperVisualSpringState *next);
int reaper_visual_frame_budget(unsigned int frame_time_us, unsigned int target_fps, int *full_fidelity);

#ifdef __cplusplus
}
#endif
#endif
