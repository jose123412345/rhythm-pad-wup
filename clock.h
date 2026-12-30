// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef RHYTHM_CLOCK_H
#define RHYTHM_CLOCK_H
#include <stdint.h>
#define SECOND 1000000ULL
#define MAX_SECONDS 5999
typedef struct { uint32_t previous; uint64_t now; } Clock;
static inline uint64_t clock_update(Clock *c, uint32_t raw) {
    c->now += (uint32_t)(raw - c->previous);
    c->previous = raw;
    return c->now;
}
typedef struct { int preset, running, expired; uint64_t remaining, end; } Timer;
static inline void timer_reset(Timer *t) {
    t->remaining = (uint64_t)t->preset * SECOND;
    t->running = t->expired = 0;
}
static inline void timer_adjust(Timer *t, int delta) {
    if (t->running) return;
    int next = (int)((t->remaining + SECOND - 1) / SECOND) + delta;
    if (next < 1) next = 1;
    if (next > MAX_SECONDS) next = MAX_SECONDS;
    t->preset = next; timer_reset(t);
}
static inline int timer_tick(Timer *t, uint64_t now) {
    if (!t->running) return 0;
    if (now >= t->end) {
        t->remaining = 0; t->running = 0; t->expired = 1; return 1;
    }
    t->remaining = t->end - now; return 0;
}
static inline void timer_toggle(Timer *t, uint64_t now) {
    if (t->running) { timer_tick(t, now); t->running = 0; return; }
    if (!t->remaining) timer_reset(t);
    t->running = 1; t->expired = 0; t->end = now + t->remaining;
}
typedef struct { uint64_t elapsed, started; int running; } Stopwatch;
static inline uint64_t stopwatch_elapsed(const Stopwatch *s, uint64_t now) {
    return s->elapsed + (s->running ? now - s->started : 0);
}
static inline void stopwatch_toggle(Stopwatch *s, uint64_t now) {
    if(s->running) { s->elapsed = stopwatch_elapsed(s,now); s->running=0; }
    else { s->started=now; s->running=1; }
}
static inline void stopwatch_reset(Stopwatch *s) {
    s->elapsed=s->started=0; s->running=0;
}
typedef struct { int bpm, meter, playing, beat; uint64_t origin, next_index; } Metro;
static inline void metro_start(Metro *m, uint64_t now) {
    m->playing = 1; m->origin = now; m->next_index = 0; m->beat = -1;
}
static inline void metro_stop(Metro *m) { m->playing = 0; m->beat = -1; }
static inline void metro_toggle(Metro *m, uint64_t now) {
    if (m->playing) metro_stop(m); else metro_start(m, now);
}
static inline void metro_bpm(Metro *m, int value, uint64_t now) {
    if (value < 30) value = 30;
    if (value > 300) value = 300;
    if (value == m->bpm) return;
    m->bpm = value; if (m->playing) metro_start(m, now);
}
static inline int metro_tick(Metro *m, uint64_t now) {
    if (!m->playing || now < m->origin) return -1;
    // Compute beat from absolute time, not cumulative rounded intervals. Drop missed beats.
    uint64_t index = ((now - m->origin) * (uint64_t)m->bpm) / (60 * SECOND);
    if (index < m->next_index) return -1;
    m->next_index = index + 1; m->beat = (int)(index % (uint64_t)m->meter);
    return m->beat;
}
#endif
