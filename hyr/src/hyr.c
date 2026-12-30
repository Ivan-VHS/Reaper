#include "hyr/hyr.h"
#include <limits.h>
#include <string.h>
#define F_TRANSFORM 1u
#define F_VELOCITY 2u
#define F_BODY 4u
#define F_SPRITE 8u
#define TICK_UNITS UINT64_C(1000000000)
static HyrEntity *resolve(HyrWorld *w, HyrHandle h) {
    if (!w || h.world_id != w->world_id || h.index >= HYR_MAX_ENTITIES || !h.generation) return NULL;
    HyrEntity *e = &w->entities[h.index];
    return e->active == 1u && e->generation == h.generation ? e : NULL;
}
HyrStatus hyr_world_init(HyrWorld *w, uint64_t world_id, uint32_t hz) {
    if (!w || !world_id || !hz || hz > 1000u) return HYR_INVALID;
    memset(w, 0, sizeof(*w));
    w->world_id = world_id; w->tick_hz = hz;
    for (size_t i=0; i<HYR_MAX_ENTITIES; ++i) w->entities[i].generation=1u;
    for (size_t i=0; i<HYR_MAX_TEXTURES; ++i) w->textures[i].generation=1u;
    return HYR_OK;
}
HyrStatus hyr_entity_create(HyrWorld *w, HyrHandle *out) {
    if (!w || !w->tick_hz || !out) return HYR_INVALID;
    for (uint32_t i=0; i<HYR_MAX_ENTITIES; ++i) {
        HyrEntity *e=&w->entities[i];
        if (!e->active && e->generation != UINT32_MAX) {
            e->active=1u; e->flags=0u;
            memset(&e->transform,0,sizeof(e->transform));
            memset(&e->velocity,0,sizeof(e->velocity));
            memset(&w->rigid_bodies[i],0,sizeof(w->rigid_bodies[i]));
            *out=(HyrHandle){w->world_id,i,e->generation};
            return HYR_OK;
        }
    }
    return HYR_CAPACITY;
}
HyrStatus hyr_entity_destroy(HyrWorld *w, HyrHandle h) {
    HyrEntity *e=resolve(w,h); if (!e) return HYR_STALE;
    uint32_t next=e->generation+1u;
    memset(e,0,sizeof(*e));
    memset(&w->rigid_bodies[h.index],0,sizeof(w->rigid_bodies[h.index]));
    if (!next) { e->generation=UINT32_MAX; e->active=2u; }
    else e->generation=next;
    return HYR_OK;
}
HyrStatus hyr_transform_set(HyrWorld *w,HyrHandle h,HyrTransform t) {
    HyrEntity *e=resolve(w,h); if (!e) return HYR_STALE;
    /* Zero means the legacy identity scale; cap positive scales to keep
       renderer products bounded even for hostile scene descriptors. */
    if (t.sx<0 || t.sy<0 ||
        t.sx > INT32_C(64) * HYR_Q16_ONE ||
        t.sy > INT32_C(64) * HYR_Q16_ONE) return HYR_INVALID;
    e->transform=t; e->flags|=F_TRANSFORM; return HYR_OK;
}
HyrStatus hyr_velocity_set(HyrWorld *w,HyrHandle h,int32_t vx,int32_t vy) {
    HyrEntity *e=resolve(w,h); if (!e) return HYR_STALE;
    e->velocity=(HyrVelocity){vx,vy,0,0}; e->flags|=F_VELOCITY; return HYR_OK;
}
HyrStatus hyr_body_set(HyrWorld *w,HyrHandle h,HyrBody b) {
    HyrEntity *e=resolve(w,h); if (!e) return HYR_STALE;
    if (b.half_w<0 || b.half_h<0 || !b.layer_mask) return HYR_INVALID;
    e->body=b; e->flags|=F_BODY; return HYR_OK;
}
HyrStatus hyr_sprite_set(HyrWorld *w,HyrHandle h,HyrSprite s) {
    HyrEntity *e=resolve(w,h); if (!e) return HYR_STALE;
    if (s.width<=0 || s.height<=0 || s.width>16384 || s.height>16384) return HYR_INVALID;
    s.texture_index=0u; s.texture_generation=0u;
    s.source_x=0u; s.source_y=0u; s.source_width=0u; s.source_height=0u;
    e->sprite=s; e->flags|=F_SPRITE; return HYR_OK;
}

/*
 * Hash the logical state field-by-field. Never hash raw structs: padding bytes,
 * host endianness and uninitialized storage must not affect replay evidence.
 */
