#include "hyr/hyr.h"
#include <assert.h>
#include <stdio.h>
#include <limits.h>
int main(void) {
    HyrWorld w; HyrHandle a={0},b={0}; HyrReport report; HyrPair pairs[4]; size_t count=0;
    assert(hyr_world_init(&w,UINT64_C(42),60)==HYR_OK);
    uint64_t initial_hash=0u, copied_hash=0u, advanced_hash=0u;
    assert(hyr_world_state_hash(&w,&initial_hash)==HYR_OK);
    HyrWorld identical=w;
    assert(hyr_world_state_hash(&identical,&copied_hash)==HYR_OK);
    assert(initial_hash==copied_hash);
    assert(hyr_entity_create(&w,&a)==HYR_OK && hyr_entity_create(&w,&b)==HYR_OK);
    assert(hyr_transform_set(&w,a,(HyrTransform){4*HYR_Q16_ONE,4*HYR_Q16_ONE,HYR_Q16_ONE,HYR_Q16_ONE})==HYR_OK);
    assert(hyr_transform_set(&w,b,(HyrTransform){5*HYR_Q16_ONE,4*HYR_Q16_ONE,HYR_Q16_ONE,HYR_Q16_ONE})==HYR_OK);
    assert(hyr_velocity_set(&w,a,60*HYR_Q16_ONE,0)==HYR_OK);
    HyrBody body={HYR_Q16_ONE,HYR_Q16_ONE,1u,1u};
    assert(hyr_body_set(&w,a,body)==HYR_OK && hyr_body_set(&w,b,body)==HYR_OK);
    assert(hyr_sprite_set(&w,a,(HyrSprite){0xffff0000u,4,4,1,0u,0u,0u,0u,0u,0u})==HYR_OK);
    assert(hyr_advance(&w,16666667u,4u,&report)==HYR_OK && report.steps==1u && report.tick==1u);
    assert(w.entities[a.index].transform.x==5*HYR_Q16_ONE);
    assert(hyr_world_state_hash(&w,&advanced_hash)==HYR_OK);
    assert(advanced_hash!=initial_hash);
    HyrWorld replay=w;
    HyrReport replay_report;
    assert(hyr_advance(&w,16666667u,4u,&report)==HYR_OK);
    assert(hyr_advance(&replay,16666667u,4u,&replay_report)==HYR_OK);
    assert(report.tick==replay_report.tick);
    assert(hyr_world_state_hash(&w,&advanced_hash)==HYR_OK);
    assert(hyr_world_state_hash(&replay,&copied_hash)==HYR_OK);
    assert(advanced_hash==copied_hash);
    assert(hyr_collide_aabb(&w,pairs,4,&count)==HYR_OK && count==1u);
    assert(hyr_collide_aabb(&w,NULL,0,&count)==HYR_BUFFER_SMALL && count==1u);
    uint32_t pixels[16*16];
    HyrSurface dst={pixels,sizeof(pixels),16,16,16}; HyrCamera cam={0,0,HYR_Q16_ONE};
    assert(hyr_render(&w,dst,cam,0xff000000u)==HYR_OK);
    assert(pixels[4*16+4]==0xffff0000u);
    assert(hyr_sprite_set(&w,a,(HyrSprite){0x80ff0000u,4,4,1,0u,0u,0u,0u,0u,0u})==HYR_OK);
    assert(hyr_render(&w,dst,cam,0u)==HYR_OK);
    assert(pixels[4*16+4]==0x80ff0000u);
    HyrSurface short_dst={pixels,sizeof(uint32_t),16,16,16};
    assert(hyr_render(&w,short_dst,cam,0u)==HYR_INVALID);
    assert(hyr_entity_destroy(&w,a)==HYR_OK);
    assert(hyr_velocity_set(&w,a,0,0)==HYR_STALE);
    HyrWorld other; HyrHandle foreign;
    assert(hyr_world_init(&other,UINT64_C(43),60)==HYR_OK);
    assert(hyr_entity_create(&other,&foreign)==HYR_OK);
    assert(hyr_velocity_set(&w,foreign,0,0)==HYR_STALE);
    HyrWorld edge; HyrHandle edge_entity; HyrReport edge_report;
    assert(hyr_world_init(&edge,UINT64_C(44),60)==HYR_OK);
    assert(hyr_entity_create(&edge,&edge_entity)==HYR_OK);
    assert(hyr_transform_set(&edge,edge_entity,(HyrTransform){INT32_MAX-10,0,HYR_Q16_ONE,HYR_Q16_ONE})==HYR_OK);
    assert(hyr_velocity_set(&edge,edge_entity,60*HYR_Q16_ONE,0)==HYR_OK);
    assert(hyr_advance(&edge,16666667u,4u,&edge_report)==HYR_OVERFLOW);
    assert(edge.entities[edge_entity.index].transform.x==INT32_MAX-10);
    puts("HYR standalone tests: PASS"); return 0;
}
