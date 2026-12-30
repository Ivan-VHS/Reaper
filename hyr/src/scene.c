#include "hyr/hyr_scene.h"

#include <string.h>

#define SCENE_HEADER_BYTES 32u
#define SCENE_RECORD_BYTES 124u
#define SCENE_CRC_BYTES 4u

static void put_u32(uint8_t **cursor, uint32_t value) {
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u) {
        *(*cursor)++ = (uint8_t)(value >> shift);
    }
}

static void put_u64(uint8_t **cursor, uint64_t value) {
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        *(*cursor)++ = (uint8_t)(value >> shift);
    }
}

static uint32_t get_u32(const uint8_t **cursor) {
    uint32_t value = (uint32_t)(*cursor)[0] |
        ((uint32_t)(*cursor)[1] << 8) |
        ((uint32_t)(*cursor)[2] << 16) |
        ((uint32_t)(*cursor)[3] << 24);
    *cursor += 4;
    return value;
}

static uint64_t get_u64(const uint8_t **cursor) {
    uint64_t value = 0u;
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        value |= (uint64_t)(*cursor)[0] << shift;
        ++(*cursor);
    }
    return value;
}

static uint32_t crc32_bytes(const uint8_t *bytes, size_t length) {
    uint32_t crc = UINT32_C(0xffffffff);
    size_t index;
    for (index = 0u; index < length; ++index) {
        uint32_t bit;
        crc ^= bytes[index];
        for (bit = 0u; bit < 8u; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (UINT32_C(0xedb88320) & mask);
        }
    }
    return ~crc;
}

static int scene_ranges_overlap(
    const void *left,
    size_t left_size,
    const void *right,
    size_t right_size) {
    uintptr_t left_begin = (uintptr_t)left;
    uintptr_t right_begin = (uintptr_t)right;
    if (left_size > UINTPTR_MAX - left_begin ||
        right_size > UINTPTR_MAX - right_begin) return 1;
    return left_begin < right_begin + right_size &&
        right_begin < left_begin + left_size;
}

static uint64_t texture_hash_for_sprite(const HyrWorld *world, const HyrSprite *sprite) {
    const HyrTextureSlot *slot;
    if (sprite->texture_generation == 0u) return 0u;
    if (sprite->texture_index >= HYR_MAX_TEXTURES) return UINT64_MAX;
    slot = &world->textures[sprite->texture_index];
    if (slot->active != 1u || slot->generation != sprite->texture_generation) return UINT64_MAX;
    return slot->content_hash;
}

HyrStatus hyr_scene_save(
    const HyrWorld *world,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes) {
    uint8_t *cursor;
    size_t required = SCENE_HEADER_BYTES + HYR_MAX_ENTITIES * SCENE_RECORD_BYTES + SCENE_CRC_BYTES;
    uint64_t hash;
    uint32_t index;
    if (world == NULL || required_bytes == NULL || world->world_id == 0u ||
        world->tick_hz == 0u || world->tick_hz > 1000u) return HYR_INVALID;
    if (scene_ranges_overlap(world, sizeof(*world), required_bytes,
                             sizeof(*required_bytes))) return HYR_INVALID;
    if (output != NULL && output_capacity >= required &&
        (scene_ranges_overlap(world, sizeof(*world), output, required) ||
         scene_ranges_overlap(output, required, required_bytes,
                              sizeof(*required_bytes)))) {
        return HYR_INVALID;
    }
    if (hyr_world_state_hash(world, &hash) != HYR_OK) return HYR_INVALID;
    (void)hash;
    *required_bytes = required;
    if (output == NULL || output_capacity < required) return HYR_BUFFER_SMALL;

    cursor = output;
    memcpy(cursor, "HYRSCN1\0", 8u);
    cursor += 8;
    put_u32(&cursor, HYR_SCENE_SAVE_VERSION);
    put_u32(&cursor, world->tick_hz);
    put_u64(&cursor, world->tick);
    put_u64(&cursor, world->accumulator);

    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        const HyrEntity *entity = &world->entities[index];
        const HyrRigidBody *rigid = &world->rigid_bodies[index];
        uint64_t texture_hash = texture_hash_for_sprite(world, &entity->sprite);
        if (texture_hash == UINT64_MAX) return HYR_INVALID;

        put_u32(&cursor, entity->generation);
        put_u32(&cursor, entity->active);
        put_u32(&cursor, entity->flags);
        put_u32(&cursor, (uint32_t)entity->transform.x);
        put_u32(&cursor, (uint32_t)entity->transform.y);
        put_u32(&cursor, (uint32_t)entity->transform.sx);
        put_u32(&cursor, (uint32_t)entity->transform.sy);
        put_u32(&cursor, (uint32_t)entity->velocity.x_per_sec);
        put_u32(&cursor, (uint32_t)entity->velocity.y_per_sec);
        put_u64(&cursor, (uint64_t)entity->velocity.rx);
        put_u64(&cursor, (uint64_t)entity->velocity.ry);
        put_u32(&cursor, (uint32_t)entity->body.half_w);
        put_u32(&cursor, (uint32_t)entity->body.half_h);
        put_u32(&cursor, entity->body.layer_mask);
        put_u32(&cursor, entity->body.collide_mask);
        put_u32(&cursor, entity->sprite.color);
        put_u32(&cursor, (uint32_t)entity->sprite.width);
        put_u32(&cursor, (uint32_t)entity->sprite.height);
        put_u32(&cursor, (uint32_t)entity->sprite.layer);
        put_u32(&cursor, entity->sprite.source_x);
        put_u32(&cursor, entity->sprite.source_y);
        put_u32(&cursor, entity->sprite.source_width);
        put_u32(&cursor, entity->sprite.source_height);
        put_u64(&cursor, texture_hash);
        put_u32(&cursor, rigid->type);
        put_u32(&cursor, (uint32_t)rigid->inverse_mass);
        put_u32(&cursor, (uint32_t)rigid->restitution);
        put_u32(&cursor, (uint32_t)rigid->friction);
    }

    put_u32(&cursor, crc32_bytes(output, required - SCENE_CRC_BYTES));
    return HYR_OK;
}