static void hash_byte(uint64_t *hash, uint8_t value) {
    *hash ^= (uint64_t)value;
    *hash *= UINT64_C(1099511628211);
}

static void hash_u32(uint64_t *hash, uint32_t value) {
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u) {
        hash_byte(hash, (uint8_t)(value >> shift));
    }
}

static void hash_u64(uint64_t *hash, uint64_t value) {
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        hash_byte(hash, (uint8_t)(value >> shift));
    }
}

HyrStatus hyr_world_state_hash(const HyrWorld *w, uint64_t *out_hash) {
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;

    if (w == NULL || out_hash == NULL || w->world_id == 0u ||
        w->tick_hz == 0u || w->tick_hz > 1000u ||
        w->accumulator > UINT64_C(64000000000)) {
        return HYR_INVALID;
    }

    hash_u32(&hash, UINT32_C(3)); /* Hash schema version. */
    hash_u64(&hash, w->world_id);
    hash_u32(&hash, w->tick_hz);
    hash_u64(&hash, w->tick);
    hash_u64(&hash, w->accumulator);

    for (i = 0u; i < HYR_MAX_TEXTURES; ++i) {
        const HyrTextureSlot *slot = &w->textures[i];
        if (slot->active > 2u || (slot->active == 1u &&
            (slot->pixels == NULL || slot->generation == 0u ||
             slot->width == 0u || slot->height == 0u ||
             slot->width > HYR_MAX_TEXTURE_DIMENSION ||
             slot->height > HYR_MAX_TEXTURE_DIMENSION ||
             slot->pitch_pixels < slot->width ||
             slot->pitch_pixels > HYR_MAX_TEXTURE_DIMENSION ||
             (uint64_t)slot->width * slot->height > HYR_MAX_TEXTURE_PIXELS ||
             (size_t)slot->pitch_pixels > SIZE_MAX / (size_t)slot->height ||
             (size_t)slot->pitch_pixels * slot->height > SIZE_MAX / sizeof(uint32_t) ||
             (size_t)slot->pitch_pixels * slot->height * sizeof(uint32_t) >
                slot->buffer_bytes))) {
            return HYR_INVALID;
        }
        hash_u32(&hash, (uint32_t)i);
        hash_u32(&hash, slot->generation);
        hash_u32(&hash, slot->active);
        hash_u32(&hash, slot->width);
        hash_u32(&hash, slot->height);
        hash_u32(&hash, slot->pitch_pixels);
        hash_u64(&hash, slot->content_hash);
    }

    for (i = 0u; i < HYR_MAX_ENTITIES; ++i) {
        const HyrEntity *e = &w->entities[i];

        if (e->active > 2u || (e->flags & ~UINT32_C(15)) != 0u ||
            (e->active == 1u && e->generation == 0u)) {
            return HYR_INVALID;
        }

        hash_u32(&hash, (uint32_t)i);
        hash_u32(&hash, e->generation);
        hash_u32(&hash, e->active);
        hash_u32(&hash, e->flags);

        hash_u32(&hash, (uint32_t)e->transform.x);
        hash_u32(&hash, (uint32_t)e->transform.y);
        hash_u32(&hash, (uint32_t)e->transform.sx);
        hash_u32(&hash, (uint32_t)e->transform.sy);

        hash_u32(&hash, (uint32_t)e->velocity.x_per_sec);
        hash_u32(&hash, (uint32_t)e->velocity.y_per_sec);
        hash_u64(&hash, (uint64_t)e->velocity.rx);
        hash_u64(&hash, (uint64_t)e->velocity.ry);

        hash_u32(&hash, (uint32_t)e->body.half_w);
        hash_u32(&hash, (uint32_t)e->body.half_h);
        hash_u32(&hash, e->body.layer_mask);
        hash_u32(&hash, e->body.collide_mask);

        hash_u32(&hash, e->sprite.color);
        hash_u32(&hash, (uint32_t)e->sprite.width);
        hash_u32(&hash, (uint32_t)e->sprite.height);
        hash_u32(&hash, (uint32_t)e->sprite.layer);
        hash_u32(&hash, e->sprite.texture_index);
        hash_u32(&hash, e->sprite.texture_generation);
        hash_u32(&hash, e->sprite.source_x);
        hash_u32(&hash, e->sprite.source_y);
        hash_u32(&hash, e->sprite.source_width);
        hash_u32(&hash, e->sprite.source_height);
        if (e->active == 1u &&
            (((e->flags & F_TRANSFORM) != 0u &&
              (e->transform.sx < 0 || e->transform.sy < 0 ||
               e->transform.sx > INT32_C(64) * HYR_Q16_ONE ||
               e->transform.sy > INT32_C(64) * HYR_Q16_ONE)) ||
             ((e->flags & F_VELOCITY) != 0u &&
              (e->velocity.rx <= -(int64_t)w->tick_hz ||
               e->velocity.rx >= (int64_t)w->tick_hz ||
               e->velocity.ry <= -(int64_t)w->tick_hz ||
               e->velocity.ry >= (int64_t)w->tick_hz)) ||
             ((e->flags & F_BODY) != 0u &&
              (e->body.half_w < 0 || e->body.half_h < 0 ||
               e->body.layer_mask == 0u)) ||
             ((e->flags & F_SPRITE) != 0u &&
              (e->sprite.width <= 0 || e->sprite.height <= 0 ||
               e->sprite.width > (int32_t)HYR_MAX_TEXTURE_DIMENSION ||
               e->sprite.height > (int32_t)HYR_MAX_TEXTURE_DIMENSION)))) {
            return HYR_INVALID;
        }
        hash_u32(&hash, w->rigid_bodies[i].type);
        hash_u32(&hash, (uint32_t)w->rigid_bodies[i].inverse_mass);
        hash_u32(&hash, (uint32_t)w->rigid_bodies[i].restitution);
        hash_u32(&hash, (uint32_t)w->rigid_bodies[i].friction);
        if ((w->rigid_bodies[i].type == HYR_RIGID_BODY_NONE &&
             (w->rigid_bodies[i].inverse_mass != 0 ||
              w->rigid_bodies[i].restitution != 0 ||
              w->rigid_bodies[i].friction != 0)) ||
            (w->rigid_bodies[i].type != HYR_RIGID_BODY_NONE &&
             (e->active != 1u || (e->flags & F_BODY) == 0u)) ||
            w->rigid_bodies[i].type > HYR_RIGID_BODY_KINEMATIC ||
            (w->rigid_bodies[i].type == HYR_RIGID_BODY_STATIC &&
             (w->rigid_bodies[i].inverse_mass != 0 ||
              w->rigid_bodies[i].restitution < 0 ||
              w->rigid_bodies[i].restitution > HYR_Q16_ONE ||
              w->rigid_bodies[i].friction < 0 ||
              w->rigid_bodies[i].friction > HYR_Q16_ONE)) ||
            (w->rigid_bodies[i].type == HYR_RIGID_BODY_DYNAMIC &&
             (w->rigid_bodies[i].inverse_mass <= 0 ||
              w->rigid_bodies[i].inverse_mass > INT32_C(64) * HYR_Q16_ONE ||
              w->rigid_bodies[i].restitution < 0 ||
              w->rigid_bodies[i].restitution > HYR_Q16_ONE ||
              w->rigid_bodies[i].friction < 0 ||
              w->rigid_bodies[i].friction > HYR_Q16_ONE)) ||
            (w->rigid_bodies[i].type == HYR_RIGID_BODY_KINEMATIC &&
             (w->rigid_bodies[i].inverse_mass != 0 ||
              w->rigid_bodies[i].restitution < 0 ||
              w->rigid_bodies[i].restitution > HYR_Q16_ONE ||
              w->rigid_bodies[i].friction < 0 ||
              w->rigid_bodies[i].friction > HYR_Q16_ONE))) {
            return HYR_INVALID;
        }
        if (e->active == 1u && (e->flags & UINT32_C(8)) != 0u &&
            e->sprite.texture_generation != 0u) {
            const HyrSprite *sprite = &e->sprite;
            const HyrTextureSlot *texture;
            if (sprite->texture_index >= HYR_MAX_TEXTURES) return HYR_INVALID;
            texture = &w->textures[sprite->texture_index];
            if (texture->active != 1u || texture->generation != sprite->texture_generation ||
                sprite->source_width == 0u || sprite->source_height == 0u ||
                sprite->source_x > texture->width || sprite->source_y > texture->height ||
                sprite->source_width > texture->width - sprite->source_x ||
                sprite->source_height > texture->height - sprite->source_y) {
                return HYR_INVALID;
            }
        }
    }

    *out_hash = hash;
    return HYR_OK;
}

