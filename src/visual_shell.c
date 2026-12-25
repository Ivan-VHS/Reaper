#include "reaper/visual_shell.h"

#include <math.h>
#include <stddef.h>

static int in_range(double x, double lo, double hi) { return isfinite(x) && x >= lo && x <= hi; }
static double clamp01(double x) { return x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x); }
static double decode_srgb(double x) { return x <= 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4); }
static double encode_srgb(double x) { return x <= 0.0031308 ? 12.92 * x : 1.055 * pow(x, 1.0 / 2.4) - 0.055; }

static void oklab_linear_rgb(double L, double a, double b, double *r, double *g, double *blue) {
    const double lp = L + 0.3963377774 * a + 0.2158037573 * b;
    const double mp = L - 0.1055613458 * a - 0.0638541728 * b;
    const double sp = L - 0.0894841775 * a - 1.2914855480 * b;
    const double l = lp * lp * lp, m = mp * mp * mp, s = sp * sp * sp;
    *r = 4.0767416621*l - 3.3077115913*m + 0.2309699292*s;
    *g = -1.2684380046*l + 2.6097574011*m - 0.3413193965*s;
    *blue = -0.0041960863*l - 0.7034186147*m + 1.7076147010*s;
}

static void oklch_rgb(const ReaperVisualOklch *c, double C, double *r, double *g, double *b) {
    const double rad = c->hue_degrees * 0.01745329251994329577;
    oklab_linear_rgb(c->lightness, C*cos(rad), C*sin(rad), r, g, b);
}

static int in_gamut(double r, double g, double b) {
    return isfinite(r) && isfinite(g) && isfinite(b) &&
        r >= -1e-9 && r <= 1.000000001 && g >= -1e-9 && g <= 1.000000001 &&
        b >= -1e-9 && b <= 1.000000001;
}

int reaper_visual_oklch_to_srgb(const ReaperVisualOklch *source, ReaperVisualSrgb *output) {
    double r, g, b, low, high;
    unsigned int i;
    if (source == NULL || output == NULL ||
        !in_range(source->lightness,0.0,1.0) || !in_range(source->chroma,0.0,0.4) ||
        !in_range(source->hue_degrees,0.0,360.0)) return 0;
    oklch_rgb(source, source->chroma, &r, &g, &b);
    if (!in_gamut(r,g,b)) {
        low = 0.0; high = source->chroma;
        for (i=0u;i<28u;++i) {
            const double c = (low+high)*0.5;
            double cr,cg,cb;
            oklch_rgb(source,c,&cr,&cg,&cb);
            if (in_gamut(cr,cg,cb)) { low=c; r=cr; g=cg; b=cb; } else high=c;
        }
    }
    output->red=clamp01(encode_srgb(clamp01(r)));
    output->green=clamp01(encode_srgb(clamp01(g)));
    output->blue=clamp01(encode_srgb(clamp01(b)));
    return 1;
}

static int valid_srgb(const ReaperVisualSrgb *c) {
    return c != NULL && in_range(c->red,0.0,1.0) && in_range(c->green,0.0,1.0) &&
        in_range(c->blue,0.0,1.0);
}

int reaper_visual_blend_srgb_linear(const ReaperVisualSrgb *samples, size_t sample_count,
                                    ReaperVisualSrgb *output) {
    double red = 0.0, green = 0.0, blue = 0.0;
    size_t index;
    ReaperVisualSrgb blended;

    if (samples == NULL || output == NULL || sample_count < 2u || sample_count > 64u) return 0;
    for (index = 0u; index < sample_count; ++index) {
        if (!valid_srgb(&samples[index])) return 0;
        red += decode_srgb(samples[index].red);
        green += decode_srgb(samples[index].green);
        blue += decode_srgb(samples[index].blue);
    }

    blended.red = clamp01(encode_srgb(red / (double)sample_count));
    blended.green = clamp01(encode_srgb(green / (double)sample_count));
    blended.blue = clamp01(encode_srgb(blue / (double)sample_count));
    if (!isfinite(blended.red) || !isfinite(blended.green) || !isfinite(blended.blue)) return 0;
    *output = blended;
    return 1;
}

