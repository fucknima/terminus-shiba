#ifndef AKAMUGI_FILM_H
#define AKAMUGI_FILM_H

#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>

#define AKA_ATLAS_COLS 16
#define AKA_ATLAS_ROWS 10
#define AKA_ATLAS_CELLS 160
#define AKA_FILM_FPS 30
#define AKA_FILM_SLOTS 1800          /* 60 s */
#define AKA_FILM_DURATION 60.0

/* cell 基址（= tools/akamugi_cells.json） */
enum {
    AKA_CELL_WALK = 0,    AKA_WALK_CELLS = 27,
    AKA_CELL_TROT = 27,   AKA_TROT_CELLS = 18,
    AKA_CELL_RUN = 45,    AKA_RUN_CELLS = 22,
    AKA_CELL_JUMP = 67,   AKA_JUMP_CELLS = 12,
    AKA_CELL_SIT = 79,    AKA_SIT_CELLS = 8,
    AKA_CELL_STAND = 87,  AKA_STAND_CELLS = 4,
    AKA_CELL_SNIFF = 91,  AKA_SNIFF_CELLS = 8,
    AKA_CELL_SCRATCH = 99,AKA_SCRATCH_CELLS = 4,
    AKA_CELL_LOUNGE = 103,AKA_LOUNGE_CELLS = 8,
    AKA_CELL_DROWSY = 111,AKA_DROWSY_CELLS = 4,
    AKA_CELL_SLEEP = 115, AKA_SLEEP_CELLS = 4,
    AKA_CELL_SNACK = 119, AKA_SNACK_CELLS = 6,
    AKA_CELL_BOW = 125,   AKA_BOW_CELLS = 4,
    AKA_CELL_YAWN = 129,  AKA_YAWN_CELLS = 4,
    AKA_CELLS_USED = 133
};

typedef struct {
    uint16_t cell;   /* 0..159，图集格号 */
    uint8_t flip;    /* 0 = 原生朝向（面右），1 = 镜像（面左） */
    uint8_t event;   /* 保留，恒 0 */
    uint16_t pad;
    float x, y;      /* 容器中心，屏幕点，左上原点 */
} AkaFilmSlot;

typedef struct { int flips, hops, legs; } AkaFilmStats;   /* 可传 NULL */

/* ------------------------------------------------------------------ */
/* deterministic RNG (xorshift32, seed 0 remapped)                      */
/* ------------------------------------------------------------------ */

typedef struct { uint32_t s; } AkaRng;

static uint32_t aka_rng_next(AkaRng *r) {
    uint32_t x = r->s;
    if (x == 0u) x = 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    r->s = x;
    return x;
}

static double aka_rng_d(AkaRng *r) {
    return (double)(aka_rng_next(r) >> 8) * (1.0 / 16777216.0);
}

static int aka_rng_int(AkaRng *r, int n) {
    if (n <= 1) return 0;
    return (int)(aka_rng_next(r) % (uint32_t)n);
}