static HyrStatus tick(HyrWorld *w) {
    if (w->tick == UINT64_MAX) return HYR_OVERFLOW;
    int64_t nx[HYR_MAX_ENTITIES], ny[HYR_MAX_ENTITIES];
    for (size_t i=0;i<HYR_MAX_ENTITIES;++i) {
        HyrEntity *e=&w->entities[i]; nx[i]=e->transform.x; ny[i]=e->transform.y;
        if (e->active != 1u || (e->flags&(F_TRANSFORM|F_VELOCITY))!=(F_TRANSFORM|F_VELOCITY) ||
            w->rigid_bodies[i].type == HYR_RIGID_BODY_STATIC) continue;
        int64_t dx=(int64_t)e->velocity.x_per_sec+e->velocity.rx;
        int64_t dy=(int64_t)e->velocity.y_per_sec+e->velocity.ry;
        nx[i] += dx/(int64_t)w->tick_hz; ny[i] += dy/(int64_t)w->tick_hz;
        if (nx[i]<INT32_MIN || nx[i]>INT32_MAX || ny[i]<INT32_MIN || ny[i]>INT32_MAX) return HYR_OVERFLOW;
    }
    for(size_t i=0;i<HYR_MAX_ENTITIES;++i) {
        HyrEntity *e=&w->entities[i];
        if(e->active != 1u || (e->flags&(F_TRANSFORM|F_VELOCITY))!=(F_TRANSFORM|F_VELOCITY) ||
           w->rigid_bodies[i].type == HYR_RIGID_BODY_STATIC) continue;
        int64_t dx=(int64_t)e->velocity.x_per_sec+e->velocity.rx;
        int64_t dy=(int64_t)e->velocity.y_per_sec+e->velocity.ry;
        e->transform.x=(int32_t)nx[i]; e->transform.y=(int32_t)ny[i];
        e->velocity.rx=dx%(int64_t)w->tick_hz; e->velocity.ry=dy%(int64_t)w->tick_hz;
    }
    ++w->tick; return HYR_OK;
}
HyrStatus hyr_advance(HyrWorld *w,uint64_t ns,uint32_t max_steps,HyrReport *out) {
    HyrWorld staged;
    if(!w || !w->world_id || !w->tick_hz || w->tick_hz>1000u || !out ||
       !max_steps || max_steps>64u || ns>UINT64_C(250000000)) return HYR_INVALID;
    if(w->accumulator>UINT64_C(64000000000)) return HYR_INVALID;
    if(ns>UINT64_MAX/w->tick_hz) return HYR_OVERFLOW;
    uint64_t add=ns*w->tick_hz, max=(uint64_t)64u*TICK_UNITS;
    if(add>max-w->accumulator) return HYR_CAPACITY;

    /* Commit the frame only after every fixed tick in this call succeeds. */
    staged=*w;
    staged.accumulator+=add;
    uint32_t steps=0u;
    while(staged.accumulator>=TICK_UNITS && steps<max_steps) {
        HyrStatus status=tick(&staged);
        if(status!=HYR_OK) return status;
        staged.accumulator-=TICK_UNITS;
        ++steps;
    }
    *w=staged;
    *out=(HyrReport){steps,w->tick,w->accumulator/TICK_UNITS};
    return HYR_OK;
}
HyrStatus hyr_collide_aabb(const HyrWorld *w,HyrPair *pairs,size_t cap,size_t *required) {
    if(!w || !required || (!pairs && cap)) return HYR_INVALID;
    size_t n=0;
    for(uint32_t a=0;a<HYR_MAX_ENTITIES;++a) {
        const HyrEntity *x=&w->entities[a];
        if(x->active!=1u || (x->flags&(F_TRANSFORM|F_BODY))!=(F_TRANSFORM|F_BODY)) continue;
        int64_t ax=x->transform.x, ay=x->transform.y, aw=x->body.half_w, ah=x->body.half_h;
        for(uint32_t b=a+1;b<HYR_MAX_ENTITIES;++b) {
            const HyrEntity *y=&w->entities[b];
            if(y->active!=1u || (y->flags&(F_TRANSFORM|F_BODY))!=(F_TRANSFORM|F_BODY)) continue;
            if(!(x->body.collide_mask&y->body.layer_mask) || !(y->body.collide_mask&x->body.layer_mask)) continue;
            if(ax-aw < (int64_t)y->transform.x+y->body.half_w && ax+aw > (int64_t)y->transform.x-y->body.half_w &&
               ay-ah < (int64_t)y->transform.y+y->body.half_h && ay+ah > (int64_t)y->transform.y-y->body.half_h) {
                if(n<cap && pairs) pairs[n]=(HyrPair){a,b};
                ++n;
            }
        }
    }
    *required=n; return n>cap?HYR_BUFFER_SMALL:HYR_OK;
}
