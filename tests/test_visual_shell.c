#include "reaper/visual_shell.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static int near(double a,double b,double e) { return fabs(a-b)<=e; }

int main(void) {
    const ReaperVisualOklch source={0.72,0.24,84.0};
    const ReaperVisualOklch invalid={0.72,0.61,84.0};
    const ReaperVisualSrgb black={0.0,0.0,0.0}, white={1.0,1.0,1.0};
    const ReaperVisualSrgb red={0.9059,0.2980,0.2353}, green={0.1725,0.6275,0.1725};
    const ReaperVisualSrgb cobalt_samples[10]={
        {14.0/255.0,77.0/255.0,164.0/255.0},
        {0.0,62.0/255.0,149.0/255.0},
        {0.0,61.0/255.0,147.0/255.0},
        {0.0,71.0/255.0,171.0/255.0},
        {31.0/255.0,88.0/255.0,220.0/255.0},
        {36.0/255.0,91.0/255.0,231.0/255.0},
        {0.0,61.0/255.0,148.0/255.0},
        {0.0,66.0/255.0,158.0/255.0},
        {29.0/255.0,84.0/255.0,214.0/255.0},
        {0.0,71.0/255.0,171.0/255.0}
    };
    const ReaperVisualSrgb accent_samples[10]={
        {14.0/255.0,165.0/255.0,233.0/255.0},
        {14.0/255.0,165.0/255.0,233.0/255.0},
        {14.0/255.0,165.0/255.0,233.0/255.0},
        {14.0/255.0,165.0/255.0,233.0/255.0},
        {14.0/255.0,165.0/255.0,233.0/255.0},
        {14.0/255.0,165.0/255.0,233.0/255.0},
        {99.0/255.0,102.0/255.0,241.0/255.0},
        {92.0/255.0,107.0/255.0,192.0/255.0},
        {6.0/255.0,182.0/255.0,212.0/255.0},
        {99.0/255.0,102.0/255.0,241.0/255.0}
    };
    const ReaperVisualSrgb invalid_samples[1]={{1.1,0.0,0.0}};
    const ReaperVisualSrgb unchanged={0.2,0.3,0.4};
    ReaperVisualSrgb blended={-1.0,-1.0,-1.0};
    ReaperVisualSrgb encoded={-1.0,-1.0,-1.0};
    ReaperVisualGlassProfile glass={0.0,0.0,0.0,0.0};
    ReaperVisualButtonProfile button={0.0,0.0,0.0,0.0,0,0};
    ReaperVisualSpringState state={0.0,0.0}, next={-1.0,-1.0};
    double lc=0.0, delta=0.0;
    int passed=0;

    assert(reaper_visual_oklch_to_srgb(&source,&encoded));
    assert(encoded.red>=0.0 && encoded.red<=1.0);
    assert(encoded.green>=0.0 && encoded.green<=1.0);
    assert(encoded.blue>=0.0 && encoded.blue<=1.0);
    assert(!reaper_visual_oklch_to_srgb(&invalid,&encoded));

    assert(reaper_visual_blend_srgb_linear(cobalt_samples,10u,&blended));
    assert(near(blended.red,15.0/255.0,0.003));
    assert(near(blended.green,74.0/255.0,0.003));
    assert(near(blended.blue,181.0/255.0,0.003));
    assert(reaper_visual_blend_srgb_linear(accent_samples,10u,&blended));
    assert(near(blended.red,55.0/255.0,0.012));
    assert(near(blended.green,152.0/255.0,0.012));
    assert(near(blended.blue,229.0/255.0,0.012));
    blended=unchanged;
    assert(!reaper_visual_blend_srgb_linear(invalid_samples,1u,&blended));
    assert(near(blended.red,unchanged.red,1e-12));
    assert(near(blended.green,unchanged.green,1e-12));
    assert(near(blended.blue,unchanged.blue,1e-12));
    assert(!reaper_visual_blend_srgb_linear(cobalt_samples,0u,&blended));
    assert(!reaper_visual_blend_srgb_linear(cobalt_samples,65u,&blended));

    assert(reaper_visual_apca_lc_098g(&black,&white,&lc));
    assert(lc>100.0 && lc<110.0);
    assert(reaper_visual_contrast_gate(lc,75.0,&passed) && passed==1);
    assert(reaper_visual_contrast_gate(lc,110.0,&passed) && passed==0);
    assert(reaper_visual_apca_lc_098g(&white,&black,&lc));
    assert(lc< -100.0 && lc> -115.0);
    assert(reaper_visual_contrast_gate(lc,75.0,&passed) && passed==1);
    assert(reaper_visual_apca_lc_098g(&white,&white,&lc) && lc==0.0);
    assert(!reaper_visual_contrast_gate(NAN,75.0,&passed));

    assert(reaper_visual_cvd_delta_e76(&red,&green,REAPER_VISUAL_CVD_PROTANOPIA,&delta));
    assert(isfinite(delta) && delta>=0.0);
    assert(reaper_visual_cvd_delta_e76(&red,&green,REAPER_VISUAL_CVD_DEUTERANOPIA,&delta));
    assert(isfinite(delta) && delta>=0.0);
    assert(reaper_visual_cvd_delta_e76(&red,&green,REAPER_VISUAL_CVD_TRITANOPIA,&delta));
    assert(isfinite(delta) && delta>=0.0);
    assert(reaper_visual_cvd_delta_e76(&red,&red,REAPER_VISUAL_CVD_DEUTERANOPIA,&delta));
    assert(near(delta,0.0,1e-9));
    assert(!reaper_visual_cvd_delta_e76(&red,&green,(ReaperVisualCvdType)9,&delta));

    assert(reaper_visual_glass_profile(0.0,0.0,0.0,0,&glass));
    assert(near(glass.index_of_refraction,1.0,1e-12));
    assert(near(glass.blur_radius_px,0.0,1e-12));
    assert(reaper_visual_glass_profile(1.0,1.0,1.0,1,&glass));
    assert(near(glass.index_of_refraction,1.45,1e-12));
    assert(near(glass.blur_radius_px,18.0,1e-12));
    assert(glass.edge_highlight>0.7 && glass.volumetric_emission>0.3);
    assert(!reaper_visual_glass_profile(1.1,0.0,0.0,0,&glass));

    assert(reaper_visual_button_profile(REAPER_VISUAL_BUTTON_IDLE,0,0,&button));
    assert(near(button.emission,0.20,1e-12) && button.focus_ring_visible==0);
    assert(reaper_visual_button_profile(REAPER_VISUAL_BUTTON_HOVER,1,0,&button));
    assert(near(button.z_offset,2.0,1e-12) && button.focus_ring_visible==1);
    assert(reaper_visual_button_profile(REAPER_VISUAL_BUTTON_PRESSED,0,0,&button));
    assert(near(button.scale,0.96,1e-12) && button.haptic_pulse==1);
    assert(reaper_visual_button_profile(REAPER_VISUAL_BUTTON_PRESSED,0,1,&button));
    assert(near(button.scale,1.0,1e-12));
    assert(reaper_visual_button_profile(REAPER_VISUAL_BUTTON_DISABLED,0,0,&button));
    assert(near(button.shadow_strength,0.0,1e-12) && button.haptic_pulse==0);

    assert(reaper_visual_spring_step(&state,1.0,1.0,100.0,20.0,1.0/60.0,&next));
    assert(next.position>state.position && next.velocity>0.0);
    state=next;
    assert(reaper_visual_spring_step(&state,1.0,1.0,100.0,20.0,0.0,&next));
    assert(near(next.position,state.position,1e-12));
    assert(!reaper_visual_spring_step(&state,1.0,1.0,100.0,20.0,0.1,&next));

    assert(reaper_visual_frame_budget(16000u,60u,&passed) && passed==1);
    assert(reaper_visual_frame_budget(17000u,60u,&passed) && passed==0);
    assert(reaper_visual_frame_budget(8000u,120u,&passed) && passed==1);
    assert(reaper_visual_frame_budget(8500u,120u,&passed) && passed==0);
    assert(!reaper_visual_frame_budget(10000u,90u,&passed));

    puts("Reaper native visual-shell tests passed.");
    return 0;
}