static double aka_clampd(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* ------------------------------------------------------------------ */
/* gaits and activities                                                */
/* ------------------------------------------------------------------ */

typedef struct {
    int base;
    int cells;
    int cycle;
    double stride;
} AkaGaitDef;

static const AkaGaitDef aka_gait_def[3] = {
    { AKA_CELL_WALK, AKA_WALK_CELLS, 27, 8.5  },
    { AKA_CELL_TROT, AKA_TROT_CELLS, 18, 10.0 },
    { AKA_CELL_RUN,  AKA_RUN_CELLS,  22, 24.0 }
};

enum {
    AKA_ACT_SIT = 0,
    AKA_ACT_SNIFF,
    AKA_ACT_SCRATCH,
    AKA_ACT_LOUNGE,
    AKA_ACT_DROWSY,
    AKA_ACT_SLEEP,
    AKA_ACT_BOW,
    AKA_ACT_YAWN,
    AKA_ACT_STAND,
    AKA_ACT_COUNT
};

typedef struct {
    int dur;
    int base;
    int cells;
    int hold;
    int weight;
} AkaActDef;

static const AkaActDef aka_act_def[AKA_ACT_COUNT] = {
    {  75, AKA_CELL_SIT,     AKA_SIT_CELLS,     3,  6 }, /* 0 sit */
    {  48, AKA_CELL_SNIFF,   AKA_SNIFF_CELLS,   3, 16 }, /* 1 sniff */
    {  36, AKA_CELL_SCRATCH, AKA_SCRATCH_CELLS, 3, 14 }, /* 2 scratch */
    {  96, AKA_CELL_LOUNGE,  AKA_LOUNGE_CELLS,  4,  5 }, /* 3 lounge */
    {  60, AKA_CELL_DROWSY,  AKA_DROWSY_CELLS,  5,  5 }, /* 4 drowsy */
    { 150, AKA_CELL_SLEEP,   AKA_SLEEP_CELLS,   6,  2 }, /* 5 sleep */
    {  36, AKA_CELL_BOW,     AKA_BOW_CELLS,     3, 14 }, /* 6 bow */
    {  36, AKA_CELL_YAWN,    AKA_YAWN_CELLS,    3,  6 }, /* 7 yawn */
    {  24, AKA_CELL_STAND,   AKA_STAND_CELLS,   4, 12 }  /* 8 stand */
};

static int aka_gait_for_len(double len) {
    if (len < 90.0) return 0;
    if (len <= 220.0) return 1;
    return 2;
}

/* ------------------------------------------------------------------ */
/* build state                                                         */
/* ------------------------------------------------------------------ */

typedef struct {
    AkaFilmSlot *slots;
    int n;
    double W, H;
    double cx, cy;
    int flip;
    int legs;
    int hops;
    AkaRng rng;
} AkaBuild;

static void aka_put(AkaBuild *b, int cell, double x, double y) {
    if (b->n < 0 || b->n >= AKA_FILM_SLOTS) return;
    AkaFilmSlot *s = &b->slots[b->n++];
    s->cell = (uint16_t)cell;
    s->flip = (uint8_t)(b->flip ? 1 : 0);
    s->event = 0;
    s->pad = 0;
    s->x = (float)x;
    s->y = (float)y;
}

/* ------------------------------------------------------------------ */
/* leg phase plan: frac 1.35 -> 1.0 (12 slots), cruise, 1.0 -> 1.35     */
/* ------------------------------------------------------------------ */

typedef struct {
    int full_ramps;
    int cruise;
    double residual;
    int slots;
} AkaLegPlan;

static void aka_ramp_fracs(double *acc, double *dec, int cycle) {
    int k;
    for (k = 1; k <= 12; k++) {
        double f = 1.35 - 0.35 * (double)k / 12.0;
        acc[k - 1] = 1.0 / ((double)cycle * f);
    }
    for (k = 1; k <= 12; k++) {
        double f = 1.0 + 0.35 * (double)k / 12.0;
        dec[k - 1] = 1.0 / ((double)cycle * f);
    }
}

static AkaLegPlan aka_plan_leg(double len, int gait) {
    AkaLegPlan p;
    const AkaGaitDef *g = &aka_gait_def[gait];
    double acc[12], dec[12];
    double P, pacc = 0.0, pdec = 0.0, rem, r;
    int i, m;
    memset(&p, 0, sizeof(p));
    P = len / g->stride;
    aka_ramp_fracs(acc, dec, g->cycle);
    for (i = 0; i < 12; i++) {
        pacc += acc[i];
        pdec += dec[i];
    }
    if (P >= pacc + pdec) {
        rem = P - pacc - pdec;
        m = (int)floor(rem * (double)g->cycle + 1e-9);
        if (m < 0) m = 0;
        r = rem - (double)m / (double)g->cycle;
        if (r < 1e-9) r = 0.0;
        p.full_ramps = 1;
        p.cruise = m;
        p.residual = r;
        p.slots = 12 + m + (r > 0.0 ? 1 : 0) + 12;
    } else {
        m = (int)floor(P * (double)g->cycle + 1e-9);
        if (m < 0) m = 0;
        r = P - (double)m / (double)g->cycle;
        if (r < 1e-9) r = 0.0;
        p.full_ramps = 0;
        p.cruise = m;
        p.residual = r;
        p.slots = m + (r > 0.0 ? 1 : 0);
        if (p.slots < 1 && len > 0.0) p.slots = 1;
    }
    return p;
}

static int aka_leg_slots_for(double len) {
    int gait;
    AkaLegPlan p;
    if (len < 0.02) return 0;
    gait = aka_gait_for_len(len);
    p = aka_plan_leg(len, gait);
    return p.slots;
}

static void aka_emit_step(AkaBuild *b, const AkaGaitDef *g,
                          double *phase, double ux, double uy,
                          double sx, double sy, double inc) {
    int ci = (int)floor((*phase) * (double)g->cells + 1e-9);
    double px, py;
    ci %= g->cells;
    if (ci < 0) ci += g->cells;
    *phase += inc;
    px = sx + ux * g->stride * (*phase);
    py = sy + uy * g->stride * (*phase);
    aka_put(b, g->base + ci, px, py);
}

static int aka_emit_turn_stand(AkaBuild *b, int newflip) {
    int k;
    for (k = 0; k < 6; k++) {
        int cell = AKA_CELL_STAND + ((k / 4) % AKA_STAND_CELLS);
        aka_put(b, cell, b->cx, b->cy);
    }
    b->flip = newflip ? 1 : 0;
    return 1;
}

static int aka_emit_leg(AkaBuild *b, double tx, double ty, int countLeg) {
    double dx = tx - b->cx, dy = ty - b->cy;
    double len = sqrt(dx * dx + dy * dy);
    double ux, uy, sx, sy, phase = 0.0;
    int wantFlip, gait, startN, i;
    const AkaGaitDef *g;
    AkaLegPlan plan;
    double acc[12], dec[12];

    if (len < 0.02) {
        b->cx = tx;
        b->cy = ty;
        if (countLeg) b->legs++;
        return 1;
    }
    wantFlip = (dx < 0.0) ? 1 : 0;
    if (b->flip != wantFlip) {
        aka_emit_turn_stand(b, wantFlip);
    }
    gait = aka_gait_for_len(len);
    g = &aka_gait_def[gait];
    plan = aka_plan_leg(len, gait);
    aka_ramp_fracs(acc, dec, g->cycle);
    ux = dx / len;
    uy = dy / len;
    sx = b->cx;
    sy = b->cy;
    startN = b->n;

    if (plan.full_ramps) {
        for (i = 0; i < 12; i++) aka_emit_step(b, g, &phase, ux, uy, sx, sy, acc[i]);
        for (i = 0; i < plan.cruise; i++) aka_emit_step(b, g, &phase, ux, uy, sx, sy, 1.0 / (double)g->cycle);
        if (plan.residual > 0.0) aka_emit_step(b, g, &phase, ux, uy, sx, sy, plan.residual);
        for (i = 0; i < 12; i++) aka_emit_step(b, g, &phase, ux, uy, sx, sy, dec[i]);
    } else {
        for (i = 0; i < plan.cruise; i++) aka_emit_step(b, g, &phase, ux, uy, sx, sy, 1.0 / (double)g->cycle);
        if (plan.residual > 0.0) aka_emit_step(b, g, &phase, ux, uy, sx, sy, plan.residual);
        if (b->n == startN) aka_emit_step(b, g, &phase, ux, uy, sx, sy, len / g->stride);
    }
    if (b->n > startN) {
        b->slots[b->n - 1].x = (float)tx;
        b->slots[b->n - 1].y = (float)ty;
    }
    b->cx = tx;
    b->cy = ty;
    if (countLeg) b->legs++;
    return 1;
}

static void aka_emit_jump(AkaBuild *b) {
    double baseY = b->cy;
    int k;
    for (k = 0; k < 36; k++) {
        int cell = AKA_CELL_JUMP + ((k / 3) % AKA_JUMP_CELLS);
        double y = baseY;
        if (k >= 9 && k <= 29) {
            double t = (double)(k - 9) / 30.0;
            double T = 0.7;
            double lift = 0.5 * 900.0 * t * (T - t);
            y = baseY - lift;
        }
        aka_put(b, cell, b->cx, y);
    }
    b->hops++;
}

static void aka_emit_activity(AkaBuild *b, int act) {
    const AkaActDef *a = &aka_act_def[act];
    int k;
    for (k = 0; k < a->dur; k++) {
        int cell = a->base + ((k / a->hold) % a->cells);
        aka_put(b, cell, b->cx, b->cy);
    }
}

/* ------------------------------------------------------------------ */
/* zigzag route planner                                                */
/* ------------------------------------------------------------------ */

typedef struct { double x, y; } AkaPt;
typedef struct { AkaPt p[5]; int n; } AkaRoute; /* p[0] + up to 4 segments */

static int aka_route_plan(AkaPt from, AkaPt to, double W, double H, AkaRoute *out) {
    AkaPt p = from;
    int n = 0, lastSide = 0, guard;
    double xmin = 36.0, xmax = W - 36.0, ymin = 36.0, ymax = H - 36.0;
    out->p[0] = from;
    out->n = 0;
    for (guard = 0; guard < 6; guard++) {
        double dx = to.x - p.x, dy = to.y - p.y;
        double adx = fabs(dx), ady = fabs(dy);
        if (adx < 1e-4 && ady < 1e-4) { out->n = n; return n; }
        if (adx > 1e-4 && ady <= 0.5 * adx + 1e-6) {
            out->p[n + 1] = to;
            n++;
            out->n = n;
            return n;
        }
        if (n >= 3) { out->n = n; return -1; } /* would need a 5th segment */
        {
            double availL = p.x - xmin, availR = xmax - p.x;
            int side;
            double avail, delta, cap, len;
            AkaPt wp;
            if (availL < 0.0) availL = 0.0;
            if (availR < 0.0) availR = 0.0;
            if (lastSide == 0) side = (availR >= availL) ? 1 : -1;
            else {
                side = -lastSide;
                if ((side > 0 ? availR : availL) < 8.0) side = -side;
            }
            avail = (side > 0) ? availR : availL;
            delta = ady;
            cap = 0.45 * avail;
            if (delta > cap) delta = cap;
            len = 2.2360679775 * delta;
            if (len > 220.0) {
                double cap2 = (avail - 30.0) / 2.0;
                if (cap2 < delta) delta = cap2;
                if (delta < 0.0) delta = 0.0;
            }
            if (delta < 0.25) { out->n = n; return -1; }
            wp.x = p.x + (double)side * 2.0 * delta;
            wp.y = p.y + (dy > 0.0 ? 1.0 : -1.0) * delta;
            wp.x = aka_clampd(wp.x, xmin, xmax);
            wp.y = aka_clampd(wp.y, ymin, ymax);
            out->p[n + 1] = wp;
            n++;
            p = wp;
            lastSide = side;
        }
    }
    out->n = n;
    return -1;
}

static double aka_route_len(const AkaRoute *r) {
    double len = 0.0;
    int i;
    for (i = 0; i < r->n; i++) {
        double dx = r->p[i + 1].x - r->p[i].x;
        double dy = r->p[i + 1].y - r->p[i].y;
        len += sqrt(dx * dx + dy * dy);
    }
    return len;
}

/* conservative return estimate required by the contract: len/0.28 + 12/seg */
static double aka_return_est(const AkaRoute *r) {
    return aka_route_len(r) / 0.28 + 12.0 * (double)r->n;
}

/* exact slots for a route including turn stands and the final flip-to-0 */
static int aka_route_actual_slots(const AkaRoute *r, int startFlip) {
    int total = 0, flip = startFlip ? 1 : 0, i;
    for (i = 0; i < r->n; i++) {
        double dx = r->p[i + 1].x - r->p[i].x;
        double dy = r->p[i + 1].y - r->p[i].y;
        double len = sqrt(dx * dx + dy * dy);
        int want = (dx < 0.0) ? 1 : 0;
        if (flip != want) {
            total += 6;
            flip = want;
        }
        total += aka_leg_slots_for(len);
    }
    if (flip != 0) total += 6;
    return total;
}

/* ------------------------------------------------------------------ */
/* target selection                                                    */
/* ------------------------------------------------------------------ */

typedef struct {
    double W, H;
    double ymin, ymax;
    int bag[12];
    int bagPos;
    int bagInit;
    AkaPt recent[2];
    int recentCount;
    AkaPt home;
} AkaPlanCtx;

static void aka_shuffle_bag(AkaPlanCtx *c, AkaRng *rng) {
    int i;
    for (i = 0; i < 12; i++) c->bag[i] = i;
    for (i = 11; i > 0; i--) {
        int j = aka_rng_int(rng, i + 1);
        int t = c->bag[i];
        c->bag[i] = c->bag[j];
        c->bag[j] = t;
    }
    c->bagPos = 0;
    c->bagInit = 1;
}

#define AKA_MIN_ACT_SLOTS 36
#define AKA_MIN_TRIP_SLOTS 248
#define AKA_SAFETY_SLOTS 12
#define AKA_DEADLINE_SLOT 1776

static int aka_candidate_check(AkaPlanCtx *c, AkaPt cur, AkaPt cand,
                               int curFlip, int curSlot, int futureMandatory,
                               int firstTrip, int optionalTrip, int useAvoid,
                               double *outRetEst, int *outOutSlots) {
    double dx, dy, adx, ady, dist, retEst;
    int i, outSlots, turn, outFlip;
    AkaRoute rr;
    double retActual, need;

    if (cand.x < 36.25 || cand.x > c->W - 36.25) return 0;
    if (cand.y < c->ymin - 1e-9 || cand.y > c->ymax + 1e-9) return 0;
    if (cand.y < 36.25 || cand.y > c->H - 36.25) return 0;
    dx = cand.x - cur.x;
    dy = cand.y - cur.y;
    adx = fabs(dx);
    ady = fabs(dy);
    if (adx < 1e-3) return 0;
    if (ady > 0.5 * adx + 1e-9) return 0;
    dist = sqrt(dx * dx + dy * dy);
    if (dist < 60.2 || dist > 259.8) return 0;
    if (useAvoid) {
        for (i = 0; i < c->recentCount && i < 2; i++) {
            double rdx = cand.x - c->recent[i].x;
            double rdy = cand.y - c->recent[i].y;
            if (sqrt(rdx * rdx + rdy * rdy) < 48.0) return 0;
        }
    }
    if (dist > 220.0) {
        if (dx > 0.0 && cand.x > c->W - 66.0) return 0;
        if (dx < 0.0 && cand.x < 66.0) return 0;
    }
    if (aka_route_plan(cand, c->home, c->W, c->H, &rr) < 1) return 0;
    retEst = aka_return_est(&rr);
    outFlip = (dx < 0.0) ? 1 : 0;
    turn = (curFlip != outFlip) ? 6 : 0;
    outSlots = turn + aka_leg_slots_for(dist);
    retActual = (double)aka_route_actual_slots(&rr, outFlip);
    if (optionalTrip) {
        need = (double)outSlots + (firstTrip ? 36.0 : 0.0)
             + (double)AKA_MIN_ACT_SLOTS + retEst + 6.0
             + (double)futureMandatory * (double)AKA_MIN_TRIP_SLOTS
             + (double)AKA_SAFETY_SLOTS;
    } else {
        need = (double)outSlots + (firstTrip ? 36.0 : 0.0)
             + (double)AKA_MIN_ACT_SLOTS + retActual
             + (double)futureMandatory * (double)AKA_MIN_TRIP_SLOTS
             + (double)AKA_SAFETY_SLOTS;
    }
    if ((double)curSlot + need > (double)AKA_DEADLINE_SLOT) return 0;
    if (outRetEst) *outRetEst = retEst;
    if (outOutSlots) *outOutSlots = outSlots;
    return 1;
}

static int aka_pick_target_strict(AkaPlanCtx *c, AkaRng *rng, AkaPt cur,
                                  int curFlip, int curSlot, int futureMandatory,
                                  int firstTrip, int optionalTrip, AkaPt *out) {
    int attempt;
    double zw = (c->W - 73.0) / 3.0;
    double zh = (c->ymax - c->ymin) / 4.0;
    if (zw < 1.0) zw = 1.0;
    if (zh < 1.0) zh = 1.0;
    if (!c->bagInit) aka_shuffle_bag(c, rng);
    for (attempt = 0; attempt < 40; attempt++) {
        int z, col, row;
        double bx, by;
        AkaPt cand;
        if (c->bagPos >= 12) aka_shuffle_bag(c, rng);
        z = c->bag[c->bagPos++];
        col = z % 3;
        row = z / 3;
        bx = 36.5 + (double)col * zw;
        by = c->ymin + (double)row * zh;
        cand.x = bx + aka_rng_d(rng) * zw;
        cand.y = by + (zh > 1.0 ? aka_rng_d(rng) * zh : 0.0);
        cand.x = aka_clampd(cand.x, 36.5, c->W - 36.5);
        cand.y = aka_clampd(cand.y, c->ymin, c->ymax);
        if (aka_candidate_check(c, cur, cand, curFlip, curSlot,
                                futureMandatory, firstTrip, optionalTrip,
                                1, NULL, NULL)) {
            *out = cand;
            return 1;
        }
    }
    /* horizontal fallback */
    {
        double cy = aka_clampd(cur.y, c->ymin, c->ymax);
        double toward = (c->home.x >= cur.x) ? 1.0 : -1.0;
        double dirs[2];
        static const double dists[8] = { 60.5, 80.0, 100.0, 140.0, 180.0, 220.0, 60.0, 240.0 };
        int di, dd;
        dirs[0] = toward;
        dirs[1] = -toward;
        for (di = 0; di < 2; di++) {
            double dsign = dirs[di];
            for (dd = 0; dd < 8; dd++) {
                AkaPt cand;
                cand.x = cur.x + dsign * dists[dd];
                cand.y = cy;
                cand.x = aka_clampd(cand.x, 36.5, c->W - 36.5);
                if (aka_candidate_check(c, cur, cand, curFlip, curSlot,
                                        futureMandatory, firstTrip, optionalTrip,
                                        1, NULL, NULL)) {
                    *out = cand;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* exhaustive search for mandatory trips when the strict picker cannot find one */
static int aka_pick_target_relaxed(AkaPlanCtx *c, AkaPt cur, int curFlip,
                                   int curSlot, int futureMandatory,
                                   int firstTrip, AkaPt *out) {
    double ys[3];
    int pass, yi;
    double xmin = 36.5, xmax = c->W - 36.5;
    double bestScore = 1e30;
    int found = 0;
    AkaPt best;
    ys[0] = aka_clampd(cur.y, c->ymin, c->ymax);
    ys[1] = aka_clampd(c->home.y, c->ymin, c->ymax);
    ys[2] = 0.5 * (ys[0] + ys[1]);
    for (pass = 0; pass < 2 && !found; pass++) {
        int useAvoid = (pass == 0) ? 1 : 0;
        for (yi = 0; yi < 3; yi++) {
            double yy = ys[yi];
            double extra[10];
            int ne = 0, ei;
            extra[ne++] = cur.x + 60.5;
            extra[ne++] = cur.x - 60.5;
            extra[ne++] = c->home.x + 60.5;
            extra[ne++] = c->home.x - 60.5;
            extra[ne++] = c->home.x + 100.0;
            extra[ne++] = c->home.x - 100.0;
            extra[ne++] = cur.x + 100.0;
            extra[ne++] = cur.x - 100.0;
            for (ei = 0; ei <= 64 + ne; ei++) {
                double xx;
                AkaPt cand;
                double retEst = 0.0;
                int outSlots = 0;
                if (ei < 65) {
                    xx = xmin + (xmax - xmin) * (double)ei / 64.0;
                } else {
                    xx = extra[ei - 65];
                }
                if (xx < xmin || xx > xmax) continue;
                cand.x = xx;
                cand.y = yy;
                if (!aka_candidate_check(c, cur, cand, curFlip, curSlot,
                                         futureMandatory, firstTrip, 0,
                                         useAvoid, &retEst, &outSlots)) continue;
                {
                    double score = retEst + (double)outSlots;
                    if (score < bestScore) {
                        bestScore = score;
                        best = cand;
                        found = 1;
                    }
                }
            }
        }
    }
    if (found) {
        *out = best;
        return 1;
    }
    return 0;
}

static int aka_pick_activity(AkaBuild *b, AkaPlanCtx *ctx, AkaPt cur,
                             int lastAct, int allowLounge, int futureMandatory) {
    int w[AKA_ACT_COUNT];
    int total = 0, i, r, a;
    int retActual = 4000;
    AkaRoute rr;
    int segs = aka_route_plan(cur, ctx->home, ctx->W, ctx->H, &rr);
    if (segs >= 0) retActual = aka_route_actual_slots(&rr, b->flip);

    for (i = 0; i < AKA_ACT_COUNT; i++) {
        int ok = 1;
        if (i == lastAct) ok = 0;
        if (i == AKA_ACT_LOUNGE && !allowLounge) ok = 0;
        if (ok) {
            double need = (double)aka_act_def[i].dur + (double)retActual
                        + (double)futureMandatory * (double)AKA_MIN_TRIP_SLOTS
                        + (double)AKA_SAFETY_SLOTS;
            if ((double)b->n + need > (double)AKA_DEADLINE_SLOT) ok = 0;
        }
        w[i] = ok ? aka_act_def[i].weight : 0;
        total += w[i];
    }
    if (total <= 0) {
        int best = -1;
        for (i = 0; i < AKA_ACT_COUNT; i++) {
            if (i == lastAct) continue;
            if (i == AKA_ACT_LOUNGE && !allowLounge) continue;
            if (best < 0 || aka_act_def[i].dur < aka_act_def[best].dur) best = i;
        }
        if (best < 0) best = AKA_ACT_SCRATCH;
        return best;
    }
    r = aka_rng_int(&b->rng, total);
    for (a = 0; a < AKA_ACT_COUNT; a++) {
        if (w[a] <= 0) continue;
        if (r < w[a]) return a;
        r -= w[a];
    }
    return AKA_ACT_SCRATCH;
}

/* ------------------------------------------------------------------ */
/* roam planners                                                       */
/* ------------------------------------------------------------------ */

static int aka_roam_normal(AkaBuild *b, AkaPlanCtx *ctx,
                           double Sx, double Sy, int dir,
                           double W, double H, int desired) {
    int j, i, lastAct = AKA_ACT_YAWN, tripsDone = 0;

    (void)Sx; (void)Sy; (void)dir; (void)W; (void)H;
    for (j = 0; j < desired && j < 5; j++) {
        int futureMandatory = (j + 1 < 3) ? (3 - (j + 1)) : 0;
        int optionalTrip = (j >= 3) ? 1 : 0;
        int firstTrip = (j == 0) ? 1 : 0;
        AkaPt cur, target;
        AkaRoute rt;

        cur.x = b->cx; cur.y = b->cy;
        if (!aka_pick_target_strict(ctx, &b->rng, cur, b->flip, b->n,
                                    futureMandatory, firstTrip, optionalTrip,
                                    &target)) {
            if (optionalTrip) break;
            if (!aka_pick_target_relaxed(ctx, cur, b->flip, b->n,
                                         futureMandatory, firstTrip, &target)) {
                return 0;
            }
        }
        if (aka_route_plan(cur, target, W, H, &rt) < 1) return 0;
        for (i = 0; i < rt.n; i++) {
            aka_emit_leg(b, rt.p[i + 1].x, rt.p[i + 1].y, 1);
            if (b->n >= AKA_FILM_SLOTS) return 0;
        }

        if (j == 0) {
            aka_emit_jump(b);
        } else if (b->hops < 2) {
            if (aka_rng_int(&b->rng, 3) == 0) {
                AkaRoute rr;
                int retActual = 4000;
                if (aka_route_plan(target, ctx->home, W, H, &rr) >= 0)
                    retActual = aka_route_actual_slots(&rr, b->flip);
                {
                    double need = 36.0 + (double)AKA_MIN_ACT_SLOTS
                                + (double)retActual
                                + (double)futureMandatory * (double)AKA_MIN_TRIP_SLOTS
                                + (double)AKA_SAFETY_SLOTS;
                    if ((double)b->n + need <= (double)AKA_DEADLINE_SLOT)
                        aka_emit_jump(b);
                }
            }
        }
        if (b->n >= AKA_FILM_SLOTS) return 0;

        {
            int allowLounge = (j < 2) ? 1 : 0;
            int act = aka_pick_activity(b, ctx, target, lastAct,
                                        allowLounge, futureMandatory);
            aka_emit_activity(b, act);
            lastAct = act;
        }
        if (b->n > AKA_DEADLINE_SLOT) return 0;

        ctx->recent[1] = ctx->recent[0];
        ctx->recent[0] = target;
        if (ctx->recentCount < 2) ctx->recentCount++;
        tripsDone++;
    }
    if (tripsDone < 3) return 0;

    {
        AkaPt cur;
        AkaRoute rr;
        int segs;
        cur.x = b->cx; cur.y = b->cy;
        segs = aka_route_plan(cur, ctx->home, W, H, &rr);
        if (segs < 0) return 0;
        for (i = 0; i < segs; i++) {
            aka_emit_leg(b, rr.p[i + 1].x, rr.p[i + 1].y, 1);
            if (b->n >= AKA_FILM_SLOTS) return 0;
        }
        b->cx = ctx->home.x;
        b->cy = ctx->home.y;
        if (b->flip != 0) aka_emit_turn_stand(b, 0);
        if (b->n > AKA_DEADLINE_SLOT) return 0;
    }
    return 1;
}

/* guaranteed simple roam: 3 horizontal legs (trot/walk/walk) + jump + return */
static void aka_roam_simple(AkaBuild *b, double homex, double homey,
                            double Sx, double Sy, double W,
                            double ymin, double ymax, int dir) {
    static const double offs[3] = { 100.5, 60.5, 60.5 };
    static const int acts[3] = { AKA_ACT_STAND, AKA_ACT_BOW, AKA_ACT_SCRATCH };
    double ty = homey;
    double hx;
    int k;

    if (ty < ymin) ty = ymin;
    if (ty > ymax) ty = ymax;
    hx = (homex >= Sx) ? 1.0 : -1.0;

    b->n = 541;
    b->cx = Sx;
    b->cy = Sy;
    b->flip = (dir < 0) ? 1 : 0;
    b->legs = 0;
    b->hops = 0;

    for (k = 0; k < 3; k++) {
        double tx = b->cx + hx * offs[k];
        double alt;
        if (tx < 36.5 || tx > W - 36.5) {
            alt = b->cx - hx * offs[k];
            if (alt >= 36.5 && alt <= W - 36.5) tx = alt;
            else tx = ((b->cx - 36.5) > ((W - 36.5) - b->cx)) ? 36.5 : (W - 36.5);
        }
        if (fabs(tx - b->cx) < 0.5) {
            tx = ((b->cx - 36.5) > ((W - 36.5) - b->cx)) ? 36.5 : (W - 36.5);
        }
        aka_emit_leg(b, tx, ty, 1);
        if (k == 0) aka_emit_jump(b);
        aka_emit_activity(b, acts[k]);
    }
    aka_emit_leg(b, homex, homey, 1);
    b->cx = homex;
    b->cy = homey;
    if (b->flip != 0) aka_emit_turn_stand(b, 0);
}

/* ------------------------------------------------------------------ */
/* main builder                                                        */
/* ------------------------------------------------------------------ */

int AkamugiFilmBuild(uint32_t seed, float width, float height,
                     AkaFilmSlot *slots, AkaFilmStats *stats) {
    AkaBuild b;
    AkaPlanCtx ctx;
    double W = (double)width, H = (double)height;
    double hxlo, hxhi, lo2, hi2, homex, homey;
    double span = 96.0, Sx, Sy;
    int dir, i, desired;
    double ymin, ymax;
    int ok;

    if (stats) { stats->flips = 0; stats->hops = 0; stats->legs = 0; }
    if (!slots || !(W >= 160.0) || !(H >= 160.0)) return 0;

    memset(&b, 0, sizeof(b));
    b.slots = slots;
    b.W = W;
    b.H = H;
    b.rng.s = seed;
    memset(&ctx, 0, sizeof(ctx));

    /* ---- home, dir, S ---- */
    hxlo = 0.42 * W;
    hxhi = 0.58 * W;
    if (W >= 324.0) {
        lo2 = hxlo > 162.0 ? hxlo : 162.0;
        hi2 = hxhi < (W - 162.0) ? hxhi : (W - 162.0);
        homex = lo2 + aka_rng_d(&b.rng) * (hi2 - lo2);
        homey = 0.48 * H + aka_rng_d(&b.rng) * (0.16 * H);
        dir = (aka_rng_next(&b.rng) & 1u) ? 1 : -1;
        /* keep the fixed run >=30 pt from the walkable bound it runs toward */
        if (dir > 0 && homex > W - 162.0) dir = -1;
        else if (dir < 0 && homex < 162.0) dir = 1;
    } else if (W >= 280.0) {
        double rlo, rhi;
        dir = (aka_rng_next(&b.rng) & 1u) ? 1 : -1;
        homey = 0.48 * H + aka_rng_d(&b.rng) * (0.16 * H);
        if (dir > 0) {
            rlo = hxlo;
            rhi = hxhi < (W - 162.0) ? hxhi : (W - 162.0);
        } else {
            rlo = hxlo > 162.0 ? hxlo : 162.0;
            rhi = hxhi;
        }
        homex = rlo + aka_rng_d(&b.rng) * (rhi - rlo);
    } else {
        homex = hxlo + aka_rng_d(&b.rng) * (hxhi - hxlo);
        homey = 0.48 * H + aka_rng_d(&b.rng) * (0.16 * H);
        dir = (aka_rng_next(&b.rng) & 1u) ? 1 : -1;
    }
    Sx = homex + (double)dir * span;
    if (Sx < 36.0 || Sx > W - 36.0) {
        dir = -dir;
        Sx = homex + (double)dir * span;
    }
    if (Sx < 36.0 || Sx > W - 36.0) {
        double roomR = (W - 36.0) - homex;
        double roomL = homex - 36.0;
        dir = (roomR >= roomL) ? 1 : -1;
        span = (dir > 0) ? roomR : roomL;
        if (span > 96.0) span = 96.0;
        if (span > 0.5) span -= 0.5;
        if (span < 0.0) span = 0.0;
        Sx = homex + (double)dir * span;
    }
    Sy = homey;

    /* ---- fixed story slots 0..540 ---- */
    b.cx = homex; b.cy = homey; b.flip = 0;
    for (i = 0; i <= 89; i++) {
        int cell = AKA_CELL_LOUNGE + ((i / 4) % AKA_LOUNGE_CELLS);
        aka_put(&b, cell, homex, homey);
    }
    b.flip = (dir < 0) ? 1 : 0;
    for (i = 90; i <= 177; i++) {
        double x = homex + (double)dir * span * (double)(i - 90 + 1) / 88.0;
        int cell = AKA_CELL_RUN + ((i - 90) % AKA_RUN_CELLS);
        aka_put(&b, cell, x, Sy);
    }
    b.cx = Sx; b.cy = Sy;
    for (i = 178; i <= 252; i++) {
        int cell = AKA_CELL_SIT + (((i - 178) / 3) % AKA_SIT_CELLS);
        aka_put(&b, cell, Sx, Sy);
    }
    for (i = 253; i <= 324; i++) {
        int cell = AKA_CELL_SNACK + (((i - 253) / 4) % AKA_SNACK_CELLS);
        aka_put(&b, cell, Sx, Sy);
    }
    for (i = 325; i <= 384; i++) {
        int cell = AKA_CELL_DROWSY + (((i - 325) / 5) % AKA_DROWSY_CELLS);
        aka_put(&b, cell, Sx, Sy);
    }
    for (i = 385; i <= 504; i++) {
        int cell = AKA_CELL_SLEEP + (((i - 385) / 6) % AKA_SLEEP_CELLS);
        aka_put(&b, cell, Sx, Sy);
    }
    for (i = 505; i <= 540; i++) {
        int cell = AKA_CELL_YAWN + (((i - 505) / 3) % AKA_YAWN_CELLS);
        aka_put(&b, cell, Sx, Sy);
    }
    if (b.n != 541) return 0;

    /* ---- roam ---- */
    ymin = 0.30 * H;
    if (ymin < 92.0) ymin = 92.0;
    ymax = 0.70 * H;
    if (ymax > H - 36.0) ymax = H - 36.0;
    if (ymax < ymin) ymax = ymin;

    ctx.W = W; ctx.H = H; ctx.ymin = ymin; ctx.ymax = ymax;
    ctx.home.x = homex; ctx.home.y = homey;
    aka_shuffle_bag(&ctx, &b.rng);
    desired = 3 + aka_rng_int(&b.rng, 3); /* 3..5 */

    ok = aka_roam_normal(&b, &ctx, Sx, Sy, dir, W, H, desired);
    if (!ok || b.n > AKA_DEADLINE_SLOT) {
        aka_roam_simple(&b, homex, homey, Sx, Sy, W, ymin, ymax, dir);
    }

    /* ---- tail lounge; slot 1799 lands on lounge[0] ---- */
    b.cx = homex;
    b.cy = homey;
    b.flip = 0;
    {
        int sTail = b.n;
        int L, off, k;
        if (sTail > AKA_FILM_SLOTS) sTail = AKA_FILM_SLOTS;
        if (sTail >= AKA_FILM_SLOTS) {
            /* extreme fallback: overwrite the final slot so the seam stays valid */
            b.n = AKA_FILM_SLOTS - 1;
            sTail = b.n;
        }
        L = AKA_FILM_SLOTS - sTail;
        off = (3 - ((L - 1) % 32) + 32) % 32;
        for (k = 0; k < L; k++) {
            int cell = AKA_CELL_LOUNGE + (((k + off) / 4) % AKA_LOUNGE_CELLS);
            aka_put(&b, cell, homex, homey);
        }
    }

    /* ---- stats ---- */
    {
        int flips = 0, hops = 0;
        for (i = 1; i < AKA_FILM_SLOTS; i++) {
            if (slots[i].flip != slots[i - 1].flip) flips++;
        }
        for (i = 0; i < AKA_FILM_SLOTS; i++) {
            int cj = (slots[i].cell >= AKA_CELL_JUMP &&
                      slots[i].cell < AKA_CELL_JUMP + AKA_JUMP_CELLS);
            int pj = (i > 0 && slots[i - 1].cell >= AKA_CELL_JUMP &&
                      slots[i - 1].cell < AKA_CELL_JUMP + AKA_JUMP_CELLS);
            if (cj && !pj) hops++;
        }
        if (stats) {
            stats->flips = flips;
            stats->hops = hops;
            stats->legs = b.legs;
        }
    }
    return 1;
}

#endif /* AKAMUGI_FILM_H */
