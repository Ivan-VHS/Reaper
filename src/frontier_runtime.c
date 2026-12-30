#include "reaper/frontier.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

#define REAPER_FRONTIER_SPLITMIX_INCREMENT UINT64_C(0x9E3779B97F4A7C15)
#define REAPER_FRONTIER_SPLITMIX_MULTIPLIER_1 UINT64_C(0xBF58476D1CE4E5B9)
#define REAPER_FRONTIER_SPLITMIX_MULTIPLIER_2 UINT64_C(0x94D049BB133111EB)

static int valid_resource(ReaperFrontierResource resource)
{
    return (unsigned int)resource < REAPER_FRONTIER_RESOURCE_COUNT;
}

static int generation_can_advance(uint64_t generation)
{
    return generation != 0u && generation < UINT64_MAX;
}

ReaperFrontierStatus reaper_frontier_ledger_init(ReaperFrontierLedger *ledger)
{
    if (ledger == NULL) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }

    memset(ledger, 0, sizeof(*ledger));
    ledger->generation = 1u;
    return REAPER_FRONTIER_OK;
}

int reaper_frontier_ledger_valid(const ReaperFrontierLedger *ledger)
{
    return ledger != NULL && ledger->generation != 0u;
}

ReaperFrontierStatus reaper_frontier_ledger_credit(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
)
{
    if (!reaper_frontier_ledger_valid(ledger)) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }
    if (!valid_resource(resource) || amount == 0u) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }
    if (!generation_can_advance(ledger->generation) ||
        ledger->available[resource] > UINT64_MAX - amount) {
        return REAPER_FRONTIER_OVERFLOW;
    }

    ledger->available[resource] += amount;
    ledger->generation += 1u;
    return REAPER_FRONTIER_OK;
}

ReaperFrontierStatus reaper_frontier_ledger_reserve(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
)
{
    if (!reaper_frontier_ledger_valid(ledger)) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }
    if (!valid_resource(resource) || amount == 0u) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }
    if (ledger->available[resource] < amount) {
        return REAPER_FRONTIER_INSUFFICIENT_RESOURCE;
    }
    if (!generation_can_advance(ledger->generation) ||
        ledger->reserved[resource] > UINT64_MAX - amount) {
        return REAPER_FRONTIER_OVERFLOW;
    }

    ledger->available[resource] -= amount;
    ledger->reserved[resource] += amount;
    ledger->generation += 1u;
    return REAPER_FRONTIER_OK;
}

ReaperFrontierStatus reaper_frontier_ledger_commit(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
)
{
    if (!reaper_frontier_ledger_valid(ledger)) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }
    if (!valid_resource(resource) || amount == 0u) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }
    if (ledger->reserved[resource] < amount) {
        return REAPER_FRONTIER_INSUFFICIENT_RESOURCE;
    }
    if (!generation_can_advance(ledger->generation) ||
        ledger->consumed[resource] > UINT64_MAX - amount) {
        return REAPER_FRONTIER_OVERFLOW;
    }

    ledger->reserved[resource] -= amount;
    ledger->consumed[resource] += amount;
    ledger->generation += 1u;
    return REAPER_FRONTIER_OK;
}

ReaperFrontierStatus reaper_frontier_ledger_release(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
)
{
    if (!reaper_frontier_ledger_valid(ledger)) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }
    if (!valid_resource(resource) || amount == 0u) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }
    if (ledger->reserved[resource] < amount) {
        return REAPER_FRONTIER_INSUFFICIENT_RESOURCE;
    }
    if (!generation_can_advance(ledger->generation) ||
        ledger->available[resource] > UINT64_MAX - amount) {
        return REAPER_FRONTIER_OVERFLOW;
    }

    ledger->reserved[resource] -= amount;
    ledger->available[resource] += amount;
    ledger->generation += 1u;
    return REAPER_FRONTIER_OK;
}

static uint64_t splitmix64_next(ReaperFrontierRng *rng)
{
    uint64_t value;

    rng->state += REAPER_FRONTIER_SPLITMIX_INCREMENT;
    value = rng->state;
    value = (value ^ (value >> 30u)) * REAPER_FRONTIER_SPLITMIX_MULTIPLIER_1;
    value = (value ^ (value >> 27u)) * REAPER_FRONTIER_SPLITMIX_MULTIPLIER_2;
    rng->draws += 1u;
    return value ^ (value >> 31u);
}

ReaperFrontierStatus reaper_frontier_rng_seed(
    ReaperFrontierRng *rng,
    uint64_t seed
)
{
    if (rng == NULL) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }

    rng->state = seed;
    rng->draws = 0u;
    return REAPER_FRONTIER_OK;
}

