// #511: drive the replay flag load with the M71 state sequence and a missing completion.
#include <assert.h>
#include "../../runtime/hle/framepace.c"

static int recoveries;
void rt_logf(const char *fmt, ...) { (void)fmt; recoveries++; }

static uint32_t controller[2][0x57a4 / 4];

static uint32_t step(unsigned owner, unsigned state, unsigned flags, float seconds) {
    uint32_t *v = controller[owner];
    float update[] = {0, 1.0f / 30, seconds, seconds * 30};
    v[0x579c / 4] = state;
    v[0x57a0 / 4] = flags;
    uint32_t result = xcde_vision_replay_flags((uintptr_t)v, (uintptr_t)update);
    assert(v[0x579c / 4] == state && v[0x57a0 / 4] == result);
    return result;
}

int main(void) {
    const unsigned pending = 0x383e, done = 0x383c;
    for (int fps = 30; fps <= 120; fps *= 2) {
        float dt = 1.0f / fps;
        // The real completion at about 1.6 s must win, including on controller reuse.
        assert(step(0, 3, 0x383f, dt) == 0x383f);
        for (int i = 0; i < fps * 2; i++) assert(step(0, 4, pending, dt) == pending);
        assert(step(0, 4, done, dt) == done);
        int before = recoveries;
        for (int i = 0; i < fps * 8 - 1; i++) assert(step(0, 4, pending, dt) == pending);
        assert(step(0, 4, pending, 0) == pending);
        assert(step(0, 4, pending, 12) == pending);
        assert(step(0, 4, pending, dt) == (done | (1u << 18)));
        assert(recoveries == before + 1);
        assert(step(0, 6, done, dt) == done);
    }

    // Another controller, a different state, a pending transition or cancellation
    // must not inherit time from a previous wait.
    for (int i = 0; i < 31; i++) assert(step(0, 4, pending, 0.25f) == pending);
    assert(step(1, 4, pending, 0.25f) == pending);
    assert(step(0, 4, pending, 0.25f) == pending);
    for (int i = 0; i < 60; i++) {
        assert(step(0, 3, pending, 0.25f) == pending);
        assert(step(0, 4, pending | 1, 0.25f) == (pending | 1));
        assert(step(0, 4, pending | (1u << 18), 0.25f) == (pending | (1u << 18)));
    }
    assert(recoveries == 3);
    return 0;
}
