#include "hyr/hyr.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    HyrWorld w; HyrHandle a,b; HyrReport report; HyrPair pairs[4]; size_t count=0;
    assert(hyr_world_init(&w,UINT64_C(42),60)==HYR_OK);
    assert(hyr_entity_create(&w,&a)==HYR_OK && hyr_entity_create(&w,&b)==HYR_OK);
    assert(hyr_transform_set(&w,a,(HyrTransform){4*HYR_Q16_ONE,4*HYR_Q16_ONE,HYR_Q16_ONE,HYR_Q16_ONE})==HYR_OK);
    assert(hyr_transform_set(&w,b,(HyrTransform){5*HYR_Q16_ONE,4*HYR_Q16_ONE,HYR_Q16_ONE,HYR_Q16_ONE})==HYR_OK);
    assert(hyr_velocity_set(&w,a,60*HYR_Q16_ONE,0)==HYR_OK);
    HyrBody body={HYR_Q16_ONE,HYR_Q16_ONE,1u,1u};
    assert(hyr_body_set(&w,a,body)==HYR_OK && hyr_body_set(&w,b,body)==HYR_OK);
    assert(hyr_sprite_set(&w,a,(HyrSprite){0xffff0000u,4,4,1})==HYR_OK);
    assert(hyr_advance(&w,16666667u,4u,&report)==HYR_OK && report.steps==1u && report.tick==1u);
    assert(w.entities[a.index].transform.x==5*HYR_Q16_ONE);
    assert(hyr_collide_aabb(&w,pairs,4,&count)==HYR_OK && count==1u);
    uint32_t pixels[16*16];
    HyrSurface dst={pixels,16,16,16}; HyrCamera cam={0,0,HYR_Q16_ONE};
    assert(hyr_render(&w,dst,cam,0xff000000u)==HYR_OK);
    assert(pixels[4*16+4]==0xffff0000u);
    assert(hyr_entity_destroy(&w,a)==HYR_OK);
    assert(hyr_velocity_set(&w,a,0,0)==HYR_STALE);
    HyrWorld other; HyrHandle foreign;
    assert(hyr_world_init(&other,UINT64_C(43),60)==HYR_OK);
    assert(hyr_entity_create(&other,&foreign)==HYR_OK);
    assert(hyr_velocity_set(&w,foreign,0,0)==HYR_STALE);
    puts("HYR standalone tests: PASS"); return 0;
}