ReaperFrontierStatus reaper_frontier_rng_bounded(
    ReaperFrontierRng *rng,
    uint32_t exclusive_bound,
    uint32_t *value
)
{
    ReaperFrontierRng candidate;
    uint64_t threshold;

    if (rng == NULL || value == NULL) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }
    if (exclusive_bound == 0u) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }
    if (rng->draws > UINT64_MAX - REAPER_FRONTIER_RANDOM_RETRY_LIMIT) {
        return REAPER_FRONTIER_OVERFLOW;
    }

    candidate = *rng;
    threshold = (UINT64_C(0) - (uint64_t)exclusive_bound) %
                (uint64_t)exclusive_bound;

    for (uint32_t attempt = 0u;
         attempt < REAPER_FRONTIER_RANDOM_RETRY_LIMIT;
         ++attempt) {
        const uint64_t sample = splitmix64_next(&candidate);
        if (sample >= threshold) {
            const uint32_t result = (uint32_t)(sample % exclusive_bound);
            *rng = candidate;
            *value = result;
            return REAPER_FRONTIER_OK;
        }
    }

    return REAPER_FRONTIER_RETRY_LIMIT;
}

ReaperFrontierStatus reaper_frontier_rng_roll(
    ReaperFrontierRng *rng,
    uint32_t faces,
    uint32_t *value
)
{
    uint32_t result = 0u;
    ReaperFrontierStatus status;

    if (faces < 2u || faces > REAPER_FRONTIER_MAX_DIE_FACES) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }

    status = reaper_frontier_rng_bounded(rng, faces, &result);
    if (status != REAPER_FRONTIER_OK) {
        return status;
    }

    *value = result + 1u;
    return REAPER_FRONTIER_OK;
}

int reaper_frontier_meters_valid(const ReaperFrontierMeters *meters)
{
    if (meters == NULL) {
        return 0;
    }

    for (size_t index = 0u; index < REAPER_FRONTIER_METER_COUNT; ++index) {
        if (meters->meters[index] > REAPER_FRONTIER_METER_MAX) {
            return 0;
        }
    }
    return 1;
}

int reaper_frontier_forcing_valid(const ReaperFrontierForcing *forcing)
{
    if (forcing == NULL) {
        return 0;
    }

    for (size_t index = 0u; index < REAPER_FRONTIER_METER_COUNT; ++index) {
        if (forcing->drain_per_tick[index] > REAPER_FRONTIER_METER_MAX ||
            forcing->recovery_per_tick[index] > REAPER_FRONTIER_METER_MAX) {
            return 0;
        }
    }
    return 1;
}

ReaperFrontierStatus reaper_frontier_advance(
    const ReaperFrontierMeters *before,
    const ReaperFrontierForcing *forcing,
    uint32_t elapsed_ticks,
    ReaperFrontierMeters *after
)
{
    ReaperFrontierMeters next;

    if (before == NULL || forcing == NULL || after == NULL) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }
    if (!reaper_frontier_meters_valid(before) ||
        !reaper_frontier_forcing_valid(forcing) ||
        elapsed_ticks == 0u ||
        elapsed_ticks > REAPER_FRONTIER_MAX_STEP_TICKS) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }
    if (before->tick > UINT64_MAX - (uint64_t)elapsed_ticks) {
        return REAPER_FRONTIER_OVERFLOW;
    }

    next = *before;
    next.tick += (uint64_t)elapsed_ticks;

    for (size_t index = 0u; index < REAPER_FRONTIER_METER_COUNT; ++index) {
        const uint32_t drain =
            (uint32_t)forcing->drain_per_tick[index] * elapsed_ticks;
        const uint32_t recovery =
            (uint32_t)forcing->recovery_per_tick[index] * elapsed_ticks;
        uint32_t current = before->meters[index];

        current = drain >= current ? 0u : current - drain;
        current = recovery >= REAPER_FRONTIER_METER_MAX - current
            ? REAPER_FRONTIER_METER_MAX
            : current + recovery;
        next.meters[index] = (uint16_t)current;
    }

    *after = next;
    return REAPER_FRONTIER_OK;
}

ReaperFrontierStatus reaper_frontier_perception_score(
    const ReaperFrontierPerception *perception,
    uint16_t *score_permille
)
{
    uint32_t score;

    if (perception == NULL || score_permille == NULL) {
        return REAPER_FRONTIER_INVALID_ARGUMENT;
    }

    if (perception->light_permille > REAPER_FRONTIER_METER_MAX ||
        perception->clarity_permille > REAPER_FRONTIER_METER_MAX ||
        perception->distance_permille > REAPER_FRONTIER_METER_MAX ||
        perception->motion_permille > REAPER_FRONTIER_METER_MAX ||
        perception->occlusion_permille > REAPER_FRONTIER_METER_MAX) {
        return REAPER_FRONTIER_OUT_OF_RANGE;
    }

    score =
        (uint32_t)perception->light_permille * 250u +
        (uint32_t)perception->clarity_permille * 200u +
        (uint32_t)perception->distance_permille * 200u +
        (uint32_t)perception->motion_permille * 150u +
        (uint32_t)(REAPER_FRONTIER_METER_MAX -
                   perception->occlusion_permille) * 200u;

    *score_permille = (uint16_t)(score / REAPER_FRONTIER_METER_MAX);
    return REAPER_FRONTIER_OK;
}

int reaper_frontier_archetype_valid(ReaperFrontierArchetype archetype)
{
    return (unsigned int)archetype < (unsigned int)REAPER_FRONTIER_ARCHETYPE_COUNT;
}