HyrStatus hyr_scene_load(
    HyrWorld *world,
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint64_t destination_world_id) {
    HyrWorld staged;
    const uint8_t *cursor;
    uint32_t version;
    uint32_t tick_hz;
    uint64_t tick;
    uint64_t accumulator;
    uint32_t index;
    size_t expected = SCENE_HEADER_BYTES + HYR_MAX_ENTITIES * SCENE_RECORD_BYTES + SCENE_CRC_BYTES;

    if (world == NULL || encoded == NULL || destination_world_id == 0u ||
        world->world_id == 0u || world->world_id != destination_world_id) {
        return HYR_INVALID;
    }
    if (encoded_bytes != expected) return HYR_BUFFER_SMALL;
    if (memcmp(encoded, "HYRSCN1\0", 8u) != 0) return HYR_INVALID;
    cursor = encoded + 8u;
    version = get_u32(&cursor);
    tick_hz = get_u32(&cursor);
    tick = get_u64(&cursor);
    accumulator = get_u64(&cursor);
    if (version != HYR_SCENE_SAVE_VERSION || tick_hz == 0u ||
        tick_hz > 1000u || accumulator > UINT64_C(64000000000) ||
        crc32_bytes(encoded, encoded_bytes - 4u) !=
            ((uint32_t)encoded[encoded_bytes - 4u] |
             ((uint32_t)encoded[encoded_bytes - 3u] << 8) |
             ((uint32_t)encoded[encoded_bytes - 2u] << 16) |
             ((uint32_t)encoded[encoded_bytes - 1u] << 24))) {
        return HYR_INVALID;
    }

    staged = *world;
    memset(staged.entities, 0, sizeof(staged.entities));
    memset(staged.rigid_bodies, 0, sizeof(staged.rigid_bodies));
    for (index = 0u; index < HYR_MAX_ENTITIES; ++index) {
        HyrEntity *entity = &staged.entities[index];
        HyrRigidBody *rigid = &staged.rigid_bodies[index];
        uint64_t texture_hash;

        entity->generation = get_u32(&cursor);
        entity->active = get_u32(&cursor);
        entity->flags = get_u32(&cursor);
        entity->transform.x = (int32_t)get_u32(&cursor);
        entity->transform.y = (int32_t)get_u32(&cursor);
        entity->transform.sx = (int32_t)get_u32(&cursor);
        entity->transform.sy = (int32_t)get_u32(&cursor);
        entity->velocity.x_per_sec = (int32_t)get_u32(&cursor);
        entity->velocity.y_per_sec = (int32_t)get_u32(&cursor);
        entity->velocity.rx = (int64_t)get_u64(&cursor);
        entity->velocity.ry = (int64_t)get_u64(&cursor);
        entity->body.half_w = (int32_t)get_u32(&cursor);
        entity->body.half_h = (int32_t)get_u32(&cursor);
        entity->body.layer_mask = get_u32(&cursor);
        entity->body.collide_mask = get_u32(&cursor);
        entity->sprite.color = get_u32(&cursor);
        entity->sprite.width = (int32_t)get_u32(&cursor);
        entity->sprite.height = (int32_t)get_u32(&cursor);
        entity->sprite.layer = (int32_t)get_u32(&cursor);
        entity->sprite.source_x = get_u32(&cursor);
        entity->sprite.source_y = get_u32(&cursor);
        entity->sprite.source_width = get_u32(&cursor);
        entity->sprite.source_height = get_u32(&cursor);
        texture_hash = get_u64(&cursor);
        rigid->type = get_u32(&cursor);
        rigid->inverse_mass = (int32_t)get_u32(&cursor);
        rigid->restitution = (int32_t)get_u32(&cursor);
        rigid->friction = (int32_t)get_u32(&cursor);

        if (entity->active > 2u || (entity->flags & ~UINT32_C(15)) != 0u ||
            (entity->active == 1u && entity->generation == 0u) ||
            entity->transform.sx < 0 || entity->transform.sy < 0 ||
            entity->body.half_w < 0 || entity->body.half_h < 0 ||
            (rigid->type != HYR_RIGID_BODY_NONE &&
             rigid->type != HYR_RIGID_BODY_STATIC &&
             rigid->type != HYR_RIGID_BODY_DYNAMIC &&
             rigid->type != HYR_RIGID_BODY_KINEMATIC)) {
            return HYR_INVALID;
        }
        if (texture_hash != 0u) {
            uint32_t texture_index;
            int found = 0;
            for (texture_index = 0u; texture_index < HYR_MAX_TEXTURES; ++texture_index) {
                const HyrTextureSlot *slot = &staged.textures[texture_index];
                if (slot->active == 1u && slot->content_hash == texture_hash) {
                    entity->sprite.texture_index = texture_index;
                    entity->sprite.texture_generation = slot->generation;
                    found = 1;
                    break;
                }
            }
            if (!found) return HYR_STALE;
        }
        if (rigid->type == HYR_RIGID_BODY_DYNAMIC &&
            (rigid->inverse_mass <= 0 || rigid->restitution < 0 ||
             rigid->restitution > HYR_Q16_ONE || rigid->friction < 0 ||
             rigid->friction > HYR_Q16_ONE)) return HYR_INVALID;
        if ((entity->flags & UINT32_C(8)) != 0u &&
            (entity->sprite.width <= 0 || entity->sprite.height <= 0)) return HYR_INVALID;
    }

    staged.world_id = destination_world_id;
    staged.tick_hz = tick_hz;
    staged.tick = tick;
    staged.accumulator = accumulator;
    {
        uint64_t state_hash;
        if (hyr_world_state_hash(&staged, &state_hash) != HYR_OK) return HYR_INVALID;
        (void)state_hash;
    }
    *world = staged;
    return HYR_OK;
}