static double apca_y(const ReaperVisualSrgb *c) {
    return 0.2126729*pow(c->red,2.4) + 0.7151522*pow(c->green,2.4) +
        0.0721750*pow(c->blue,2.4);
}

static double soft_black(double y) {
    const double threshold=0.022, exponent=1.414;
    return y >= threshold ? y : y + pow(threshold-y,exponent);
}

int reaper_visual_apca_lc_098g(const ReaperVisualSrgb *text, const ReaperVisualSrgb *bg, double *lc) {
    double yt,yb,contrast;
    if (!valid_srgb(text) || !valid_srgb(bg) || lc == NULL) return 0;
    yt=soft_black(apca_y(text)); yb=soft_black(apca_y(bg));
    if (fabs(yb-yt)<0.0005) { *lc=0.0; return 1; }
    if (yt<yb) contrast=(pow(yb,0.56)-pow(yt,0.57))*1.14;
    else contrast=(pow(yb,0.65)-pow(yt,0.62))*1.14;
    if (fabs(contrast)<0.1) contrast=0.0;
    else if (contrast>0.0) contrast-=0.027;
    else contrast+=0.027;
    *lc=contrast*100.0;
    return isfinite(*lc);
}

int reaper_visual_contrast_gate(double lc, double minimum_lc, int *passed) {
    if (passed == NULL || !in_range(lc,-120.0,120.0) || !in_range(minimum_lc,0.0,120.0)) return 0;
    *passed=fabs(lc)>=minimum_lc;
    return 1;
}

static double lab_f(double t) {
    const double e=216.0/24389.0, k=24389.0/27.0;
    return t>e ? cbrt(t) : (k*t+16.0)/116.0;
}

static void linear_rgb_lab(double r,double g,double b,double *L,double *a,double *bb) {
    const double x=lab_f((0.4124564*r+0.3575761*g+0.1804375*b)/0.95047);
    const double y=lab_f(0.2126729*r+0.7151522*g+0.0721750*b);
    const double z=lab_f((0.0193339*r+0.1191920*g+0.9503041*b)/1.08883);
    *L=116.0*y-16.0; *a=500.0*(x-y); *bb=200.0*(y-z);
}

static void simulate_cvd(const ReaperVisualSrgb *c, ReaperVisualCvdType kind,
                         double *r,double *g,double *b) {
    static const double M[3][3][3]={
        {{0.152286,1.052583,-0.204868},{0.114503,0.786281,0.099216},{-0.003882,-0.048116,1.051998}},
        {{0.367322,0.860646,-0.227968},{0.280085,0.672501,0.047413},{-0.011820,0.042940,0.968881}},
        {{1.255528,-0.076749,-0.178779},{-0.078411,0.930809,0.147602},{0.004733,0.691367,0.303900}}
    };
    const double R=decode_srgb(c->red), G=decode_srgb(c->green), B=decode_srgb(c->blue);
    const double (*m)[3]=M[(unsigned int)kind];
    *r=clamp01(m[0][0]*R+m[0][1]*G+m[0][2]*B);
    *g=clamp01(m[1][0]*R+m[1][1]*G+m[1][2]*B);
    *b=clamp01(m[2][0]*R+m[2][1]*G+m[2][2]*B);
}

int reaper_visual_cvd_delta_e76(const ReaperVisualSrgb *first,const ReaperVisualSrgb *second,
                                ReaperVisualCvdType deficiency,double *delta_e) {
    double r1,g1,b1,r2,g2,b2,L1,a1,bv1,L2,a2,bv2;
    if (!valid_srgb(first) || !valid_srgb(second) || delta_e == NULL ||
        deficiency<REAPER_VISUAL_CVD_PROTANOPIA || deficiency>REAPER_VISUAL_CVD_TRITANOPIA) return 0;
    simulate_cvd(first,deficiency,&r1,&g1,&b1);
    simulate_cvd(second,deficiency,&r2,&g2,&b2);
    linear_rgb_lab(r1,g1,b1,&L1,&a1,&bv1);
    linear_rgb_lab(r2,g2,b2,&L2,&a2,&bv2);
    *delta_e=sqrt((L1-L2)*(L1-L2)+(a1-a2)*(a1-a2)+(bv1-bv2)*(bv1-bv2));
    return isfinite(*delta_e);
}

