#include "hyr/hyr.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void write_u16_le(uint8_t *bytes, size_t offset, uint16_t value) {
    bytes[offset] = (uint8_t)(value & UINT16_C(0xff));
    bytes[offset + 1u] = (uint8_t)(value >> 8);
}

static void write_u32_le(uint8_t *bytes, size_t offset, uint32_t value) {
    bytes[offset] = (uint8_t)(value & UINT32_C(0xff));
    bytes[offset + 1u] = (uint8_t)((value >> 8) & UINT32_C(0xff));
    bytes[offset + 2u] = (uint8_t)((value >> 16) & UINT32_C(0xff));
    bytes[offset + 3u] = (uint8_t)(value >> 24);
}

static void make_2x2_bmp24(uint8_t bytes[70]) {
    memset(bytes, 0, 70u);
    bytes[0] = (uint8_t)'B';
    bytes[1] = (uint8_t)'M';
    write_u32_le(bytes, 2u, 70u);
    write_u32_le(bytes, 10u, 54u);
    write_u32_le(bytes, 14u, 40u);
    write_u32_le(bytes, 18u, 2u);
    write_u32_le(bytes, 22u, 2u);
    write_u16_le(bytes, 26u, 1u);
    write_u16_le(bytes, 28u, 24u);
    write_u32_le(bytes, 34u, 16u);

    /* Bottom-up scanlines: blue/white first, red/green second. */
    bytes[54] = 255u; bytes[55] = 0u; bytes[56] = 0u;
    bytes[57] = 255u; bytes[58] = 255u; bytes[59] = 255u;
    bytes[62] = 0u; bytes[63] = 0u; bytes[64] = 255u;
    bytes[65] = 0u; bytes[66] = 255u; bytes[67] = 0u;
}

static void test_bmp_24_bit_row_orientation_and_bounds(void) {
    uint8_t bmp[70];
    uint32_t output[4] = {0u, 0u, 0u, 0u};
    HyrImageInfo info = {0u, 0u, 0u, 0u};

    make_2x2_bmp24(bmp);
    assert(hyr_bmp_decode_argb8888(
        bmp, sizeof(bmp), output, sizeof(output), &info) == HYR_OK);
    assert(info.width == 2u && info.height == 2u && info.pitch_pixels == 2u);
    assert(info.required_bytes == sizeof(output));
    assert(output[0] == UINT32_C(0xffff0000));
    assert(output[1] == UINT32_C(0xff00ff00));
    assert(output[2] == UINT32_C(0xff0000ff));
    assert(output[3] == UINT32_C(0xffffffff));

    /* A top-down DIB stores the same visual rows in the opposite byte order. */
    make_2x2_bmp24(bmp);
    write_u32_le(bmp, 22u, UINT32_C(0xfffffffe));
    {
        uint8_t row[8];
        memcpy(row, &bmp[54], sizeof(row));
        memcpy(&bmp[54], &bmp[62], sizeof(row));
        memcpy(&bmp[62], row, sizeof(row));
    }
    assert(hyr_bmp_decode_argb8888(
        bmp, sizeof(bmp), output, sizeof(output), &info) == HYR_OK);
    assert(output[0] == UINT32_C(0xffff0000));
    assert(output[2] == UINT32_C(0xff0000ff));

    {
        uint32_t untouched[4] = {7u, 7u, 7u, 7u};
        assert(hyr_bmp_decode_argb8888(
            bmp, sizeof(bmp), untouched, sizeof(uint32_t), &info) == HYR_BUFFER_SMALL);
        assert(untouched[0] == 7u && untouched[3] == 7u);
    }
    assert(hyr_bmp_decode_argb8888(
        bmp, 53u, output, sizeof(output), &info) == HYR_BUFFER_SMALL);

    bmp[0] = (uint8_t)'X';
    assert(hyr_bmp_decode_argb8888(
        bmp, sizeof(bmp), output, sizeof(output), &info) == HYR_INVALID);
}

static void test_bmp_32_bit_alpha_policy_and_bad_offset(void) {
    uint8_t bmp[58];
    uint32_t output = UINT32_C(0x12345678);
    HyrImageInfo info = {0u, 0u, 0u, 0u};

    memset(bmp, 0, sizeof(bmp));
    bmp[0] = (uint8_t)'B';
    bmp[1] = (uint8_t)'M';
    write_u32_le(bmp, 2u, (uint32_t)sizeof(bmp));
    write_u32_le(bmp, 10u, 54u);
    write_u32_le(bmp, 14u, 40u);
    write_u32_le(bmp, 18u, 1u);
    write_u32_le(bmp, 22u, 1u);
    write_u16_le(bmp, 26u, 1u);
    write_u16_le(bmp, 28u, 32u);
    bmp[54] = 3u;
    bmp[55] = 2u;
    bmp[56] = 1u;
    bmp[57] = 0u; /* Reserved alpha in BI_RGB; importer deliberately writes opaque. */

    assert(hyr_bmp_decode_argb8888(
        bmp, sizeof(bmp), &output, sizeof(output), &info) == HYR_OK);
    assert(output == UINT32_C(0xff010203));

    output = UINT32_C(0x12345678);
    write_u32_le(bmp, 10u, UINT32_MAX);
    assert(hyr_bmp_decode_argb8888(
        bmp, sizeof(bmp), &output, sizeof(output), &info) == HYR_BUFFER_SMALL);
    assert(output == UINT32_C(0x12345678));
}