HyrStatus hyr_scene_editor_init(HyrSceneEditor *editor, HyrWorld *world) {
    if (editor == NULL || world == NULL || world->world_id == 0u) return HYR_INVALID;
    memset(editor, 0, sizeof(*editor));
    editor->world = world;
    return HYR_OK;
}

HyrStatus hyr_scene_editor_select(HyrSceneEditor *editor, HyrHandle entity) {
    if (editor == NULL || editor->world == NULL) return HYR_INVALID;
    if (entity.world_id != editor->world->world_id ||
        entity.index >= HYR_MAX_ENTITIES || entity.generation == 0u ||
        editor->world->entities[entity.index].active != 1u ||
        editor->world->entities[entity.index].generation != entity.generation) {
        return HYR_STALE;
    }
    editor->selected = entity;
    return HYR_OK;
}

HyrStatus hyr_scene_editor_transform(HyrSceneEditor *editor, HyrTransform transform) {
    HyrEntity *entity;
    HyrEditorCommand command;
    HyrStatus status;
    if (editor == NULL || editor->world == NULL) return HYR_INVALID;
    if (editor->selected.generation == 0u ||
        editor->selected.index >= HYR_MAX_ENTITIES) return HYR_STALE;
    entity = &editor->world->entities[editor->selected.index];
    if (entity->active != 1u || entity->generation != editor->selected.generation) return HYR_STALE;
    command.entity = editor->selected;
    command.before = entity->transform;
    command.after = transform;
    status = hyr_transform_set(editor->world, editor->selected, transform);
    if (status != HYR_OK) return status;

    if (editor->history_cursor < editor->history_count) {
        editor->history_count = editor->history_cursor;
    }
    if (editor->history_count == HYR_SCENE_HISTORY_CAPACITY) {
        memmove(&editor->history[0], &editor->history[1],
                (HYR_SCENE_HISTORY_CAPACITY - 1u) * sizeof(editor->history[0]));
        --editor->history_count;
        if (editor->history_cursor > 0u) --editor->history_cursor;
    }
    editor->history[editor->history_count++] = command;
    editor->history_cursor = editor->history_count;
    return HYR_OK;
}

HyrStatus hyr_scene_editor_undo(HyrSceneEditor *editor) {
    HyrEditorCommand *command;
    HyrStatus status;
    if (editor == NULL || editor->world == NULL) return HYR_INVALID;
    if (editor->history_cursor == 0u) return HYR_STALE;
    command = &editor->history[editor->history_cursor - 1u];
    status = hyr_transform_set(editor->world, command->entity, command->before);
    if (status == HYR_OK) --editor->history_cursor;
    return status;
}

HyrStatus hyr_scene_editor_redo(HyrSceneEditor *editor) {
    HyrEditorCommand *command;
    HyrStatus status;
    if (editor == NULL || editor->world == NULL) return HYR_INVALID;
    if (editor->history_cursor >= editor->history_count) return HYR_STALE;
    command = &editor->history[editor->history_cursor];
    status = hyr_transform_set(editor->world, command->entity, command->after);
    if (status == HYR_OK) ++editor->history_cursor;
    return status;
}