int reaper_visual_glass_profile(double density,double luminance,double speed,int focused,
                                ReaperVisualGlassProfile *profile) {
    ReaperVisualGlassProfile p;
    if (profile==NULL || !in_range(density,0.0,1.0) || !in_range(luminance,0.0,1.0) ||
        !in_range(speed,0.0,1.0) || (focused!=0 && focused!=1)) return 0;
    p.index_of_refraction=1.0+0.45*density;
    p.blur_radius_px=REAPER_VISUAL_GLASS_MAX_BLUR_PX*(0.6*luminance+0.4*speed);
    p.edge_highlight=focused ? 0.72 : 0.24;
    p.volumetric_emission=0.12+0.28*density;
    *profile=p;
    return 1;
}

int reaper_visual_button_profile(ReaperVisualButtonState state,int focused,int reduce_motion,
                                 ReaperVisualButtonProfile *profile) {
    ReaperVisualButtonProfile p={1.0,0.20,0.0,1.0,0,focused};
    if (profile==NULL || state<REAPER_VISUAL_BUTTON_IDLE || state>REAPER_VISUAL_BUTTON_DISABLED ||
        (focused!=0 && focused!=1) || (reduce_motion!=0 && reduce_motion!=1)) return 0;
    if (state==REAPER_VISUAL_BUTTON_HOVER) {
        p.emission=0.40; p.z_offset=reduce_motion ? 0.0 : 2.0; p.shadow_strength=1.10;
    } else if (state==REAPER_VISUAL_BUTTON_PRESSED) {
        p.scale=reduce_motion ? 1.0 : 0.96; p.emission=0.80; p.shadow_strength=0.80; p.haptic_pulse=1;
    } else if (state==REAPER_VISUAL_BUTTON_DISABLED) {
        p.emission=0.03; p.shadow_strength=0.0; p.focus_ring_visible=0;
    }
    *profile=p;
    return 1;
}

int reaper_visual_spring_step(const ReaperVisualSpringState *current,double target,double mass,
                              double stiffness,double damping,double dt,ReaperVisualSpringState *next) {
    ReaperVisualSpringState p;
    double acceleration;
    if (current==NULL || next==NULL || !in_range(current->position,-100000.0,100000.0) ||
        !in_range(current->velocity,-100000.0,100000.0) || !in_range(target,-100000.0,100000.0) ||
        !in_range(mass,0.05,100.0) || !in_range(stiffness,0.0,10000.0) ||
        !in_range(damping,0.0,500.0) || !in_range(dt,0.0,1.0/60.0)) return 0;
    p=*current;
    acceleration=(-stiffness*(current->position-target)-damping*current->velocity)/mass;
    p.velocity+=acceleration*dt;
    p.position+=p.velocity*dt;
    if (!isfinite(p.position) || !isfinite(p.velocity) ||
        fabs(p.position)>100000.0 || fabs(p.velocity)>100000.0) return 0;
    *next=p;
    return 1;
}

int reaper_visual_frame_budget(unsigned int frame_time_us,unsigned int target_fps,int *full_fidelity) {
    unsigned int limit;
    if (full_fidelity==NULL) return 0;
    if (target_fps==60u) limit=REAPER_VISUAL_FRAME_BUDGET_60_US;
    else if (target_fps==120u) limit=REAPER_VISUAL_FRAME_BUDGET_120_US;
    else return 0;
    *full_fidelity=frame_time_us<=limit;
    return 1;
}