static void test_texture_registry_render_lifetime_and_hash(void) {
    HyrWorld world;
    HyrHandle entity;
    HyrTextureHandle texture;
    const uint32_t atlas_pixels[2] = {
        UINT32_C(0xffff0000), UINT32_C(0x8000ff00)
    };
    uint32_t framebuffer[8u * 8u];
    HyrSurface surface = {framebuffer, sizeof(framebuffer), 8u, 8u, 8u};
    HyrCamera camera = {0, 0, HYR_Q16_ONE};
    uint64_t before_hash;
    uint64_t after_hash;

    assert(hyr_world_init(&world, UINT64_C(77), 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &entity) == HYR_OK);
    assert(hyr_transform_set(&world, entity, (HyrTransform){
        3 * HYR_Q16_ONE, 3 * HYR_Q16_ONE, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);

    assert(hyr_world_state_hash(&world, &before_hash) == HYR_OK);
    assert(hyr_texture_register_argb8888(
        &world, atlas_pixels, sizeof(atlas_pixels), 2u, 1u, 2u, &texture) == HYR_OK);
    assert(hyr_world_state_hash(&world, &after_hash) == HYR_OK);
    assert(before_hash != after_hash);
    assert(hyr_texture_register_argb8888(
        &world, atlas_pixels, sizeof(uint32_t), 2u, 1u, 2u, &texture) == HYR_BUFFER_SMALL);

    assert(hyr_sprite_texture_set(
        &world, entity, texture, 0u, 0u, 2u, 1u, 2, 1, 4,
        UINT32_C(0xffffffff)) == HYR_OK);
    assert(hyr_texture_unregister(&world, texture) == HYR_BUSY);
    assert(hyr_render(&world, surface, camera, UINT32_C(0xff0000ff)) == HYR_OK);
    assert(framebuffer[3u * 8u + 2u] == UINT32_C(0xffff0000));
    assert(framebuffer[3u * 8u + 3u] == UINT32_C(0xff00807f));

    /* Replacing the textured sprite releases its registry reference. */
    assert(hyr_sprite_set(&world, entity, (HyrSprite){
        UINT32_C(0xffffffff), 1, 1, 4, 0u, 0u, 0u, 0u, 0u, 0u
    }) == HYR_OK);
    assert(hyr_texture_unregister(&world, texture) == HYR_OK);
    assert(hyr_sprite_texture_set(
        &world, entity, texture, 0u, 0u, 2u, 1u, 2, 1, 4,
        UINT32_C(0xffffffff)) == HYR_STALE);

    {
        HyrTextureHandle replacement;
        assert(hyr_texture_register_argb8888(
            &world, atlas_pixels, sizeof(atlas_pixels), 2u, 1u, 2u,
            &replacement) == HYR_OK);
        assert(replacement.index == texture.index);
        assert(replacement.generation != texture.generation);
        assert(hyr_texture_unregister(&world, texture) == HYR_STALE);
        assert(hyr_texture_unregister(&world, replacement) == HYR_OK);
    }
}

static void test_texture_capacity_and_invalid_crop(void) {
    HyrWorld world;
    HyrHandle entity;
    HyrTextureHandle handles[HYR_MAX_TEXTURES];
    HyrTextureHandle overflow = {0u, 0u, 0u};
    const uint32_t pixel = UINT32_C(0xffabcdef);
    uint32_t index;

    assert(hyr_world_init(&world, UINT64_C(78), 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &entity) == HYR_OK);
    for (index = 0u; index < HYR_MAX_TEXTURES; ++index) {
        assert(hyr_texture_register_argb8888(
            &world, &pixel, sizeof(pixel), 1u, 1u, 1u, &handles[index]) == HYR_OK);
    }
    assert(hyr_texture_register_argb8888(
        &world, &pixel, sizeof(pixel), 1u, 1u, 1u, &overflow) == HYR_CAPACITY);
    assert(hyr_sprite_texture_set(
        &world, entity, handles[0], 0u, 0u, 2u, 1u, 2, 1, 0,
        UINT32_C(0xffffffff)) == HYR_INVALID);
    for (index = 0u; index < HYR_MAX_TEXTURES; ++index) {
        assert(hyr_texture_unregister(&world, handles[index]) == HYR_OK);
    }
}

static void test_advance_commits_all_fixed_ticks_atomically(void) {
    HyrWorld world;
    HyrHandle entity;
    HyrReport report = {99u, 99u, 99u};
    int32_t starting_x = INT32_MAX - HYR_Q16_ONE;

    assert(hyr_world_init(&world, UINT64_C(79), 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &entity) == HYR_OK);
    assert(hyr_transform_set(&world, entity, (HyrTransform){
        starting_x, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_velocity_set(&world, entity, 60 * HYR_Q16_ONE, 0) == HYR_OK);

    /* Tick one would reach INT32_MAX; tick two overflows. No partial tick is committed. */
    assert(hyr_advance(&world, UINT64_C(33333334), 4u, &report) == HYR_OVERFLOW);
    assert(world.tick == 0u && world.accumulator == 0u);
    assert(world.entities[entity.index].transform.x == starting_x);
    assert(report.steps == 99u && report.tick == 99u && report.backlog == 99u);
}


static void test_shared_draw_list_is_stable_and_capacity_safe(void) {
    HyrWorld world;
    HyrHandle back;
    HyrHandle front;
    HyrDrawCommand commands[HYR_MAX_ENTITIES];
    HyrDrawCommand untouched = {99, 99, 99, 99, 99, 99u, 99u, 99u, 99u, 99u, 99u, 99u, 99u, 99u};
    size_t required = 0u;

    assert(hyr_world_init(&world, UINT64_C(80), 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &back) == HYR_OK);
    assert(hyr_entity_create(&world, &front) == HYR_OK);
    assert(hyr_transform_set(&world, back, (HyrTransform){
        8 * HYR_Q16_ONE, 8 * HYR_Q16_ONE, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_transform_set(&world, front, (HyrTransform){
        4 * HYR_Q16_ONE, 4 * HYR_Q16_ONE, 2 * HYR_Q16_ONE, 2 * HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_sprite_set(&world, back, (HyrSprite){
        UINT32_C(0xff00ff00), 4, 4, 5, 0u, 0u, 0u, 0u, 0u, 0u
    }) == HYR_OK);
    assert(hyr_sprite_set(&world, front, (HyrSprite){
        UINT32_C(0xffff0000), 2, 2, -2, 0u, 0u, 0u, 0u, 0u, 0u
    }) == HYR_OK);

    assert(hyr_build_draw_list(
        &world, (HyrCamera){0, 0, HYR_Q16_ONE},
        &untouched, 1u, &required) == HYR_BUFFER_SMALL);
    assert(required == 2u && untouched.x == 99 && untouched.layer == 99);

    assert(hyr_build_draw_list(
        &world, (HyrCamera){0, 0, HYR_Q16_ONE},
        commands, HYR_MAX_ENTITIES, &required) == HYR_OK);
    assert(required == 2u);
    assert(commands[0].layer == -2 && commands[0].x == 2 && commands[0].y == 2);
    assert(commands[0].width == 4 && commands[0].height == 4);
    assert(commands[0].entity_index == front.index &&
           commands[0].entity_generation == front.generation);
    assert(commands[1].layer == 5 && commands[1].x == 6 && commands[1].y == 6);
    assert(commands[1].width == 4 && commands[1].height == 4);
    assert(commands[1].entity_index == back.index &&
           commands[1].entity_generation == back.generation);
}

static void test_draw_list_rejects_aliasing_world_storage(void) {
    HyrWorld world;
    size_t required = 0u;
    HyrDrawCommand *commands = (HyrDrawCommand *)(void *)&world;
    size_t *required_alias = (size_t *)(void *)&world;

    assert(hyr_world_init(&world, UINT64_C(81), 60u) == HYR_OK);
    assert(hyr_build_draw_list(
        &world, (HyrCamera){0, 0, HYR_Q16_ONE},
        commands, 1u, &required) == HYR_INVALID);
    assert(hyr_build_draw_list(
        &world, (HyrCamera){0, 0, HYR_Q16_ONE},
        NULL, 0u, required_alias) == HYR_INVALID);
}

int main(void) {
    test_bmp_24_bit_row_orientation_and_bounds();
    test_bmp_32_bit_alpha_policy_and_bad_offset();
    test_texture_registry_render_lifetime_and_hash();
    test_texture_capacity_and_invalid_crop();
    test_advance_commits_all_fixed_ticks_atomically();
    test_shared_draw_list_is_stable_and_capacity_safe();
    test_draw_list_rejects_aliasing_world_storage();
    puts("HYR texture pipeline and atomic simulation tests: PASS");
    return 0;
}
