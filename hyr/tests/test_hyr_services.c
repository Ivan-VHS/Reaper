#include "hyr/hyr.h"
#include "hyr/hyr_audio.h"
#include "hyr/hyr_physics.h"
#include "hyr/hyr_rollback.h"
#include "hyr/hyr_scene.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void test_aabb_impulse_and_position_correction(void) {
    HyrWorld world;
    HyrHandle left;
    HyrHandle right;
    HyrPhysicsReport report;
    HyrBody body = {HYR_Q16_ONE, HYR_Q16_ONE, 1u, 1u};
    HyrRigidBody dynamic_body = {
        HYR_RIGID_BODY_DYNAMIC, HYR_Q16_ONE, 0, HYR_Q16_ONE / 8
    };
    HyrPair pair;
    size_t required = 0u;

    assert(hyr_world_init(&world, 501u, 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &left) == HYR_OK);
    assert(hyr_entity_create(&world, &right) == HYR_OK);
    assert(hyr_transform_set(&world, left, (HyrTransform){
        0, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_transform_set(&world, right, (HyrTransform){
        HYR_Q16_ONE + HYR_Q16_ONE / 2, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_body_set(&world, left, body) == HYR_OK);
    assert(hyr_body_set(&world, right, body) == HYR_OK);
    assert(hyr_rigidbody_set(&world, left, dynamic_body) == HYR_OK);
    assert(hyr_rigidbody_set(&world, right, dynamic_body) == HYR_OK);
    assert(hyr_velocity_set(&world, left, HYR_Q16_ONE, 0) == HYR_OK);
    assert(hyr_velocity_set(&world, right, -HYR_Q16_ONE, 0) == HYR_OK);

    assert(hyr_collide_aabb(&world, &pair, 1u, &required) == HYR_OK);
    assert(required == 1u && pair.a == left.index && pair.b == right.index);
    assert(hyr_physics_solve(
        &world, 4u, 0, HYR_Q16_ONE, &report) == HYR_OK);
    assert(report.candidate_pairs == 1u);
    assert(report.resolved_contacts >= 1u);
    assert(world.entities[left.index].transform.x < 0);
    assert(world.entities[right.index].transform.x > HYR_Q16_ONE);
    assert(world.entities[left.index].velocity.x_per_sec == 0);
    assert(world.entities[right.index].velocity.x_per_sec == 0);
}

static void test_physics_advance_solves_after_each_fixed_tick(void) {
    HyrWorld world;
    HyrHandle left;
    HyrHandle right;
    HyrBody body = {HYR_Q16_ONE, HYR_Q16_ONE, 1u, 1u};
    HyrRigidBody dynamic_body = {
        HYR_RIGID_BODY_DYNAMIC, HYR_Q16_ONE, 0, 0
    };
    HyrReport frame_report;
    HyrPhysicsReport physics_report;

    assert(hyr_world_init(&world, 505u, 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &left) == HYR_OK);
    assert(hyr_entity_create(&world, &right) == HYR_OK);
    assert(hyr_transform_set(&world, left, (HyrTransform){
        0, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_transform_set(&world, right, (HyrTransform){
        HYR_Q16_ONE + HYR_Q16_ONE / 2, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_body_set(&world, left, body) == HYR_OK);
    assert(hyr_body_set(&world, right, body) == HYR_OK);
    assert(hyr_rigidbody_set(&world, left, dynamic_body) == HYR_OK);
    assert(hyr_rigidbody_set(&world, right, dynamic_body) == HYR_OK);
    assert(hyr_velocity_set(&world, left, HYR_Q16_ONE, 0) == HYR_OK);
    assert(hyr_velocity_set(&world, right, -HYR_Q16_ONE, 0) == HYR_OK);

    assert(hyr_physics_advance(
        &world, UINT64_C(33333334), 4u, 4u, 0, HYR_Q16_ONE,
        &frame_report, &physics_report) == HYR_OK);
    assert(frame_report.steps == 2u && frame_report.tick == 2u);
    assert(physics_report.candidate_pairs >= 1u);
    assert(physics_report.resolved_contacts >= 1u);
    assert(world.entities[left.index].transform.x < world.entities[right.index].transform.x);
}

static void test_static_body_is_not_integrated(void) {
    HyrWorld world;
    HyrHandle floor;
    HyrBody body = {HYR_Q16_ONE, HYR_Q16_ONE, 1u, 1u};
    HyrRigidBody fixed = {HYR_RIGID_BODY_STATIC, 0, 0, 0};
    HyrReport report;

    assert(hyr_world_init(&world, 502u, 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &floor) == HYR_OK);
    assert(hyr_transform_set(&world, floor, (HyrTransform){
        0, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_body_set(&world, floor, body) == HYR_OK);
    assert(hyr_rigidbody_set(&world, floor, fixed) == HYR_OK);
    assert(hyr_velocity_set(&world, floor, HYR_Q16_ONE, 0) == HYR_OK);
    assert(hyr_advance(&world, UINT64_C(16666667), 2u, &report) == HYR_OK);
    assert(world.entities[floor.index].transform.x == 0);
}

static void test_audio_mixer_and_voice_generations(void) {
    HyrAudioMixer mixer;
    const int16_t samples[] = {10000, -10000, 20000, -20000};
    HyrAudioClip clip = {samples, 4u, 48000u, 1u};
    HyrAudioVoiceHandle voice;
    int16_t output[8] = {0};

    assert(hyr_audio_mixer_init(&mixer, 48000u) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&mixer, &clip, 32767, 0, 0u, &voice) == HYR_AUDIO_OK);
    assert(hyr_audio_mix_i16(&mixer, output, 2u) == HYR_AUDIO_OK);
    assert(output[0] > 9900 && output[0] <= 10000);
    assert(output[1] == output[0]);
    assert(output[2] < -9900 && output[2] >= -10000);
    assert(output[3] == output[2]);
    assert(hyr_audio_stop(&mixer, voice) == HYR_AUDIO_OK);
    assert(hyr_audio_stop(&mixer, voice) == HYR_AUDIO_STALE);
    {
        HyrAudioVoiceHandle replacement;
        assert(hyr_audio_play(&mixer, &clip, 32767, -32768, 1u, &replacement) == HYR_AUDIO_OK);
        assert(replacement.index == voice.index);
        assert(replacement.generation != voice.generation);
        assert(hyr_audio_voice_set_mix(&mixer, replacement, 20000, 32767) == HYR_AUDIO_OK);
    }

    {
        const int16_t single_sample[] = {1200};
        HyrAudioClip short_clip = {single_sample, 1u, 48000u, 1u};
        HyrAudioVoiceHandle finished;
        HyrAudioVoiceHandle next;
        int16_t short_output[4] = {0};
        assert(hyr_audio_play(&mixer, &short_clip, 32767, 0, 0u, &finished) == HYR_AUDIO_OK);
        assert(hyr_audio_mix_i16(&mixer, short_output, 2u) == HYR_AUDIO_OK);
        assert(hyr_audio_play(&mixer, &clip, 32767, 0, 0u, &next) == HYR_AUDIO_OK);
        assert(next.index == finished.index);
        assert(next.generation != finished.generation);
        assert(hyr_audio_stop(&mixer, finished) == HYR_AUDIO_STALE);
    }
}

static void test_scene_save_load_and_editor_history(void) {
    HyrWorld source;
    HyrWorld destination;
    HyrHandle entity;
    HyrSceneEditor editor;
    HyrTransform first = {HYR_Q16_ONE, 2 * HYR_Q16_ONE, HYR_Q16_ONE, HYR_Q16_ONE};
    HyrTransform second = {3 * HYR_Q16_ONE, 4 * HYR_Q16_ONE, 2 * HYR_Q16_ONE, 2 * HYR_Q16_ONE};
    uint8_t encoded[HYR_SCENE_SAVE_BYTES];
    size_t required = 0u;
    uint64_t source_hash;
    uint64_t destination_hash;

    assert(hyr_world_init(&source, 503u, 60u) == HYR_OK);
    assert(hyr_world_init(&destination, 503u, 30u) == HYR_OK);
    assert(hyr_entity_create(&source, &entity) == HYR_OK);
    assert(hyr_transform_set(&source, entity, first) == HYR_OK);
    assert(hyr_velocity_set(&source, entity, HYR_Q16_ONE / 2, 0) == HYR_OK);

    assert(hyr_scene_editor_init(&editor, &source) == HYR_OK);
    assert(hyr_scene_editor_select(&editor, entity) == HYR_OK);
    assert(hyr_scene_editor_transform(&editor, second) == HYR_OK);
    assert(source.entities[entity.index].transform.x == second.x);
    assert(hyr_scene_editor_undo(&editor) == HYR_OK);
    assert(source.entities[entity.index].transform.x == first.x);
    assert(hyr_scene_editor_redo(&editor) == HYR_OK);
    assert(source.entities[entity.index].transform.x == second.x);

    assert(hyr_scene_save(&source, NULL, 0u, &required) == HYR_BUFFER_SMALL);
    assert(required == HYR_SCENE_SAVE_BYTES);
    assert(hyr_scene_save(&source, encoded, sizeof(encoded), &required) == HYR_OK);
    assert(hyr_scene_load(&destination, encoded, required, 503u) == HYR_OK);
    assert(hyr_world_state_hash(&source, &source_hash) == HYR_OK);
    assert(hyr_world_state_hash(&destination, &destination_hash) == HYR_OK);
    assert(source_hash == destination_hash);

    encoded[50] ^= 1u;
    assert(hyr_scene_load(&destination, encoded, required, 503u) == HYR_INVALID);
    assert(hyr_world_state_hash(&destination, &destination_hash) == HYR_OK);
    assert(source_hash == destination_hash);
}

static void test_world_hash_rejects_corrupt_descriptors(void) {
    HyrWorld world;
    HyrHandle entity;
    uint64_t hash = 0u;

    assert(hyr_world_init(&world, 506u, 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &entity) == HYR_OK);
    assert(hyr_transform_set(&world, entity, (HyrTransform){
        0, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_world_state_hash(&world, &hash) == HYR_OK);

    world.entities[entity.index].transform.sx = INT32_C(65) * HYR_Q16_ONE;
    assert(hyr_world_state_hash(&world, &hash) == HYR_INVALID);
    world.entities[entity.index].transform.sx = HYR_Q16_ONE;

    assert(hyr_velocity_set(&world, entity, 0, 0) == HYR_OK);
    world.entities[entity.index].velocity.rx = (int64_t)world.tick_hz;
    assert(hyr_world_state_hash(&world, &hash) == HYR_INVALID);
    world.entities[entity.index].velocity.rx = 0;

    world.rigid_bodies[entity.index].type = HYR_RIGID_BODY_DYNAMIC;
    world.rigid_bodies[entity.index].inverse_mass = HYR_Q16_ONE;
    assert(hyr_world_state_hash(&world, &hash) == HYR_INVALID);
}

static void test_scene_save_rejects_output_aliasing_world(void) {
    HyrWorld world;
    uint64_t before_hash;
    uint64_t after_hash;
    size_t required = 0u;
    uint8_t *aliased_output;

    assert(hyr_world_init(&world, 507u, 60u) == HYR_OK);
    assert(hyr_world_state_hash(&world, &before_hash) == HYR_OK);
    aliased_output = (uint8_t *)(void *)&world;
    assert(hyr_scene_save(
        &world, aliased_output, sizeof(world), &required) == HYR_INVALID);
    assert(hyr_world_state_hash(&world, &after_hash) == HYR_OK);
    assert(before_hash == after_hash);
}

static void test_network_packet_round_trip_and_rejection(void) {
    HyrNetInputFrame source[3] = {
        {10u, 1u, 0u, 0x10u, INT16_MIN, INT16_MAX},
        {10u, 1u, 1u, 0x20u, 1234, -2345},
        {11u, 2u, 0u, 0x40u, -300, 900}
    };
    HyrNetInputFrame decoded[3];
    HyrNetInputFrame untouched[3] = {
        {99u, 99u, 7u, 99u, 99, 99},
        {99u, 99u, 7u, 99u, 99, 99},
        {99u, 99u, 7u, 99u, 99, 99}
    };
    uint8_t packet[HYR_NET_PACKET_MAX_BYTES];
    size_t required = 0u;
    size_t count = 0u;
    HyrNetPacketInfo info;

    assert(hyr_net_input_packet_encode(
        77u, 5u, source, 3u, packet, sizeof(packet), &required) == HYR_OK);
    assert(required == HYR_NET_PACKET_HEADER_BYTES +
        3u * HYR_NET_PACKET_FRAME_BYTES + HYR_NET_PACKET_TRAILER_BYTES);
    assert(hyr_net_input_packet_decode(
        packet, required, 77u, decoded, 3u, &count, &info) == HYR_OK);
    assert(count == 3u && info.session_id == 77u &&
        info.packet_sequence == 5u && info.frame_count == 3u);
    assert(decoded[0].tick == 10u && decoded[0].player_id == 0u);
    assert(decoded[0].axis_x == INT16_MIN && decoded[0].axis_y == INT16_MAX);
    assert(decoded[1].buttons == 0x20u && decoded[1].axis_x == 1234);
    assert(decoded[2].tick == 11u && decoded[2].sequence == 2u);

    count = 0u;
    assert(hyr_net_input_packet_decode(
        packet, required, 77u, untouched, 2u, &count, &info) == HYR_BUFFER_SMALL);
    assert(count == 3u && untouched[0].tick == 99u);
    assert(hyr_net_input_packet_decode(
        packet, required, 78u, decoded, 3u, &count, &info) == HYR_STALE);

    packet[HYR_NET_PACKET_HEADER_BYTES + 3u] ^= 0x01u;
    assert(hyr_net_input_packet_decode(
        packet, required, 77u, decoded, 3u, &count, &info) == HYR_INVALID);

    {
        HyrNetInputFrame unsorted[2] = {
            {11u, 1u, 0u, 0u, 0, 0},
            {10u, 2u, 1u, 0u, 0, 0}
        };
        assert(hyr_net_input_packet_encode(
            77u, 6u, unsorted, 2u, packet, sizeof(packet), &required) == HYR_INVALID);
    }
}

static void test_rollback_snapshots_and_network_input_timeline(void) {
    HyrWorld world;
    HyrHandle entity;
    HyrReport report;
    HyrRollbackEntry rollback_storage[4];
    HyrRollbackBuffer rollback;
    HyrNetInputFrame frame_storage[8];
    HyrInputTimeline timeline;
    HyrNetInputFrame frame;
    HyrNetInputFrame found;

    assert(hyr_world_init(&world, 504u, 60u) == HYR_OK);
    assert(hyr_entity_create(&world, &entity) == HYR_OK);
    assert(hyr_transform_set(&world, entity, (HyrTransform){
        0, 0, HYR_Q16_ONE, HYR_Q16_ONE
    }) == HYR_OK);
    assert(hyr_velocity_set(&world, entity, HYR_Q16_ONE, 0) == HYR_OK);
    assert(hyr_rollback_init(&rollback, rollback_storage, 4u, 504u) == HYR_OK);
    assert(hyr_rollback_capture(&rollback, &world) == HYR_OK);
    assert(hyr_advance(&world, UINT64_C(16666667), 2u, &report) == HYR_OK);
    assert(hyr_rollback_capture(&rollback, &world) == HYR_OK);
    assert(world.tick == 1u);
    assert(hyr_rollback_restore(&rollback, &world, 0u) == HYR_OK);
    assert(world.tick == 0u && world.entities[entity.index].transform.x == 0);
    assert(hyr_rollback_discard_after(&rollback, 0u) == HYR_OK);
    assert(hyr_rollback_restore(&rollback, &world, 1u) == HYR_STALE);

    assert(hyr_input_timeline_init(&timeline, frame_storage, 8u) == HYR_OK);
    frame = (HyrNetInputFrame){10u, 1u, 1u, 0x10u, 100, -100};
    assert(hyr_input_timeline_submit(&timeline, frame) == HYR_OK);
    frame = (HyrNetInputFrame){9u, 1u, 0u, 0x20u, 0, 0};
    assert(hyr_input_timeline_submit(&timeline, frame) == HYR_OK);
    assert(hyr_input_timeline_get(&timeline, 10u, 1u, &found) == HYR_OK);
    assert(found.buttons == 0x10u && found.sequence == 1u);
    {
        HyrNetInputFrame correction = {10u, 2u, 1u, 0x40u, -250, 250};
        assert(hyr_input_timeline_submit(&timeline, correction) == HYR_OK);
        assert(timeline.count == 2u);
        assert(hyr_input_timeline_get(&timeline, 10u, 1u, &found) == HYR_OK);
        assert(found.buttons == 0x40u && found.sequence == 2u);
        assert(hyr_input_timeline_submit(&timeline, frame) == HYR_STALE);
    }
    assert(hyr_input_timeline_discard_before(&timeline, 10u) == HYR_OK);
    assert(timeline.count == 1u && timeline.frames[0].tick == 10u);
    assert(timeline.frames[0].player_id == 1u &&
           timeline.frames[0].sequence == 2u &&
           timeline.frames[0].buttons == 0x40u);
}

static void test_audio_capacity_pan_and_saturation(void) {
    HyrAudioMixer mixer;
    const int16_t sample[] = {INT16_MAX};
    const HyrAudioClip clip = {sample, 1u, 48000u, 1u};
    HyrAudioVoiceHandle voices[HYR_AUDIO_MAX_VOICES];
    HyrAudioVoiceHandle untouched = {99u, 99u};
    int16_t output[2] = {0, 0};
    uint32_t index;

    assert(hyr_audio_mixer_init(&mixer, 48000u) == HYR_AUDIO_OK);
    for (index = 0u; index < HYR_AUDIO_MAX_VOICES; ++index) {
        assert(hyr_audio_play(
            &mixer, &clip, INT16_MAX, 0, 1u, &voices[index]) == HYR_AUDIO_OK);
        assert(voices[index].index == index);
    }
    assert(hyr_audio_play(
        &mixer, &clip, INT16_MAX, 0, 1u, &untouched) == HYR_AUDIO_CAPACITY);
    assert(untouched.index == 99u && untouched.generation == 99u);

    assert(hyr_audio_mix_i16(&mixer, output, 1u) == HYR_AUDIO_OK);
    assert(output[0] == INT16_MAX && output[1] == INT16_MAX);

    for (index = 0u; index < HYR_AUDIO_MAX_VOICES; ++index) {
        assert(hyr_audio_stop(&mixer, voices[index]) == HYR_AUDIO_OK);
    }
    assert(hyr_audio_stop(&mixer, voices[0]) == HYR_AUDIO_STALE);
    assert(hyr_audio_play(&mixer, &clip, -1, 0, 0u, &untouched) == HYR_AUDIO_INVALID);
    assert(hyr_audio_play(&mixer, &clip, INT16_MAX, INT16_MAX + 1, 0u, &untouched)
        == HYR_AUDIO_INVALID);

    HyrAudioVoiceHandle panned;
    assert(hyr_audio_play(&mixer, &clip, INT16_MAX, INT16_MIN, 1u, &panned)
        == HYR_AUDIO_OK);
    assert(hyr_audio_mix_i16(&mixer, output, 1u) == HYR_AUDIO_OK);
    assert(output[0] == INT16_MAX && output[1] == 0);
    assert(hyr_audio_voice_set_mix(&mixer, panned, INT16_MAX, INT16_MAX)
        == HYR_AUDIO_OK);
    assert(hyr_audio_mix_i16(&mixer, output, 1u) == HYR_AUDIO_OK);
    assert(output[0] == 0 && output[1] == INT16_MAX);
}

static void test_audio_rate_conversion_loop_and_stereo(void) {
    HyrAudioMixer mixer;
    const int16_t samples[] = {0, 32767};
    const HyrAudioClip clip = {samples, 2u, 24000u, 1u};
    HyrAudioVoiceHandle voice;
    int16_t output[8] = {0};

    assert(hyr_audio_mixer_init(&mixer, 48000u) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&mixer, &clip, INT16_MAX, 0, 1u, &voice) == HYR_AUDIO_OK);
    assert(hyr_audio_mix_i16(&mixer, output, 4u) == HYR_AUDIO_OK);
    assert(output[0] == 0 && output[1] == 0);
    assert(output[2] >= 16383 && output[2] <= 16384 && output[3] == output[2]);
    assert(output[4] == INT16_MAX && output[5] == INT16_MAX);
    assert(output[6] >= 16383 && output[6] <= 16384 && output[7] == output[6]);
}

static void test_audio_long_running_extreme_rate_loop_does_not_wrap(void) {
    HyrAudioMixer mixer;
    const int16_t samples[] = {1000, 2000, 3000, 4000, 5000, 6000, 7000};
    const HyrAudioClip clip = {samples, 7u, 192000u, 1u};
    HyrAudioVoiceHandle voice;
    int16_t output[25000u * 2u];
    size_t frame;

    assert(hyr_audio_mixer_init(&mixer, 1u) == HYR_AUDIO_OK);
    assert(hyr_audio_play(&mixer, &clip, INT16_MAX, 0, 1u, &voice) == HYR_AUDIO_OK);
    assert(hyr_audio_mix_i16(&mixer, output, 25000u) == HYR_AUDIO_OK);

    for (frame = 0u; frame < 25000u; ++frame) {
        const size_t source_index = (frame * 4u) % 7u;
        assert(output[frame * 2u] == samples[source_index]);
        assert(output[frame * 2u + 1u] == samples[source_index]);
    }
}

int main(void) {
    test_aabb_impulse_and_position_correction();
    test_physics_advance_solves_after_each_fixed_tick();
    test_static_body_is_not_integrated();
    test_audio_mixer_and_voice_generations();
    test_audio_capacity_pan_and_saturation();
    test_audio_rate_conversion_loop_and_stereo();
    test_audio_long_running_extreme_rate_loop_does_not_wrap();
    test_scene_save_load_and_editor_history();
    test_rollback_snapshots_and_network_input_timeline();
    test_network_packet_round_trip_and_rejection();
    test_world_hash_rejects_corrupt_descriptors();
    test_scene_save_rejects_output_aliasing_world();
    puts("HYR physics/audio/scene/rollback tests: PASS");
    return 0;
}
