// [XCDE] Cheat settings published to the guest hooks (ported from Monado II, MIT; LINUX-120/129).
#include "../cheats_options.h"
#include "../platform.h"
#include "cheats_math.h"
#include "achievements.h"
#include <pthread.h>
#include <stdatomic.h>

static pthread_mutex_t request_lock = PTHREAD_MUTEX_INITIALIZER;
static _Atomic int enemy_health_percent = 100;
static _Atomic bool auto_loot_enemy_drops = false;
static _Atomic bool suppress_loot_notifications = false;
static _Atomic bool overflow_inventory_stash = false;
static XcdeCheats request = {.percent = {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}};
_Static_assert(XCDE_CHEAT_COUNT == 14, "list every multiplier's 1x default above and in xcde_cheats_publish");

void xcde_cheats_publish(const Settings *settings) {
    XcdeCheats next = {.percent = {100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100}};
    if (settings) {
#define COPY(kind, name) next.enabled[kind] = settings->cheat_##name; \
    next.percent[kind] = xcde_cheat_percent_bound(settings->cheat_##name##_percent, xcde_cheats_minimum_percent(kind));
        COPY(XCDE_CHEAT_DAMAGE_DEALT, damage_dealt)
        COPY(XCDE_CHEAT_DAMAGE_RECEIVED, damage_received)
        COPY(XCDE_CHEAT_EXP, exp)
        COPY(XCDE_CHEAT_AP, ap)
        COPY(XCDE_CHEAT_SP, sp)
        COPY(XCDE_CHEAT_GOLD, gold)
        COPY(XCDE_CHEAT_ENEMY_HEALTH, enemy_health)
        COPY(XCDE_CHEAT_QUEST_MATERIAL_DROPS, quest_material_drops)
        COPY(XCDE_CHEAT_PARTY_AFFINITY, party_affinity)
        COPY(XCDE_CHEAT_COLLECTIBLES, collectibles)  // [XCDE] GH-392
        COPY(XCDE_CHEAT_MATERIALS, materials)
        COPY(XCDE_CHEAT_COLLECT_RANGE, collect_range)
        COPY(XCDE_CHEAT_AFFINITY_COINS, affinity_coins)
        COPY(XCDE_CHEAT_ARTS_COINS, arts_coins)
#undef COPY
        next.no_fall_damage = settings->cheat_no_fall_damage;
        next.high_jump = settings->cheat_high_jump;  // [XCDE] T276
        next.auto_loot_enemy_drops = settings->auto_loot_enemy_drops;  // [XCDE] GH-368
        next.suppress_loot_notifications = settings->suppress_loot_notifications;  // [XCDE] GH-368
        next.overflow_inventory_stash = settings->overflow_inventory_stash;  // [XCDE] GH-379
        next.chest_tier = settings->cheat_chest_tier >= 0 && settings->cheat_chest_tier < XCDE_CHEST_TIER_COUNT
            ? settings->cheat_chest_tier : XCDE_CHEST_TIER_NATIVE;  // [XCDE] GH-392
    }
    // Hold only for the copy: reward callbacks can yield or re-enter guest hooks.
    pthread_mutex_lock(&request_lock);
    request = next;
    atomic_store_explicit(&enemy_health_percent,
        xcde_cheats_effective_percent(&next, XCDE_CHEAT_ENEMY_HEALTH), memory_order_release);
    atomic_store_explicit(&auto_loot_enemy_drops, next.auto_loot_enemy_drops, memory_order_release);
    atomic_store_explicit(&suppress_loot_notifications, next.suppress_loot_notifications, memory_order_release);
    atomic_store_explicit(&overflow_inventory_stash, next.overflow_inventory_stash, memory_order_release);
    pthread_mutex_unlock(&request_lock);
    xcde_achievements_cheats(xcde_cheats_any_active(&next));  // [XCDE] Recomp Achievements: cheats make unlocks Casual
}

int xcde_cheats_enemy_health_percent(void) {
    return atomic_load_explicit(&enemy_health_percent, memory_order_acquire);
}

bool xcde_auto_loot_enabled(void) {
    return atomic_load_explicit(&auto_loot_enemy_drops, memory_order_acquire);
}

bool xcde_suppress_loot_popup_enabled(void) {
    return atomic_load_explicit(&suppress_loot_notifications, memory_order_acquire);
}

bool xcde_overflow_stash_enabled(void) {
    return atomic_load_explicit(&overflow_inventory_stash, memory_order_acquire);
}

XcdeCheats xcde_cheats_snapshot(void) {
    pthread_mutex_lock(&request_lock);
    XcdeCheats result = request;
    pthread_mutex_unlock(&request_lock);
    return result;
}

uint32_t xcde_cheats_party_affinity(uint32_t delta) {
    if (!delta || delta > INT32_MAX) return delta;  // leave zero and losses alone
    const XcdeCheats options = xcde_cheats_snapshot();
    const int percent = xcde_cheats_effective_percent(&options, XCDE_CHEAT_PARTY_AFFINITY);
    if (percent == 100) return delta;
    // Limit the gain before the native signed add. The guest still clamps the total to 5000.
    const uint32_t scaled = (uint32_t)xcde_cheat_scale(delta, percent, 5000);
    if (scaled != delta && getenv("XCDE_CHEAT_TRACE"))
        rt_logf("[cheats] party affinity gain %u -> %u\n", delta, scaled);
    return scaled;
}

// [XCDE] GH-392: value-only helpers for the reward hooks in games/xcde/patches.py. Native caps stay in the guest code
// after each one; these only bound a single gain so the native 32-bit adds cannot wrap.
static int gain_percent(int kind) {
    const XcdeCheats options = xcde_cheats_snapshot();
    return xcde_cheats_effective_percent(&options, kind);
}

static uint32_t scaled_gain(int kind, uint32_t gain, uint32_t cap, const char *what) {
    if (!gain || gain > INT32_MAX) return gain;  // zero and losses stay native
    const int percent = gain_percent(kind);
    if (percent == 100) return gain;
    uint32_t scaled = (uint32_t)xcde_cheat_scale(gain, percent, cap);
    if (scaled < gain) scaled = gain;  // a cap below the native gain never lowers it
    if (scaled != gain && getenv("XCDE_CHEAT_TRACE")) rt_logf("[cheats] %s %u -> %u\n", what, gain, scaled);
    return scaled;
}

uint32_t xcde_cheats_collectibles(void) {
    return scaled_gain(XCDE_CHEAT_COLLECTIBLES, 1, 99, "collection point items");
}

uint32_t xcde_cheats_material_count(uint32_t count) {
    // The native code passes the stack after its own + 1 (1..98: the store that reaches 99 skips the first slot's
    // hook). Re-apply the + 1 scaled, at least once, never past the 99 stack cap.
    count &= 0xffff;
    if (!count || count > 99) return count;
    const uint32_t gain = scaled_gain(XCDE_CHEAT_MATERIALS, 1, 99, "enemy material");
    const uint32_t total = count - 1 + gain;
    return total > 99 ? 99 : total;
}

uint32_t xcde_cheats_collect_radius_sq(uint32_t bits) {
    const int percent = gain_percent(XCDE_CHEAT_COLLECT_RANGE);
    float radius_sq;
    memcpy(&radius_sq, &bits, sizeof radius_sq);
    if (percent == 100 || !(radius_sq > 0.0f && radius_sq < 1.0e6f)) return bits;
    const float scale = (float)percent / 100.0f;
    radius_sq *= scale * scale;
    memcpy(&bits, &radius_sq, sizeof bits);
    return bits;
}

uint32_t xcde_cheats_affinity_coins(uint32_t gain) {
    return scaled_gain(XCDE_CHEAT_AFFINITY_COINS, gain, 999, "affinity coins");
}

uint32_t xcde_cheats_arts_coins(uint32_t gain) {
    return scaled_gain(XCDE_CHEAT_ARTS_COINS, gain, 99, "arts coins");
}

uint32_t xcde_cheats_chest_tier(uint32_t rank) {
    if (rank < 1 || rank > 3) return rank;  // no chest (0) stays none
    const XcdeCheats options = xcde_cheats_snapshot();
    const uint32_t forced = options.chest_tier == XCDE_CHEST_TIER_SILVER ? 2 : options.chest_tier == XCDE_CHEST_TIER_GOLD ? 3 : rank;
    if (forced != rank && getenv("XCDE_CHEAT_TRACE")) rt_logf("[cheats] enemy chest tier %u -> %u\n", rank, forced);
    return forced;
}
