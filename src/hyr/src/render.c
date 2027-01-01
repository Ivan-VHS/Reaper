#include "hyr/hyr.h"
static uint32_t blend(uint32_t d, uint32_t s) {
    uint32_t sa=s>>24, da=d>>24, inv=255u-sa;
    uint32_t oa=sa+(da*inv+127u)/255u;
    if (!oa) return 0u;
    uint32_t rp=((s>>16)&255u)*sa+(((d>>16)&255u)*da*inv+127u)/255u;
    uint32_t gp=((s>>8)&255u)*sa+(((d>>8)&255u)*da*inv+127u)/255u;
    uint32_t bp=(s&255u)*sa+((d&255u)*da*inv+127u)/255u;
    uint32_t r=(rp+oa/2u)/oa, g=(gp+oa/2u)/oa, b=(bp+oa/2u)/oa;
    return (oa<<24)|(r<<16)|(g<<8)|b;
}
HyrStatus hyr_render(const HyrWorld *w, HyrSurface d, HyrCamera c, uint32_t clear) {
    uint32_t order[HYR_MAX_ENTITIES],n=0;
    if(!w || !w->tick_hz || !d.pixels || !d.width || !d.height || d.width>16384u ||
       d.height>16384u || d.pitch_pixels<d.width || c.zoom<=0 || c.zoom>16*HYR_Q16_ONE) return HYR_INVALID;
    if((size_t)d.pitch_pixels>SIZE_MAX/(size_t)d.height ||
       (size_t)d.pitch_pixels*(size_t)d.height>d.buffer_bytes/sizeof(uint32_t)) return HYR_INVALID;
    for(uint32_t i=0;i<d.height;++i) for(uint32_t j=0;j<d.width;++j) d.pixels[(size_t)i*d.pitch_pixels+j]=clear;
    for(uint32_t i=0;i<HYR_MAX_ENTITIES;++i) {
        const HyrEntity *e=&w->entities[i];
        if(e->active==1u && (e->flags&9u)==9u) {
            uint32_t at=n;
            while(at>0u && w->entities[order[at-1u]].sprite.layer>e->sprite.layer) {order[at]=order[at-1u];--at;}
            order[at]=i; ++n;
        }
    }
    for(uint32_t k=0;k<n;++k) {
        const HyrEntity *e=&w->entities[order[k]]; int64_t zoom=c.zoom;
        int64_t sw=(int64_t)e->sprite.width*zoom/HYR_Q16_ONE, sh=(int64_t)e->sprite.height*zoom/HYR_Q16_ONE;
        int64_t x=((int64_t)e->transform.x-c.x)*zoom/((int64_t)HYR_Q16_ONE*HYR_Q16_ONE)-sw/2;
        int64_t y=((int64_t)e->transform.y-c.y)*zoom/((int64_t)HYR_Q16_ONE*HYR_Q16_ONE)-sh/2;
        if(e->transform.sx>0) sw=sw*e->transform.sx/HYR_Q16_ONE;
        if(e->transform.sy>0) sh=sh*e->transform.sy/HYR_Q16_ONE;
        if(sw<1 || sh<1 || sw>32768 || sh>32768) continue;
        int64_t x1=x+sw,y1=y+sh;
        int64_t l=x<0?0:x,t=y<0?0:y,r=x1>(int64_t)d.width?d.width:x1,b=y1>(int64_t)d.height?d.height:y1;
        if(l>=r || t>=b) continue;
        for(int64_t py=t;py<b;++py) for(int64_t px=l;px<r;++px) {
            size_t pos=(size_t)py*d.pitch_pixels+(size_t)px;
            d.pixels[pos]=blend(d.pixels[pos],e->sprite.color);
        }
    }
    return HYR_OK;
}
