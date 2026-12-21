#include "reaper/sprite_forge.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_batch_uses_one_shared_palette_and_preserves_alpha(void) {
    const uint8_t reference_pixels[] = {255u, 0u, 255u, 255u};
    const uint8_t green_pixel[] = {0u, 255u, 0u, 192u};
    const uint8_t mixed_pixels[] = {
        0u, 255u, 0u, 255u,
        255u, 0u, 0u, 0u
    };
    uint8_t first_output[8] = {0u};
    uint8_t second_output[8] = {0u};
    ReaperSpriteImageView references[] = {
        {1u, 1u, 4u, reference_pixels}
    };
    ReaperSpriteImageView sources[] = {
        {1u, 1u, 4u, green_pixel},
        {2u, 1u, 8u, mixed_pixels}
    };
    ReaperSpriteImageBuffer outputs[] = {
        {2u, 1u, 8u, first_output},
        {2u, 1u, 8u, second_output}
    };
    ReaperSpriteForgeOptions options = {
        2u, 1u, REAPER_SPRITE_FIT_CONTAIN,
        REAPER_SPRITE_FILTER_NEAREST, 1000u
    };
    ReaperSpriteStyleProfile profile;

    memset(&profile, 0, sizeof(profile));
    assert(reaper_sprite_forge_batch(
        references, 1u, sources, 2u, &options, outputs, &profile) ==
        REAPER_SPRITE_FORGE_OK);

    assert(profile.reference_count == 1u);
    assert(profile.color_count == 1u);
    assert(profile.rgba[0][0] >= 240u);
    assert(profile.rgba[0][2] >= 240u);

    /* The square source is centered and its unused canvas column stays clear. */
    assert(first_output[0] >= 240u);
    assert(first_output[2] >= 240u);
    assert(first_output[3] == 192u);
    assert(first_output[7] == 0u);

    /* The transparent source pixel remains transparent after style mapping. */
    assert(second_output[0] >= 240u);
    assert(second_output[2] >= 240u);
    assert(second_output[3] == 255u);
    assert(second_output[7] == 0u);
}

static void test_forge_is_deterministic(void) {
    const uint8_t reference_pixels[] = {
        20u, 30u, 40u, 255u,
        20u, 30u, 40u, 255u
    };
    const uint8_t source_pixels[] = {
        190u, 80u, 10u, 255u,
        10u, 80u, 190u, 255u
    };
    uint8_t first[8] = {0u};
    uint8_t second[8] = {0u};
    ReaperSpriteImageView references[] = {
        {2u, 1u, 8u, reference_pixels}
    };
    ReaperSpriteImageView sources[] = {
        {2u, 1u, 8u, source_pixels}
    };
    ReaperSpriteImageBuffer first_output[] = {{2u, 1u, 8u, first}};
    ReaperSpriteImageBuffer second_output[] = {{2u, 1u, 8u, second}};
    ReaperSpriteForgeOptions options = {
        2u, 1u, REAPER_SPRITE_FIT_CONTAIN,
        REAPER_SPRITE_FILTER_BILINEAR, 675u
    };
    ReaperSpriteStyleProfile profile_a;
    ReaperSpriteStyleProfile profile_b;

    assert(reaper_sprite_forge_batch(
        references, 1u, sources, 1u, &options, first_output, &profile_a) ==
        REAPER_SPRITE_FORGE_OK);
    assert(reaper_sprite_forge_batch(
        references, 1u, sources, 1u, &options, second_output, &profile_b) ==
        REAPER_SPRITE_FORGE_OK);
    assert(memcmp(first, second, sizeof(first)) == 0);
    assert(memcmp(&profile_a, &profile_b, sizeof(profile_a)) == 0);
}

static void test_invalid_batch_does_not_modify_earlier_outputs(void) {
    const uint8_t reference_pixels[] = {1u, 2u, 3u, 255u};
    const uint8_t source_pixels[] = {4u, 5u, 6u, 255u};
    uint8_t first_output_pixels[4] = {77u, 77u, 77u, 77u};
    uint8_t second_output_pixels[4] = {88u, 88u, 88u, 88u};
    ReaperSpriteImageView references[] = {{1u, 1u, 4u, reference_pixels}};
    ReaperSpriteImageView sources[] = {{1u, 1u, 4u, source_pixels},
                                       {1u, 1u, 4u, source_pixels}};
    ReaperSpriteImageBuffer outputs[] = {{1u, 1u, 4u, first_output_pixels},
                                         {2u, 1u, 4u, second_output_pixels}};
    ReaperSpriteForgeOptions options = {
        1u, 1u, REAPER_SPRITE_FIT_CONTAIN,
        REAPER_SPRITE_FILTER_NEAREST, 1000u
    };
    ReaperSpriteStyleProfile profile;

    assert(reaper_sprite_forge_batch(
        references, 1u, sources, 2u, &options, outputs, &profile) ==
        REAPER_SPRITE_FORGE_OUTPUT_MISMATCH);
    assert(first_output_pixels[0] == 77u);
    assert(second_output_pixels[0] == 88u);
}

static void test_invalid_inputs_and_aliasing_are_rejected(void) {
    const uint8_t pixels[] = {1u, 2u, 3u, 255u};
    ReaperSpriteImageView image = {1u, 1u, 4u, pixels};
    ReaperSpriteImageView bad_stride = {1u, 1u, 3u, pixels};
    ReaperSpriteImageBuffer output = {1u, 1u, 4u, (uint8_t *)pixels};
    ReaperSpriteForgeOptions options = {
        1u, 1u, REAPER_SPRITE_FIT_CONTAIN,
        REAPER_SPRITE_FILTER_NEAREST, 1000u
    };
    ReaperSpriteStyleProfile profile;

    assert(reaper_sprite_style_analyze(&bad_stride, 1u, &profile) ==
           REAPER_SPRITE_FORGE_INVALID_DIMENSIONS);
    assert(reaper_sprite_style_analyze(&image, 0u, &profile) ==
           REAPER_SPRITE_FORGE_INVALID_ARGUMENT);
    assert(reaper_sprite_style_analyze(&image, 1u, &profile) ==
           REAPER_SPRITE_FORGE_OK);
    assert(reaper_sprite_apply_style(&image, &profile, &options, &output) ==
           REAPER_SPRITE_FORGE_ALIASING);
}

static void test_empty_reference_palette_is_rejected(void) {
    const uint8_t transparent_pixel[] = {0u, 0u, 0u, 0u};
    ReaperSpriteImageView reference = {1u, 1u, 4u, transparent_pixel};
    ReaperSpriteStyleProfile profile;

    assert(reaper_sprite_style_analyze(&reference, 1u, &profile) ==
           REAPER_SPRITE_FORGE_EMPTY_REFERENCE);
}

int main(void) {
    test_batch_uses_one_shared_palette_and_preserves_alpha();
    test_forge_is_deterministic();
    test_invalid_batch_does_not_modify_earlier_outputs();
    test_invalid_inputs_and_aliasing_are_rejected();
    test_empty_reference_palette_is_rejected();
    puts("Reaper Sprite Forge C17 tests passed");
    return 0;
}
