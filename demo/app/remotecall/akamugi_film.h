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
#define AKA_FILM_SLOTS 2700         /* 90 s */
#define AKA_FILM_DURATION 90.0

/* cell 基址（= tools/akamugi_cells.json，v7.2 布局：106 格） */
enum {
    AKA_CELL_WALK = 0,    AKA_WALK_CELLS = 16,
    AKA_CELL_TROT = 16,   AKA_TROT_CELLS = 12,
    AKA_CELL_RUN = 28,    AKA_RUN_CELLS = 12,
    AKA_CELL_JUMP = 40,   AKA_JUMP_CELLS = 12,
    AKA_CELL_SIT = 52,    AKA_SIT_CELLS = 8,
    AKA_CELL_STAND = 60,  AKA_STAND_CELLS = 4,
    AKA_CELL_SNIFF = 64,  AKA_SNIFF_CELLS = 8,
    AKA_CELL_SCRATCH = 72,AKA_SCRATCH_CELLS = 4,
    AKA_CELL_LOUNGE = 76, AKA_LOUNGE_CELLS = 8,
    AKA_CELL_DROWSY = 84, AKA_DROWSY_CELLS = 4,
    AKA_CELL_SLEEP = 88,  AKA_SLEEP_CELLS = 4,
    AKA_CELL_SNACK = 92,  AKA_SNACK_CELLS = 6,
    AKA_CELL_BOW = 98,    AKA_BOW_CELLS = 4,
    AKA_CELL_YAWN = 102,  AKA_YAWN_CELLS = 4,
    AKA_CELLS_USED = 106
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

static int aka_pop4(int v) {
    int c = 0;
    if (v & 1) c++;
    if (v & 2) c++;
    if (v & 4) c++;
    if (v & 8) c++;
    return c;
}

/* ------------------------------------------------------------------ */
/* cell groups (mirror of tools/akamugi_check.c)                        */
/* ------------------------------------------------------------------ */

enum {
    AKA_GRP_WALK = 0, AKA_GRP_TROT, AKA_GRP_RUN, AKA_GRP_JUMP,
    AKA_GRP_SIT, AKA_GRP_STAND, AKA_GRP_SNIFF, AKA_GRP_SCRATCH,
    AKA_GRP_LOUNGE, AKA_GRP_DROWSY, AKA_GRP_SLEEP, AKA_GRP_SNACK,
    AKA_GRP_BOW, AKA_GRP_YAWN, AKA_GRP_COUNT
};

typedef struct { int base, cells; } AkaGrpDef;

static const AkaGrpDef aka_grp_def[AKA_GRP_COUNT] = {
    { AKA_CELL_WALK,    AKA_WALK_CELLS    },
    { AKA_CELL_TROT,    AKA_TROT_CELLS    },
    { AKA_CELL_RUN,     AKA_RUN_CELLS     },
    { AKA_CELL_JUMP,    AKA_JUMP_CELLS    },
    { AKA_CELL_SIT,     AKA_SIT_CELLS     },
    { AKA_CELL_STAND,   AKA_STAND_CELLS   },
    { AKA_CELL_SNIFF,   AKA_SNIFF_CELLS   },
    { AKA_CELL_SCRATCH, AKA_SCRATCH_CELLS },
    { AKA_CELL_LOUNGE,  AKA_LOUNGE_CELLS  },
    { AKA_CELL_DROWSY,  AKA_DROWSY_CELLS  },
    { AKA_CELL_SLEEP,   AKA_SLEEP_CELLS   },
    { AKA_CELL_SNACK,   AKA_SNACK_CELLS   },
    { AKA_CELL_BOW,     AKA_BOW_CELLS     },
    { AKA_CELL_YAWN,    AKA_YAWN_CELLS    }
};

static int aka_cell_group(int cell) {
    int g;
    if (cell < 0 || cell >= AKA_CELLS_USED) return -1;
    for (g = 0; g < AKA_GRP_COUNT; g++) {
        if (cell >= aka_grp_def[g].base &&
            cell < aka_grp_def[g].base + aka_grp_def[g].cells) return g;
    }
    return -1;
}

static int aka_grp_is_gait(int g) { return g >= AKA_GRP_WALK && g <= AKA_GRP_RUN; }
static int aka_grp_is_moving(int g) { return g >= AKA_GRP_WALK && g <= AKA_GRP_JUMP; }
static int aka_grp_is_activity(int g) {
    return (g == AKA_GRP_SIT) ||
           (g >= AKA_GRP_SNIFF && g <= AKA_GRP_YAWN);
}

/* ------------------------------------------------------------------ */
/* gaits, activity blocks                                              */
/* ------------------------------------------------------------------ */

typedef struct {
    int base;
    int cells;
    int cycle;
    double stride;
} AkaGaitDef;

/* v7.2：cycle = 各步态格数（hold 1），stride 12/14/16 pt
 * 名义速度 = stride * 30 / cycle = 22.5 / 35 / 40 pt/s */
static const AkaGaitDef aka_gait_def[3] = {
    { AKA_CELL_WALK, AKA_WALK_CELLS, 16, 12.0 },
    { AKA_CELL_TROT, AKA_TROT_CELLS, 12, 14.0 },
    { AKA_CELL_RUN,  AKA_RUN_CELLS,  12, 16.0 }
};

enum {
    AKA_BLK_SIT = 0,
    AKA_BLK_SNIFF,
    AKA_BLK_SCRATCH,
    AKA_BLK_LOUNGE,
    AKA_BLK_SNACK,
    AKA_BLK_BOW,
    AKA_BLK_SLEEP,
    AKA_BLK_COUNT
};

static const int aka_blk_dur[AKA_BLK_COUNT] = { 75, 60, 42, 90, 72, 36, 171 };
static const int aka_blk_weight[AKA_BLK_COUNT] = { 6, 10, 9, 5, 4, 8, 3 };

static int aka_gait_for_len(double len) {
    if (len < 150.0) return 0;
    if (len <= 320.0) return 1;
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
    int bridge;      /* 全局 stand 桥相位计数器（每槽 +1） */
    AkaRng rng;
} AkaBuild;

typedef struct { double x, y; } AkaPt;

static void aka_put(AkaBuild *b, int cell, double x, double y) {
    if (b->n < 0 || b->n >= AKA_FILM_SLOTS) return;
    {
        AkaFilmSlot *s = &b->slots[b->n++];
        s->cell = (uint16_t)cell;
        s->flip = (uint8_t)(b->flip ? 1 : 0);
        s->event = 0;
        s->pad = 0;
        s->x = (float)x;
        s->y = (float)y;
    }
}

static void aka_emit_stand(AkaBuild *b, int n) {
    int k;
    for (k = 0; k < n; k++) {
        int cell = AKA_CELL_STAND + ((b->bridge / 4) % AKA_STAND_CELLS);
        aka_put(b, cell, b->cx, b->cy);
        b->bridge++;
    }
}

static int aka_dir_flip_for_dx(double dx, int curFlip) {
    if (dx < -6.0) return 1;
    if (dx > 6.0) return 0;
    return curFlip ? 1 : 0;
}

static void aka_apply_turn(AkaBuild *b, int newFlip) {
    if (b->flip != newFlip) {
        b->flip = newFlip ? 1 : 0;
        aka_emit_stand(b, 6);
    }
}

/* ------------------------------------------------------------------ */
/* leg plan: ramps 1.35 -> 1.0 (12 slots), cruise, 1.0 -> 1.35 (12)    */
/* ------------------------------------------------------------------ */

typedef struct {
    int full;        /* full ramps available */
    int cruise;      /* cruise slots (excluding jump slots) */
    double residual; /* residual phase increment (0 if none) */
    int jumpOn;
    int slots;       /* total slots incl jump */
} AkaLegPlan;

static void aka_ramp_inc(double *acc, double *dec, int cycle) {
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

static AkaLegPlan aka_plan_leg(double len, int gait, int withJump) {
    const AkaGaitDef *g = &aka_gait_def[gait];
    AkaLegPlan p;
    double acc[12], dec[12];
    double pacc = 0.0, pdec = 0.0;
    double P = len / g->stride;
    double pj = withJump ? (36.0 / (double)g->cycle) : 0.0;
    double Pc = P - pj;
    int i, m;
    double r;

    memset(&p, 0, sizeof(p));
    aka_ramp_inc(acc, dec, g->cycle);
    for (i = 0; i < 12; i++) {
        pacc += acc[i];
        pdec += dec[i];
    }
    if (Pc >= pacc + pdec) {
        double rem = Pc - pacc - pdec;
        m = (int)floor(rem * (double)g->cycle + 1e-9);
        if (m < 0) m = 0;
        r = rem - (double)m / (double)g->cycle;
        if (r < 1e-9) r = 0.0;
        p.full = 1;
        p.cruise = m;
        p.residual = r;
        p.jumpOn = withJump ? 1 : 0;
        p.slots = 12 + m + (r > 0.0 ? 1 : 0) + (withJump ? 36 : 0) + 12;
    } else {
        m = (int)floor(P * (double)g->cycle + 1e-9);
        if (m < 0) m = 0;
        r = P - (double)m / (double)g->cycle;
        if (r < 1e-9) r = 0.0;
        p.full = 0;
        p.cruise = m;
        p.residual = r;
        p.jumpOn = 0;
        p.slots = m + (r > 0.0 ? 1 : 0);
        if (p.slots < 1 && len > 0.0) p.slots = 1;
    }
    return p;
}

static int aka_jump_window_ok(double sx, double sy, double ux, double uy,
                              int gait, const AkaLegPlan *p) {
    const AkaGaitDef *g = &aka_gait_def[gait];
    double acc[12], dec[12];
    double pacc = 0.0;
    double pre, ph0, ph1, y0, y1, miny;
    int i;
    (void)sx; (void)ux;
    if (!p->full || !p->jumpOn) return 0;
    if (p->slots < 90) return 0;
    aka_ramp_inc(acc, dec, g->cycle);
    for (i = 0; i < 12; i++) pacc += acc[i];
    pre = (double)(p->cruise / 2);
    ph0 = pacc + (pre + 1.0) / (double)g->cycle;
    ph1 = pacc + (pre + 36.0) / (double)g->cycle;
    y0 = sy + uy * g->stride * ph0;
    y1 = sy + uy * g->stride * ph1;
    miny = (y0 < y1) ? y0 : y1;
    if (miny < 92.2) return 0;
    return 1;
}

static void aka_put_step(AkaBuild *b, const AkaGaitDef *g, double *phase,
                         double inc, double ux, double uy,
                         double sx, double sy) {
    int ci = (int)floor((*phase) * (double)g->cells + 1e-9);
    double px, py;
    ci %= g->cells;
    if (ci < 0) ci += g->cells;
    *phase += inc;
    px = sx + ux * g->stride * (*phase);
    py = sy + uy * g->stride * (*phase);
    aka_put(b, g->base + ci, px, py);
}

/* emits one straight leg; returns 1 if a jump was actually inserted */
static int aka_emit_leg(AkaBuild *b, double tx, double ty,
                        int countLeg, int wantJump) {
    double dx = tx - b->cx, dy = ty - b->cy;
    double len = sqrt(dx * dx + dy * dy);
    double ux, uy, sx, sy, phase = 0.0;
    int gait, jump = 0, startN, i;
    const AkaGaitDef *g;
    AkaLegPlan plan;
    double acc[12], dec[12];

    if (len < 0.02) {
        b->cx = tx; b->cy = ty;
        if (countLeg) b->legs++;
        return 0;
    }
    aka_apply_turn(b, aka_dir_flip_for_dx(dx, b->flip));
    gait = aka_gait_for_len(len);
    g = &aka_gait_def[gait];
    ux = dx / len; uy = dy / len;
    sx = b->cx; sy = b->cy;
    if (wantJump) {
        AkaLegPlan pj = aka_plan_leg(len, gait, 1);
        if (aka_jump_window_ok(sx, sy, ux, uy, gait, &pj)) jump = 1;
    }
    plan = aka_plan_leg(len, gait, jump);
    aka_ramp_inc(acc, dec, g->cycle);
    startN = b->n;

    if (plan.full) {
        int pre = jump ? (plan.cruise / 2) : 0;
        int post = plan.cruise - pre;
        for (i = 0; i < 12; i++)
            aka_put_step(b, g, &phase, acc[i], ux, uy, sx, sy);
        for (i = 0; i < pre; i++)
            aka_put_step(b, g, &phase, 1.0 / (double)g->cycle, ux, uy, sx, sy);
        if (jump) {
            int k;
            for (k = 0; k < 36; k++) {
                double inc = 1.0 / (double)g->cycle;
                double px, py, by, lift = 0.0;
                int cell = AKA_CELL_JUMP + ((k / 3) % AKA_JUMP_CELLS);
                phase += inc;
                px = sx + ux * g->stride * phase;
                by = sy + uy * g->stride * phase;
                py = by;
                if (k >= 9 && k <= 29) {
                    double t = (double)(k - 9) / 30.0;
                    double T = 0.7;
                    lift = 0.5 * 900.0 * t * (T - t);
                    py = by - lift;
                }
                aka_put(b, cell, px, py);
            }
        }
        for (i = 0; i < post; i++)
            aka_put_step(b, g, &phase, 1.0 / (double)g->cycle, ux, uy, sx, sy);
        if (plan.residual > 0.0)
            aka_put_step(b, g, &phase, plan.residual, ux, uy, sx, sy);
        for (i = 0; i < 12; i++)
            aka_put_step(b, g, &phase, dec[i], ux, uy, sx, sy);
    } else {
        for (i = 0; i < plan.cruise; i++)
            aka_put_step(b, g, &phase, 1.0 / (double)g->cycle, ux, uy, sx, sy);
        if (plan.residual > 0.0)
            aka_put_step(b, g, &phase, plan.residual, ux, uy, sx, sy);
        if (b->n == startN)
            aka_put_step(b, g, &phase, len / g->stride, ux, uy, sx, sy);
        jump = 0;
    }
    if (b->n > startN) {
        b->slots[b->n - 1].x = (float)tx;
        b->slots[b->n - 1].y = (float)ty;
    }
    b->cx = tx; b->cy = ty;
    if (countLeg) b->legs++;
    if (jump) b->hops++;
    return jump;
}

static void aka_emit_block(AkaBuild *b, int kind) {
    int k;
    switch (kind) {
    case AKA_BLK_SIT:
        for (k = 0; k < 75; k++)
            aka_put(b, AKA_CELL_SIT + ((k / 3) % AKA_SIT_CELLS), b->cx, b->cy);
        break;
    case AKA_BLK_SNIFF:
        for (k = 0; k < 60; k++)
            aka_put(b, AKA_CELL_SNIFF + ((k / 3) % AKA_SNIFF_CELLS), b->cx, b->cy);
        break;
    case AKA_BLK_SCRATCH:
        for (k = 0; k < 42; k++)
            aka_put(b, AKA_CELL_SCRATCH + ((k / 3) % AKA_SCRATCH_CELLS), b->cx, b->cy);
        break;
    case AKA_BLK_LOUNGE:
        for (k = 0; k < 90; k++)
            aka_put(b, AKA_CELL_LOUNGE + ((k / 4) % AKA_LOUNGE_CELLS), b->cx, b->cy);
        break;
    case AKA_BLK_SNACK:
        for (k = 0; k < 72; k++)
            aka_put(b, AKA_CELL_SNACK + ((k / 4) % AKA_SNACK_CELLS), b->cx, b->cy);
        break;
    case AKA_BLK_BOW:
        for (k = 0; k < 36; k++)
            aka_put(b, AKA_CELL_BOW + ((k / 3) % AKA_BOW_CELLS), b->cx, b->cy);
        break;
    case AKA_BLK_SLEEP:
        for (k = 0; k < 45; k++)
            aka_put(b, AKA_CELL_DROWSY + ((k / 5) % AKA_DROWSY_CELLS), b->cx, b->cy);
        for (k = 0; k < 90; k++)
            aka_put(b, AKA_CELL_SLEEP + ((k / 6) % AKA_SLEEP_CELLS), b->cx, b->cy);
        for (k = 0; k < 36; k++)
            aka_put(b, AKA_CELL_YAWN + ((k / 3) % AKA_YAWN_CELLS), b->cx, b->cy);
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------------ */
/* return leg cost + tail                                              */
/* ------------------------------------------------------------------ */

static void aka_return_cost(double tx, double ty,
                            double homex, double homey, int flip,
                            int *turnOut, int *legOut, int *arriveOut) {
    double dx = homex - tx, dy = homey - ty;
    double len = sqrt(dx * dx + dy * dy);
    int want, turn = 0, legSlots = 0, arrive = 0;
    if (len < 0.02) {
        want = flip ? 1 : 0;
    } else {
        want = aka_dir_flip_for_dx(dx, flip);
        turn = (want != flip) ? 6 : 0;
        legSlots = aka_plan_leg(len, aka_gait_for_len(len), 0).slots;
        if (want != 0) arrive = 4;
    }
    *turnOut = turn;
    *legOut = legSlots;
    *arriveOut = arrive;
}

static int aka_finish_tail(AkaBuild *b, double homex, double homey) {
    int L, off, k;
    aka_emit_stand(b, 4);
    if (b->n >= AKA_FILM_SLOTS) return 0;
    aka_emit_leg(b, homex, homey, 0, 0);
    b->cx = homex; b->cy = homey;
    if (b->flip != 0) {
        b->flip = 0;
        aka_emit_stand(b, 4);
    }
    aka_emit_stand(b, 4);
    if (b->n > AKA_FILM_SLOTS - 4) return 0;
    L = AKA_FILM_SLOTS - b->n;
    off = (3 - ((L - 1) % 32) + 32) % 32;
    for (k = 0; k < L; k++) {
        int cell = AKA_CELL_LOUNGE + (((k + off) / 4) % AKA_LOUNGE_CELLS);
        aka_put(b, cell, homex, homey);
    }
    return b->n == AKA_FILM_SLOTS;
}

/* ------------------------------------------------------------------ */
/* route planner state                                                 */
/* ------------------------------------------------------------------ */

#define AKA_TAIL_MIN 8

typedef struct {
    double W, H;
    double homex, homey;
    double minX, maxX, minY, maxY;
    AkaPt stops[10];
    int nStops;
    int lastEnd[AKA_BLK_COUNT];
    int usedCount[AKA_BLK_COUNT];
    int prevKind;
    int bag[12];
    int bagPos;
} AkaPlanCtx;

static void aka_bag_shuffle(AkaPlanCtx *c, AkaRng *rng) {
    int i;
    for (i = 0; i < 12; i++) c->bag[i] = i;
    for (i = 11; i > 0; i--) {
        int j = aka_rng_int(rng, i + 1);
        int t = c->bag[i];
        c->bag[i] = c->bag[j];
        c->bag[j] = t;
    }
    c->bagPos = 0;
}

static int aka_bag_zone_flags(int zi) {
    int col = zi % 3, row = zi / 3, f = 0;
    if (col == 0) f |= 1;
    else if (col == 2) f |= 2;
    if (row == 0) f |= 4;
    else if (row == 3) f |= 8;
    return f;
}

/* take a zone from the shuffle bag matching mask (mask may be 0) */
static int aka_bag_take(AkaPlanCtx *c, AkaRng *rng, int mask, int preferMax) {
    int pass, i, best, bestScore;
    for (pass = 0; pass < 2; pass++) {
        if (c->bagPos >= 12) aka_bag_shuffle(c, rng);
        best = -1; bestScore = -1;
        for (i = c->bagPos; i < 12; i++) {
            int z = c->bag[i];
            int fl = aka_bag_zone_flags(z);
            if (mask && !(fl & mask)) continue;
            if (mask && preferMax) {
                int sc = aka_pop4(fl & mask);
                if (sc > bestScore) { bestScore = sc; best = i; }
            } else {
                best = i;
                break;
            }
        }
        if (best >= 0) {
            int z = c->bag[best];
            c->bag[best] = c->bag[c->bagPos];
            c->bag[c->bagPos] = z;
            c->bagPos++;
            return z;
        }
        if (pass == 0) {
            aka_bag_shuffle(c, rng);
        }
    }
    return -1;
}

static int aka_sample_zone(AkaPlanCtx *c, AkaRng *rng, int zi, int forceMask,
                           AkaPt cur, AkaPt *out) {
    int col = zi % 3, row = zi / 3;
    double zw = (c->W - 72.0) / 3.0;
    double zh = (c->H - 72.0) / 4.0;
    int zf = aka_bag_zone_flags(zi) & forceMask;
    int s, k;
    if (zw < 1.0) zw = 1.0;
    if (zh < 1.0) zh = 1.0;
    for (s = 0; s < 16; s++) {
        double u = aka_rng_d(rng), v = aka_rng_d(rng);
        double x, y, d, dx, dy;
        int ok = 1;
        if (zf & 1) u = aka_rng_d(rng) * 0.22;
        if (zf & 2) u = 0.78 + aka_rng_d(rng) * 0.22;
        if (zf & 4) v = aka_rng_d(rng) * 0.45;
        if (zf & 8) v = 0.55 + aka_rng_d(rng) * 0.45;
        x = 36.0 + ((double)col + u) * zw;
        y = 36.0 + ((double)row + v) * zh;
        x = aka_clampd(x, 36.6, c->W - 36.6);
        y = aka_clampd(y, 36.6, c->H - 36.6);
        dx = x - cur.x; dy = y - cur.y;
        d = sqrt(dx * dx + dy * dy);
        if (d < 80.1 || d > 479.9) continue;
        for (k = 0; k < c->nStops; k++) {
            double sx = x - c->stops[k].x;
            double sy = y - c->stops[k].y;
            if (sqrt(sx * sx + sy * sy) < 60.5) { ok = 0; break; }
        }
        if (!ok) continue;
        {
            double hx = x - c->homex, hy = y - c->homey;
            if (hx * hx + hy * hy < 25.0) continue;
        }
        out->x = x; out->y = y;
        return 1;
    }
    return 0;
}

static int aka_plan_missing(const AkaPlanCtx *c) {
    double ww = c->W - 72.0, wh = c->H - 72.0;
    double xl = 36.0 + 0.08 * ww;
    double xr = c->W - 36.0 - 0.08 * ww;
    double yt = 36.0 + 0.12 * wh;
    double yb = c->H - 36.0 - 0.12 * wh;
    int f = 0;
    if (c->minX > xl) f |= 1;
    if (c->maxX < xr) f |= 2;
    if (c->minY > yt) f |= 4;
    if (c->maxY < yb) f |= 8;
    return f;
}

static int aka_pick_target(AkaPlanCtx *c, AkaRng *rng, AkaPt cur,
                           int forceMask, AkaPt *out) {
    int tries;
    for (tries = 0; tries < 28; tries++) {
        int zi = aka_bag_take(c, rng, forceMask, forceMask ? 1 : 0);
        if (zi < 0) return 0;
        if (aka_sample_zone(c, rng, zi, forceMask, cur, out)) return 1;
    }
    return 0;
}

static int aka_pick_block(AkaPlanCtx *c, AkaRng *rng, int startSlot,
                          int budgetAfter) {
    int w[AKA_BLK_COUNT];
    int total = 0, i, r;
    for (i = 0; i < AKA_BLK_COUNT; i++) {
        int ok = 1;
        if (i == c->prevKind) ok = 0;
        if ((i == AKA_BLK_SNACK || i == AKA_BLK_SLEEP) && c->usedCount[i] >= 1) ok = 0;
        if (startSlot - c->lastEnd[i] < 750) ok = 0;
        if ((double)startSlot + (double)aka_blk_dur[i] + (double)budgetAfter >
            (double)AKA_FILM_SLOTS) ok = 0;
        w[i] = ok ? aka_blk_weight[i] : 0;
        total += w[i];
    }
    if (total <= 0) return -1;
    r = aka_rng_int(rng, total);
    for (i = 0; i < AKA_BLK_COUNT; i++) {
        if (w[i] <= 0) continue;
        if (r < w[i]) return i;
        r -= w[i];
    }
    return -1;
}

/* ------------------------------------------------------------------ */
/* internal self-check                                                 */
/* ------------------------------------------------------------------ */

typedef struct {
    int start, end, kind;
    double x, y;
} AkaBlkRec;

static int aka_classify_block(const AkaFilmSlot *slots, int a, int b, int *outKind) {
    int gs[4], lens[4], nr = 0, i = a;
    while (i < b) {
        int g = aka_cell_group((int)slots[i].cell);
        int j = i;
        while (j < b && aka_cell_group((int)slots[j].cell) == g) j++;
        if (nr >= 4) return 0;
        gs[nr] = g; lens[nr] = j - i; nr++;
        i = j;
    }
    if (nr == 1) {
        int k = -1;
        if (gs[0] == AKA_GRP_SIT) k = AKA_BLK_SIT;
        else if (gs[0] == AKA_GRP_SNIFF) k = AKA_BLK_SNIFF;
        else if (gs[0] == AKA_GRP_SCRATCH) k = AKA_BLK_SCRATCH;
        else if (gs[0] == AKA_GRP_LOUNGE) k = AKA_BLK_LOUNGE;
        else if (gs[0] == AKA_GRP_SNACK) k = AKA_BLK_SNACK;
        else if (gs[0] == AKA_GRP_BOW) k = AKA_BLK_BOW;
        if (k < 0) return 0;
        if (lens[0] != aka_blk_dur[k]) return 0;
        *outKind = k;
        return 1;
    }
    if (nr == 3 && gs[0] == AKA_GRP_DROWSY && gs[1] == AKA_GRP_SLEEP &&
        gs[2] == AKA_GRP_YAWN) {
        if (lens[0] != 45 || lens[1] != 90 || lens[2] != 36) return 0;
        *outKind = AKA_BLK_SLEEP;
        return 1;
    }
    return 0;
}

static int aka_self_check(const AkaFilmSlot *slots, double W, double H,
                          const AkaFilmStats *st) {
    int i, flips = 0, hops = 0;
    double homex = (double)slots[0].x, homey = (double)slots[0].y;
    double d2 = 0.0;

    if (homex < 0.20 * W - 0.05 || homex > 0.80 * W + 0.05) return 0;
    if (homey < 0.30 * H - 0.05 || homey > 0.75 * H + 0.05) return 0;

    for (i = 0; i < AKA_FILM_SLOTS; i++) {
        int g = aka_cell_group((int)slots[i].cell);
        double x = (double)slots[i].x, y = (double)slots[i].y;
        if (g < 0) return 0;
        if (!(x == x) || !(y == y)) return 0;
        if (x < 36.0 - 1e-2 || x > W - 36.0 + 1e-2) return 0;
        if (y < 36.0 - 1e-2 || y > H - 36.0 + 1e-2) return 0;
        if (slots[i].event != 0) return 0;
    }

    /* opening */
    for (i = 0; i < 90; i++) {
        int ec = AKA_CELL_LOUNGE + ((i / 4) % AKA_LOUNGE_CELLS);
        if ((int)slots[i].cell != ec) return 0;
        if (slots[i].flip != 0) return 0;
        if (fabs((double)slots[i].x - homex) > 1e-3 ||
            fabs((double)slots[i].y - homey) > 1e-3) return 0;
    }
    for (i = 90; i < 94; i++) {
        if (aka_cell_group((int)slots[i].cell) != AKA_GRP_STAND) return 0;
    }

    /* seam + tail */
    if (slots[AKA_FILM_SLOTS - 1].cell != AKA_CELL_LOUNGE) return 0;
    if (slots[AKA_FILM_SLOTS - 1].cell != slots[0].cell) return 0;
    if (slots[AKA_FILM_SLOTS - 1].flip != 0) return 0;
    if (fabs((double)slots[AKA_FILM_SLOTS - 1].x - homex) > 1e-3 ||
        fabs((double)slots[AKA_FILM_SLOTS - 1].y - homey) > 1e-3) return 0;
    {
        int j = AKA_FILM_SLOTS - 1, ts;
        while (j >= 0 && aka_cell_group((int)slots[j].cell) == AKA_GRP_LOUNGE) j--;
        ts = j + 1;
        if (AKA_FILM_SLOTS - ts < 4) return 0;
        if (ts < 4) return 0;
        for (i = 0; i < 4; i++) {
            if (aka_cell_group((int)slots[ts - 1 - i].cell) != AKA_GRP_STAND) return 0;
        }
        for (i = ts; i < AKA_FILM_SLOTS; i++) {
            if (slots[i].flip != 0) return 0;
            if (fabs((double)slots[i].x - homex) > 1e-3 ||
                fabs((double)slots[i].y - homey) > 1e-3) return 0;
        }
    }

    /* jumps */
    i = 0;
    while (i < AKA_FILM_SLOTS) {
        int g = aka_cell_group((int)slots[i].cell);
        if (g == AKA_GRP_JUMP) {
            int i0 = i, k, len;
            double x0, y0, vx, vy;
            while (i < AKA_FILM_SLOTS &&
                   aka_cell_group((int)slots[i].cell) == AKA_GRP_JUMP) i++;
            len = i - i0;
            if (len != 36) return 0;
            if (i0 <= 0 || i >= AKA_FILM_SLOTS) return 0;
            if (!aka_grp_is_gait(aka_cell_group((int)slots[i0 - 1].cell))) return 0;
            if (!aka_grp_is_gait(aka_cell_group((int)slots[i].cell))) return 0;
            x0 = (double)slots[i0].x; y0 = (double)slots[i0].y;
            vx = (double)slots[i0 + 1].x - x0;
            vy = (double)slots[i0 + 1].y - y0;
            for (k = 0; k < 36; k++) {
                int ec = AKA_CELL_JUMP + ((k / 3) % AKA_JUMP_CELLS);
                double ex = x0 + vx * (double)k;
                double ey = y0 + vy * (double)k;
                double by = ey;
                if ((int)slots[i0 + k].cell != ec) return 0;
                if (k >= 9 && k <= 29) {
                    double t = (double)(k - 9) / 30.0;
                    double T = 0.7;
                    double lift = 0.5 * 900.0 * t * (T - t);
                    ey -= lift;
                }
                if (fabs((double)slots[i0 + k].x - ex) > 0.08) return 0;
                if (fabs((double)slots[i0 + k].y - ey) > 0.08) return 0;
                if (by < 92.0 - 0.05) return 0;
            }
            /* moving span containing jump must be >= 90 slots */
            {
                int a = i0, b = i;
                while (a > 0 && aka_grp_is_moving(aka_cell_group((int)slots[a - 1].cell))) a--;
                while (b < AKA_FILM_SLOTS &&
                       aka_grp_is_moving(aka_cell_group((int)slots[b].cell))) b++;
                if (b - a < 90) return 0;
            }
            hops++;
        } else {
            i++;
        }
    }
    if (hops < 1 || hops > 2) return 0;
    if (!st || hops != st->hops) return 0;

    /* displacement */
    for (i = 1; i < AKA_FILM_SLOTS; i++) {
        double dx = (double)slots[i].x - (double)slots[i - 1].x;
        double dy = (double)slots[i].y - (double)slots[i - 1].y;
        double d = sqrt(dx * dx + dy * dy);
        int pj = aka_cell_group((int)slots[i - 1].cell) == AKA_GRP_JUMP;
        int cj = aka_cell_group((int)slots[i].cell) == AKA_GRP_JUMP;
        if (pj && cj) {
            if (d > 12.0 + 1e-3) return 0;
        } else {
            if (d > 1.5 + 1e-3) return 0;
        }
    }

    /* flips */
    for (i = 1; i < AKA_FILM_SLOTS; i++) {
        if (slots[i].flip != slots[i - 1].flip) {
            int gcur = aka_cell_group((int)slots[i].cell);
            int gprev = aka_cell_group((int)slots[i - 1].cell);
            flips++;
            if (gcur != AKA_GRP_STAND) {
                if (!(aka_grp_is_moving(gcur) && !aka_grp_is_moving(gprev))) return 0;
            }
        }
    }
    if (flips < 2) return 0;
    if (!st || flips != st->flips) return 0;

    /* blocks */
    {
        AkaBlkRec rec[10];
        int nrec = 0, lastKindIdx[AKA_BLK_COUNT], k;
        for (k = 0; k < AKA_BLK_COUNT; k++) lastKindIdx[k] = -1;
        i = 0;
        while (i < AKA_FILM_SLOTS) {
            int g = aka_cell_group((int)slots[i].cell);
            if (aka_grp_is_activity(g)) {
                int j = i, kind = -1;
                while (j < AKA_FILM_SLOTS &&
                       aka_grp_is_activity(aka_cell_group((int)slots[j].cell))) j++;
                if (i > 0 && j < AKA_FILM_SLOTS) {
                    int b, after;
                    if (i < 3 || j + 3 > AKA_FILM_SLOTS) return 0;
                    for (b = 1; b <= 3; b++) {
                        if (aka_cell_group((int)slots[i - b].cell) != AKA_GRP_STAND) return 0;
                        if (aka_cell_group((int)slots[j + b - 1].cell) != AKA_GRP_STAND) return 0;
                    }
                    if (!aka_classify_block(slots, i, j, &kind)) return 0;
                    if (nrec >= 10) return 0;
                    rec[nrec].start = i; rec[nrec].end = j; rec[nrec].kind = kind;
                    rec[nrec].x = (double)slots[i].x;
                    rec[nrec].y = (double)slots[i].y;
                    for (after = i; after < j; after++) {
                        if (fabs((double)slots[after].x - rec[nrec].x) > 1e-3 ||
                            fabs((double)slots[after].y - rec[nrec].y) > 1e-3) return 0;
                    }
                    nrec++;
                } else {
                    if (i == 0) {
                        if (j != 90) return 0;
                    } else {
                        if (aka_cell_group((int)slots[i].cell) != AKA_GRP_LOUNGE) return 0;
                    }
                }
                i = j;
            } else {
                i++;
            }
        }
        if (nrec < 5) return 0;
        for (i = 0; i < nrec; i++) {
            int k2 = rec[i].kind;
            if (k2 == AKA_BLK_SLEEP || k2 == AKA_BLK_SNACK) {
                int c = 0, q;
                for (q = 0; q < nrec; q++) if (rec[q].kind == k2) c++;
                if (c > 1) return 0;
            }
            if (i > 0 && rec[i].kind == rec[i - 1].kind) return 0;
            if (lastKindIdx[k2] >= 0) {
                int prev = lastKindIdx[k2];
                if (rec[i].start - rec[prev].end < 750) return 0;
            }
            for (k = 0; k < i; k++) {
                double dx = rec[i].x - rec[k].x;
                double dy = rec[i].y - rec[k].y;
                if (sqrt(dx * dx + dy * dy) < 60.0 - 1e-3) return 0;
            }
            lastKindIdx[k2] = i;
        }
    }

    /* moving segments, legs count */
    {
        int mseg = 0, inMove = 0;
        for (i = 0; i < AKA_FILM_SLOTS; i++) {
            int mv = aka_grp_is_moving(aka_cell_group((int)slots[i].cell));
            if (mv && !inMove) { mseg++; inMove = 1; }
            else if (!mv) inMove = 0;
        }
        if (!st || st->legs < 5 || st->legs > 8) return 0;
        if (mseg != st->legs + 1) return 0;
    }

    /* coverage */
    {
        double xmin = 1e18, xmax = -1e18, ymin = 1e18, ymax = -1e18;
        double cw = (W - 72.0) / 3.0, ch = (H - 72.0) / 2.0;
        int zmask = 0;
        if (cw < 1.0) cw = 1.0;
        if (ch < 1.0) ch = 1.0;
        for (i = 0; i < AKA_FILM_SLOTS; i++) {
            double x = (double)slots[i].x, y = (double)slots[i].y;
            int col, row;
            if (x < xmin) xmin = x;
            if (x > xmax) xmax = x;
            if (y < ymin) ymin = y;
            if (y > ymax) ymax = y;
            col = (int)floor((x - 36.0) / cw);
            row = (int)floor((y - 36.0) / ch);
            if (col < 0) col = 0;
            if (col > 2) col = 2;
            if (row < 0) row = 0;
            if (row > 1) row = 1;
            zmask |= 1 << (row * 3 + col);
        }
        if (xmax - xmin < 0.8 * (W - 72.0) - 0.01) return 0;
        if (ymax - ymin < 0.7 * (H - 72.0) - 0.01) return 0;
        if (aka_pop4(zmask & 15) < 4) return 0;
    }
    (void)d2;
    return 1;
}

/* ------------------------------------------------------------------ */
/* random roam attempt                                                 */
/* ------------------------------------------------------------------ */

static int aka_roam_attempt(double W, double H, double homex, double homey,
                            uint32_t routeSeed, AkaFilmSlot *slots,
                            AkaFilmStats *stOut) {
    AkaBuild b;
    AkaPlanCtx c;
    int i, legIdx = 0;

    memset(&b, 0, sizeof(b));
    memset(&c, 0, sizeof(c));
    b.slots = slots; b.W = W; b.H = H;
    b.rng.s = routeSeed;
    c.W = W; c.H = H;
    c.homex = homex; c.homey = homey;
    c.minX = c.maxX = homex;
    c.minY = c.maxY = homey;
    for (i = 0; i < AKA_BLK_COUNT; i++) {
        c.lastEnd[i] = -1000000;
        c.usedCount[i] = 0;
    }
    c.prevKind = -1;
    c.bagPos = 12;

    /* opening 0..89 lounge + stand 4 (90..93) */
    b.cx = homex; b.cy = homey; b.flip = 0;
    for (i = 0; i < 90; i++) {
        int cell = AKA_CELL_LOUNGE + ((i / 4) % AKA_LOUNGE_CELLS);
        aka_put(&b, cell, homex, homey);
    }
    aka_emit_stand(&b, 4);
    if (b.n != 94) return 0;

    {
        int desired = 5 + aka_rng_int(&b.rng, 4);
        while (legIdx < desired) {
            int wantJump = 0, tries, chosen = 0;
            int kind = -1, jumpChosen = 0, actionStart = 0;
            AkaPt target;
            if (b.hops == 0) wantJump = 1;
            else if (b.hops < 2 && legIdx > 0 && aka_rng_int(&b.rng, 4) == 0) wantJump = 1;
            for (tries = 0; tries < 18 && !chosen; tries++) {
                AkaPt cur;
                int missing, remForce, forceMask, wantFlip, turn, gait, jumpFlag;
                int legSlots, actionStartTry, futureMin, reserve;
                int rturn, rleg, rarrive, afterSlots, kindTry;
                double dx, dy, len;
                AkaLegPlan plan;
                cur.x = b.cx; cur.y = b.cy;
                missing = aka_plan_missing(&c);
                remForce = 5 - legIdx;
                if (remForce < 1) remForce = 1;
                forceMask = 0;
                if (missing && (remForce <= aka_pop4(missing) + 1 || legIdx >= 4))
                    forceMask = missing;
                if (!aka_pick_target(&c, &b.rng, cur, forceMask, &target)) continue;
                dx = target.x - b.cx; dy = target.y - b.cy;
                len = sqrt(dx * dx + dy * dy);
                if (len < 0.02) continue;
                wantFlip = aka_dir_flip_for_dx(dx, b.flip);
                turn = (wantFlip != b.flip) ? 6 : 0;
                gait = aka_gait_for_len(len);
                jumpFlag = 0;
                if (wantJump) {
                    AkaLegPlan pj = aka_plan_leg(len, gait, 1);
                    if (aka_jump_window_ok(b.cx, b.cy, dx / len, dy / len, gait, &pj)) {
                        jumpFlag = 1; plan = pj;
                    } else {
                        plan = aka_plan_leg(len, gait, 0);
                    }
                } else {
                    plan = aka_plan_leg(len, gait, 0);
                }
                legSlots = plan.slots;
                actionStartTry = b.n + turn + legSlots + 4;
                futureMin = (legIdx + 1 < 5) ? (5 - (legIdx + 1)) : 0;
                reserve = futureMin * 230;
                if (b.hops == 0 && !jumpFlag) reserve += 36;
                aka_return_cost(target.x, target.y, homex, homey, wantFlip,
                                &rturn, &rleg, &rarrive);
                afterSlots = 4 + 4 + rturn + rleg + rarrive + 4 + AKA_TAIL_MIN;
                kindTry = aka_pick_block(&c, &b.rng, actionStartTry,
                                         afterSlots + reserve);
                if (kindTry < 0) continue;
                chosen = 1;
                kind = kindTry; jumpChosen = jumpFlag;
                actionStart = actionStartTry;
            }
            if (!chosen) {
                if (legIdx >= 5) break;
                return 0;
            }
            {
                int didJump = aka_emit_leg(&b, target.x, target.y, 1, jumpChosen);
                if (didJump != jumpChosen) return 0;
            }
            aka_emit_stand(&b, 4);
            if (b.n != actionStart) return 0;
            aka_emit_block(&b, kind);
            c.lastEnd[kind] = b.n;
            c.usedCount[kind]++;
            c.prevKind = kind;
            c.stops[c.nStops].x = target.x;
            c.stops[c.nStops].y = target.y;
            c.nStops++;
            if (target.x < c.minX) c.minX = target.x;
            if (target.x > c.maxX) c.maxX = target.x;
            if (target.y < c.minY) c.minY = target.y;
            if (target.y > c.maxY) c.maxY = target.y;
            aka_emit_stand(&b, 4);
            legIdx++;
            if (b.n >= AKA_FILM_SLOTS) return 0;
            if (legIdx == 5) {
                double ww = W - 72.0, hh = H - 72.0;
                if (c.maxX - c.minX < 0.82 * ww) return 0;
                if (c.maxY - c.minY < 0.72 * hh) return 0;
            }
        }
    }
    if (legIdx < 5) return 0;
    if (!aka_finish_tail(&b, homex, homey)) return 0;

    {
        int flips = 0, hopsFound = 0;
        for (i = 1; i < AKA_FILM_SLOTS; i++) {
            if (slots[i].flip != slots[i - 1].flip) flips++;
        }
        i = 0;
        while (i < AKA_FILM_SLOTS) {
            int g = aka_cell_group((int)slots[i].cell);
            if (g == AKA_GRP_JUMP) {
                hopsFound++;
                while (i < AKA_FILM_SLOTS &&
                       aka_cell_group((int)slots[i].cell) == AKA_GRP_JUMP) i++;
            } else {
                i++;
            }
        }
        stOut->flips = flips;
        stOut->hops = hopsFound;
        stOut->legs = b.legs;
    }
    if (!aka_self_check(slots, W, H, stOut)) return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* deterministic fallback                                              */
/* ------------------------------------------------------------------ */

static int aka_fallback_fits(double W, double H, double homex, double homey,
                             int mirror, int rev, AkaPt *outPts) {
    double minx = 37.0, maxx = W - 37.0;
    double miny = 37.0, maxy = H - 37.0;
    double bw = maxx - minx, bh = maxy - miny;
    double xL = minx + 0.02 * bw, xR = maxx - 0.02 * bw;
    double xMid = 0.5 * (minx + maxx);
    double yT = miny + 0.08 * bh, yM = miny + 0.52 * bh, yB = maxy - 0.05 * bh;
    AkaPt base[5];
    double dx, dy, d0;
    int i;
    if (mirror) {
        double t = xL;
        xL = xR;
        xR = t;
    }
    base[0].x = xL; base[0].y = yT;
    base[1].x = xR; base[1].y = yT + 0.02 * bh;
    base[2].x = xR; base[2].y = yM;
    base[3].x = xMid; base[3].y = yB;
    base[4].x = xL; base[4].y = yB;
    for (i = 0; i < 5; i++) outPts[i] = base[rev ? (4 - i) : i];
    dx = outPts[0].x - homex; dy = outPts[0].y - homey;
    d0 = sqrt(dx * dx + dy * dy);
    if (d0 < 80.2 || d0 > 479.8) return 0;
    for (i = 0; i < 4; i++) {
        double ex, ey, d;
        ex = outPts[i + 1].x - outPts[i].x;
        ey = outPts[i + 1].y - outPts[i].y;
        d = sqrt(ex * ex + ey * ey);
        if (d < 80.2 || d > 479.8) return 0;
    }
    return 1;
}

static int aka_build_fallback(double W, double H, double homex, double homey,
                              uint32_t seed, AkaFilmSlot *slots,
                              AkaFilmStats *stOut) {
    static const int kinds[5] = {
        AKA_BLK_BOW, AKA_BLK_SCRATCH, AKA_BLK_SNIFF, AKA_BLK_SNACK, AKA_BLK_SIT
    };
    AkaBuild b;
    AkaPt pts[5];
    int found = 0, mirror, rev, i;
    (void)seed;
    if (!found) {
        for (mirror = 0; mirror < 2 && !found; mirror++) {
            for (rev = 0; rev < 2 && !found; rev++) {
                if (aka_fallback_fits(W, H, homex, homey, mirror, rev, pts)) found = 1;
            }
        }
    }
    if (!found) {
        /* best effort (small/invalid-geometry sizes): compute base set */
        double minx = 37.0, maxx = W - 37.0;
        double miny = 37.0, maxy = H - 37.0;
        double bw = maxx - minx, bh = maxy - miny;
        double xL = minx + 0.02 * bw, xR = maxx - 0.02 * bw;
        double xMid = 0.5 * (minx + maxx);
        double yT = miny + 0.08 * bh, yM = miny + 0.52 * bh, yB = maxy - 0.05 * bh;
        pts[0].x = xL; pts[0].y = yT;
        pts[1].x = xR; pts[1].y = yT + 0.02 * bh;
        pts[2].x = xR; pts[2].y = yM;
        pts[3].x = xMid; pts[3].y = yB;
        pts[4].x = xL; pts[4].y = yB;
    }
    memset(&b, 0, sizeof(b));
    b.slots = slots; b.W = W; b.H = H;
    b.rng.s = seed ^ 0x9E3779B9u;
    b.cx = homex; b.cy = homey; b.flip = 0;
    for (i = 0; i < 90; i++) {
        int cell = AKA_CELL_LOUNGE + ((i / 4) % AKA_LOUNGE_CELLS);
        aka_put(&b, cell, homex, homey);
    }
    aka_emit_stand(&b, 4);
    for (i = 0; i < 5; i++) {
        int didJump = aka_emit_leg(&b, pts[i].x, pts[i].y, 1, (i == 0) ? 1 : 0);
        (void)didJump;
        aka_emit_stand(&b, 4);
        aka_emit_block(&b, kinds[i]);
        aka_emit_stand(&b, 4);
    }
    if (!aka_finish_tail(&b, homex, homey)) {
        /* last resort: overwrite remaining with home lounge so array is valid */
        int L, k;
        b.cx = homex; b.cy = homey; b.flip = 0;
        if (b.n > AKA_FILM_SLOTS) b.n = AKA_FILM_SLOTS;
        L = AKA_FILM_SLOTS - b.n;
        for (k = 0; k < L; k++) {
            int cell = AKA_CELL_LOUNGE + ((k / 4) % AKA_LOUNGE_CELLS);
            aka_put(&b, cell, homex, homey);
        }
    }
    b.n = AKA_FILM_SLOTS;
    {
        int flips = 0, hopsFound = 0;
        for (i = 1; i < AKA_FILM_SLOTS; i++) {
            if (slots[i].flip != slots[i - 1].flip) flips++;
        }
        i = 0;
        while (i < AKA_FILM_SLOTS) {
            int g = aka_cell_group((int)slots[i].cell);
            if (g == AKA_GRP_JUMP) {
                hopsFound++;
                while (i < AKA_FILM_SLOTS &&
                       aka_cell_group((int)slots[i].cell) == AKA_GRP_JUMP) i++;
            } else {
                i++;
            }
        }
        stOut->flips = flips;
        stOut->hops = hopsFound;
        stOut->legs = b.legs;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* main builder                                                        */
/* ------------------------------------------------------------------ */

int AkamugiFilmBuild(uint32_t seed, float width, float height,
                     AkaFilmSlot *slots, AkaFilmStats *stats) {
    double W = (double)width, H = (double)height;
    double homex, homey;
    AkaRng hr;
    AkaFilmStats ts;
    int attempt;

    if (stats) { stats->flips = 0; stats->hops = 0; stats->legs = 0; }
    if (!slots || !(W >= 160.0) || !(H >= 160.0)) return 0;
    ts.flips = 0; ts.hops = 0; ts.legs = 0;

    hr.s = seed ^ 0xA53C9E17u;
    {
        double xlo = 0.20 * W, xhi = 0.80 * W;
        double ylo = 0.30 * H, yhi = 0.75 * H;
        homex = xlo + aka_rng_d(&hr) * (xhi - xlo);
        homey = ylo + aka_rng_d(&hr) * (yhi - ylo);
        homex = aka_clampd(homex, 36.5, W - 36.5);
        homey = aka_clampd(homey, 36.5, H - 36.5);
        if (homex < xlo) homex = xlo;
        if (homex > xhi) homex = xhi;
        if (homey < ylo) homey = ylo;
        if (homey > yhi) homey = yhi;
    }

    for (attempt = 0; attempt < 4; attempt++) {
        uint32_t routeSeed = seed * 0x9E3779B1u + 0x85EBCA6Bu +
                             (uint32_t)attempt * 0xC2B2AE35u + 0x27D4EB2Fu;
        if (routeSeed == 0u) routeSeed = 0x9E3779B9u;
        if (aka_roam_attempt(W, H, homex, homey, routeSeed, slots, &ts)) {
            if (stats) *stats = ts;
            return 1;
        }
    }

    aka_build_fallback(W, H, homex, homey, seed, slots, &ts);
    if (stats) *stats = ts;
    return 1;
}

#endif /* AKAMUGI_FILM_H */
