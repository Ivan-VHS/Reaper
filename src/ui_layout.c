#include "reaper/ui_layout.h"

#include <math.h>

static int finite_in_range(double value, double minimum, double maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static double smaller(double first, double second) {
    return first < second ? first : second;
}

int reaper_ui_flex_plan(
    const ReaperUiFlexItem *items,
    size_t item_count,
    double available_extent,
    double gap,
    ReaperUiFlexSlot *slots,
    int *overflow
) {
    double sizes[REAPER_UI_FLEX_MAX_ITEMS];
    double minimum_total = 0.0;
    double preferred_total = 0.0;
    double gap_total;
    double item_extent;
    double remaining;
    double cursor = 0.0;
    size_t index;
    size_t pass;
    int result_overflow;

    if (items == NULL || slots == NULL || overflow == NULL ||
        item_count == 0u || item_count > REAPER_UI_FLEX_MAX_ITEMS ||
        !finite_in_range(available_extent, 0.0, REAPER_UI_FLEX_MAX_EXTENT) ||
        !finite_in_range(gap, 0.0, 256.0)) {
        return 0;
    }

    gap_total = gap * (double)(item_count - 1u);
    if (!isfinite(gap_total)) return 0;
    item_extent = available_extent > gap_total ? available_extent - gap_total : 0.0;

    for (index = 0u; index < item_count; ++index) {
        const ReaperUiFlexItem *item = &items[index];
        if (!finite_in_range(item->minimum, 0.0, REAPER_UI_FLEX_MAX_EXTENT) ||
            !finite_in_range(item->preferred, 0.0, REAPER_UI_FLEX_MAX_EXTENT) ||
            !finite_in_range(item->maximum, 0.0, REAPER_UI_FLEX_MAX_EXTENT) ||
            !finite_in_range(item->grow, 0.0, 10000.0) ||
            !finite_in_range(item->shrink, 0.0, 10000.0) ||
            item->minimum > item->preferred || item->preferred > item->maximum) {
            return 0;
        }
        sizes[index] = item->preferred;
        minimum_total += item->minimum;
        preferred_total += item->preferred;
        if (!isfinite(minimum_total) || !isfinite(preferred_total)) return 0;
    }

    if (preferred_total < item_extent) {
        remaining = item_extent - preferred_total;
        for (pass = 0u; pass < item_count && remaining > 0.000001; ++pass) {
            double total_weight = 0.0;
            double distributed = 0.0;
            for (index = 0u; index < item_count; ++index) {
                if (sizes[index] + 0.000001 < items[index].maximum && items[index].grow > 0.0) {
                    total_weight += items[index].grow;
                }
            }
            if (total_weight <= 0.0 || !isfinite(total_weight)) break;
            for (index = 0u; index < item_count; ++index) {
                double room;
                double share;
                double addition;
                if (items[index].grow <= 0.0) continue;
                room = items[index].maximum - sizes[index];
                if (room <= 0.000001) continue;
                share = remaining * (items[index].grow / total_weight);
                addition = smaller(room, share);
                sizes[index] += addition;
                distributed += addition;
            }
            if (distributed <= 0.000001 || !isfinite(distributed)) break;
            remaining -= distributed;
        }
    } else if (preferred_total > item_extent) {
        remaining = preferred_total - item_extent;
        for (pass = 0u; pass < item_count && remaining > 0.000001; ++pass) {
            double total_weight = 0.0;
            double distributed = 0.0;
            for (index = 0u; index < item_count; ++index) {
                const double capacity = sizes[index] - items[index].minimum;
                if (capacity > 0.000001 && items[index].shrink > 0.0) {
                    total_weight += capacity * items[index].shrink;
                }
            }
            if (total_weight <= 0.0 || !isfinite(total_weight)) break;
            for (index = 0u; index < item_count; ++index) {
                const double capacity = sizes[index] - items[index].minimum;
                double weight;
                double share;
                double reduction;
                if (capacity <= 0.000001 || items[index].shrink <= 0.0) continue;
                weight = capacity * items[index].shrink;
                share = remaining * (weight / total_weight);
                reduction = smaller(capacity, share);
                sizes[index] -= reduction;
                distributed += reduction;
            }
            if (distributed <= 0.000001 || !isfinite(distributed)) break;
            remaining -= distributed;
        }
    }

    for (index = 0u; index < item_count; ++index) {
        if (!isfinite(sizes[index]) || sizes[index] < 0.0) return 0;
    }

    cursor = 0.0;
    for (index = 0u; index < item_count; ++index) {
        cursor += sizes[index];
        if (!isfinite(cursor)) return 0;
        if (index + 1u < item_count) {
            cursor += gap;
            if (!isfinite(cursor)) return 0;
        }
    }
    result_overflow = cursor > available_extent + 0.000001 ||
        minimum_total + gap_total > available_extent + 0.000001;

    cursor = 0.0;
    for (index = 0u; index < item_count; ++index) {
        slots[index].position = cursor;
        slots[index].size = sizes[index];
        cursor += sizes[index] + (index + 1u < item_count ? gap : 0.0);
    }
    *overflow = result_overflow;
    return 1;
}
