#include "reaper/hope_you_rise_presentation.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static HyrPresentationFighter make_fighter(
    uint16_t slot,
    int16_t layer,
    HyrPresentationAtlas atlas,
    const HyrPresentationClip *clip,
    const HyrPresentationPlayer *player) {
    HyrPresentationFighter fighter;
    memset(&fighter, 0, sizeof(fighter));
    fighter.fighter.handle.slot = slot;
    fighter.fighter.handle.generation = 1u;
    fighter.fighter.facing = HYR_FACING_E;
    fighter.fighter.action = HYR_ACTION_IDLE;
    fighter.fighter.health = HYR_COMBAT_HEALTH_MAX;
    fighter.fighter.is_active = 1u;
    fighter.atlas = atlas;
    fighter.clip = clip;
    fighter.player = player;
    fighter.scale_x_q16 = HYR_PRESENTATION_Q16_ONE;
    fighter.scale_y_q16 = HYR_PRESENTATION_Q16_ONE;
    fighter.layer = layer;
    fighter.tint_argb = UINT32_C(0xffffffff);
    return fighter;
}

static void test_animation_timing_and_loop_events(void) {
    const HyrPresentationFrame frames[] = {
        { 0u, 0u, 1u, 1u, 0, 0, 2u, 0u, 1u },
        { 1u, 0u, 1u, 1u, 0, 0, 1u, 0u, 2u }
    };
    const HyrPresentationClip clip = { frames, 2u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationEvent events[2];
    size_t required = 0u;

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    assert(player.frame_index == 0u && player.elapsed_ticks == 0u && player.is_playing == 1u);
    assert(hyr_presentation_animation_advance(
        &clip, &player, 3u, events, 2u, &required) == HYR_PRESENTATION_OK);
    assert(required == 2u);
    assert(events[0].frame_index == 1u && events[0].event_flags == 2u);
    assert(events[0].loop_index == 0u);
    assert(events[1].frame_index == 0u && events[1].event_flags == 1u);
    assert(events[1].loop_index == 1u);
    assert(player.frame_index == 0u && player.elapsed_ticks == 0u);
    assert(player.loops_completed == 1u && player.is_playing == 1u);
}

static void test_animation_capacity_failure_is_atomic(void) {
    const HyrPresentationFrame frames[] = {
        { 0u, 0u, 1u, 1u, 0, 0, 2u, 0u, 1u },
        { 1u, 0u, 1u, 1u, 0, 0, 1u, 0u, 2u }
    };
    const HyrPresentationClip clip = { frames, 2u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationPlayer before;
    HyrPresentationEvent event = { 77u, 0u, 99u, 88u };
    size_t required = 0u;

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    before = player;
    assert(hyr_presentation_animation_advance(
        &clip, &player, 3u, &event, 1u, &required) == HYR_PRESENTATION_BUFFER_TOO_SMALL);
    assert(required == 2u);
    assert(memcmp(&player, &before, sizeof(player)) == 0);
    assert(event.frame_index == 77u && event.event_flags == 99u && event.loop_index == 88u);
    assert(hyr_presentation_animation_advance(
        &clip, &player, 3u, NULL, 0u, &required) == HYR_PRESENTATION_BUFFER_TOO_SMALL);
    assert(required == 2u);
    assert(memcmp(&player, &before, sizeof(player)) == 0);
}

static void test_non_looping_animation_holds_last_frame(void) {
    const HyrPresentationFrame frames[] = {
        { 0u, 0u, 1u, 1u, 0, 0, 1u, 0u, 0u },
        { 1u, 0u, 1u, 1u, 0, 0, 2u, 0u, 0u }
    };
    const HyrPresentationClip clip = { frames, 2u, 0u, 0u };
    HyrPresentationPlayer player;
    const HyrPresentationFrame *current = NULL;
    size_t required = 0u;

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    assert(hyr_presentation_animation_advance(
        &clip, &player, 20u, NULL, 0u, &required) == HYR_PRESENTATION_OK);
    assert(required == 0u);
    assert(player.frame_index == 1u && player.is_playing == 0u);
    assert(hyr_presentation_animation_current_frame(&clip, &player, &current) == HYR_PRESENTATION_OK);
    assert(current == &frames[1]);
    assert(hyr_presentation_animation_advance(
        &clip, &player, 100u, NULL, 0u, &required) == HYR_PRESENTATION_OK);
    assert(player.frame_index == 1u && player.is_playing == 0u);
}

static void test_pixel_art_rendering_and_directional_mirroring(void) {
    const uint32_t atlas_pixels[] = {
        UINT32_C(0xffff0000), UINT32_C(0xff00ff00),
        UINT32_C(0xff0000ff), UINT32_C(0x00000000)
    };
    const HyrPresentationAtlas atlas = {
        atlas_pixels, sizeof(atlas_pixels), 2u, 2u, 2u
    };
    const HyrPresentationFrame frames[] = {
        { 0u, 0u, 2u, 2u, 1, 1, 1u, 0u, 0u }
    };
    const HyrPresentationClip clip = { frames, 1u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationFighter fighter;
    HyrPresentationSurface target;
    HyrPresentationCamera camera = { 0, 0, HYR_PRESENTATION_Q16_ONE };
    uint32_t pixels[8u * 8u];

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    fighter = make_fighter(0u, 0, atlas, &clip, &player);
    target = (HyrPresentationSurface){ pixels, sizeof(pixels), 8u, 8u, 8u };

    assert(hyr_presentation_render(&fighter, 1u, target, camera, UINT32_C(0xff000000)) == HYR_PRESENTATION_OK);
    assert(pixels[3u * 8u + 3u] == UINT32_C(0xffff0000));
    assert(pixels[3u * 8u + 4u] == UINT32_C(0xff00ff00));
    assert(pixels[4u * 8u + 3u] == UINT32_C(0xff0000ff));
    assert(pixels[4u * 8u + 4u] == UINT32_C(0xff000000));

    fighter.fighter.facing = HYR_FACING_W;
    assert(hyr_presentation_render(&fighter, 1u, target, camera, UINT32_C(0xff000000)) == HYR_PRESENTATION_OK);
    assert(pixels[3u * 8u + 3u] == UINT32_C(0xff00ff00));
    assert(pixels[3u * 8u + 4u] == UINT32_C(0xffff0000));
}

static void test_stable_layer_order_and_alpha_compositing(void) {
    const uint32_t red_pixel[] = { UINT32_C(0x80ff0000) };
    const uint32_t blue_pixel[] = { UINT32_C(0xff0000ff) };
    const HyrPresentationAtlas red_atlas = { red_pixel, sizeof(red_pixel), 1u, 1u, 1u };
    const HyrPresentationAtlas blue_atlas = { blue_pixel, sizeof(blue_pixel), 1u, 1u, 1u };
    const HyrPresentationFrame frame[] = {
        { 0u, 0u, 1u, 1u, 0, 0, 1u, 0u, 0u }
    };
    const HyrPresentationClip clip = { frame, 1u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationFighter fighters[2];
    HyrPresentationSurface target;
    HyrPresentationCamera camera = { 0, 0, HYR_PRESENTATION_Q16_ONE };
    uint32_t pixels[8u * 8u];

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    fighters[0] = make_fighter(1u, 0, blue_atlas, &clip, &player);
    fighters[1] = make_fighter(0u, 1, red_atlas, &clip, &player);
    target = (HyrPresentationSurface){ pixels, sizeof(pixels), 8u, 8u, 8u };

    assert(hyr_presentation_render(fighters, 2u, target, camera, UINT32_C(0xff000000)) == HYR_PRESENTATION_OK);
    assert(pixels[4u * 8u + 4u] == UINT32_C(0xff80007f));
}

static void test_camera_zoom_and_render_clipping(void) {
    const uint32_t atlas_pixels[] = {
        UINT32_C(0xffffffff)
    };
    const HyrPresentationAtlas atlas = { atlas_pixels, sizeof(atlas_pixels), 1u, 1u, 1u };
    const HyrPresentationFrame frames[] = {
        { 0u, 0u, 1u, 1u, 0, 0, 1u, 0u, 0u }
    };
    const HyrPresentationClip clip = { frames, 1u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationFighter fighter;
    HyrPresentationSurface target;
    HyrPresentationCamera camera = { 0, 0, 2 * HYR_PRESENTATION_Q16_ONE };
    uint32_t pixels[8u * 8u];

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    fighter = make_fighter(0u, 0, atlas, &clip, &player);
    fighter.scale_x_q16 = 2 * HYR_PRESENTATION_Q16_ONE;
    fighter.scale_y_q16 = 2 * HYR_PRESENTATION_Q16_ONE;
    fighter.fighter.position.x = HYR_PRESENTATION_Q16_ONE;
    target = (HyrPresentationSurface){ pixels, sizeof(pixels), 8u, 8u, 8u };

    assert(hyr_presentation_render(&fighter, 1u, target, camera, 0u) == HYR_PRESENTATION_OK);
    assert(pixels[4u * 8u + 7u] == UINT32_C(0xffffffff));
    assert(pixels[4u * 8u + 6u] == UINT32_C(0xffffffff));
    assert(pixels[4u * 8u + 5u] == 0u);
}

static void test_invalid_frame_is_rejected_before_surface_clear(void) {
    const uint32_t atlas_pixels[] = { UINT32_C(0xffffffff) };
    const HyrPresentationAtlas atlas = { atlas_pixels, sizeof(atlas_pixels), 1u, 1u, 1u };
    const HyrPresentationFrame frames[] = {
        { 1u, 0u, 1u, 1u, 0, 0, 1u, 0u, 0u }
    };
    const HyrPresentationClip clip = { frames, 1u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationFighter fighter;
    HyrPresentationSurface target;
    HyrPresentationCamera camera = { 0, 0, HYR_PRESENTATION_Q16_ONE };
    uint32_t pixels[8u * 8u];

    memset(pixels, 0x5a, sizeof(pixels));
    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    fighter = make_fighter(0u, 0, atlas, &clip, &player);
    target = (HyrPresentationSurface){ pixels, sizeof(pixels), 8u, 8u, 8u };
    assert(hyr_presentation_render(&fighter, 1u, target, camera, 0u) == HYR_PRESENTATION_INVALID_ARGUMENT);
    assert(pixels[0] == UINT32_C(0x5a5a5a5a));
}

static void test_duplicate_fighter_slots_and_short_surface_are_rejected(void) {
    const uint32_t atlas_pixels[] = { UINT32_C(0xffffffff) };
    const HyrPresentationAtlas atlas = { atlas_pixels, sizeof(atlas_pixels), 1u, 1u, 1u };
    const HyrPresentationFrame frames[] = {
        { 0u, 0u, 1u, 1u, 0, 0, 1u, 0u, 0u }
    };
    const HyrPresentationClip clip = { frames, 1u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationFighter fighters[2];
    HyrPresentationSurface target;
    HyrPresentationCamera camera = { 0, 0, HYR_PRESENTATION_Q16_ONE };
    uint32_t pixels[8u * 8u];

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    fighters[0] = make_fighter(0u, 0, atlas, &clip, &player);
    fighters[1] = make_fighter(0u, 1, atlas, &clip, &player);
    target = (HyrPresentationSurface){ pixels, sizeof(pixels), 8u, 8u, 8u };
    assert(hyr_presentation_render(fighters, 2u, target, camera, 0u) == HYR_PRESENTATION_INVALID_ARGUMENT);

    target.buffer_bytes = sizeof(uint32_t);
    assert(hyr_presentation_render(fighters, 1u, target, camera, 0u) == HYR_PRESENTATION_BUFFER_TOO_SMALL);
}


static void test_loop_counter_overflow_is_atomic(void) {
    const HyrPresentationFrame frames[] = {
        { 0u, 0u, 1u, 1u, 0, 0, 1u, 0u, 0u }
    };
    const HyrPresentationClip clip = { frames, 1u, 1u, 0u };
    HyrPresentationPlayer player;
    HyrPresentationPlayer before;
    size_t required = 0u;

    assert(hyr_presentation_animation_start(&clip, &player) == HYR_PRESENTATION_OK);
    player.loops_completed = UINT32_MAX;
    before = player;
    assert(hyr_presentation_animation_advance(
        &clip, &player, 1u, NULL, 0u, &required) == HYR_PRESENTATION_OVERFLOW);
    assert(memcmp(&player, &before, sizeof(player)) == 0);
}

int main(void) {
    test_animation_timing_and_loop_events();
    test_animation_capacity_failure_is_atomic();
    test_non_looping_animation_holds_last_frame();
    test_pixel_art_rendering_and_directional_mirroring();
    test_stable_layer_order_and_alpha_compositing();
    test_camera_zoom_and_render_clipping();
    test_invalid_frame_is_rejected_before_surface_clear();
    test_duplicate_fighter_slots_and_short_surface_are_rejected();
    test_loop_counter_overflow_is_atomic();
    puts("HopeYouRise sprite presentation tests passed.");
    return 0;
}
