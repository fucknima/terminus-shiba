/* akamugi_check.c — assertions for the Akamugi v7 60 s film (header-only sim)
 * build: gcc -O2 -I demo/app/remotecall tools/akamugi_check.c -lm
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "akamugi_film.h"

enum {
    G_WALK = 0, G_TROT, G_RUN, G_JUMP, G_SIT, G_STAND, G_SNIFF, G_SCRATCH,
    G_LOUNGE, G_DROWSY, G_SLEEP, G_SNACK, G_BOW, G_YAWN, G_COUNT
};

static const int g_base[G_COUNT] = {
    AKA_CELL_WALK, AKA_CELL_TROT, AKA_CELL_RUN, AKA_CELL_JUMP,
    AKA_CELL_SIT, AKA_CELL_STAND, AKA_CELL_SNIFF, AKA_CELL_SCRATCH,
    AKA_CELL_LOUNGE, AKA_CELL_DROWSY, AKA_CELL_SLEEP, AKA_CELL_SNACK,
    AKA_CELL_BOW, AKA_CELL_YAWN
};
static const int g_cells[G_COUNT] = {
    AKA_WALK_CELLS, AKA_TROT_CELLS, AKA_RUN_CELLS, AKA_JUMP_CELLS,
    AKA_SIT_CELLS, AKA_STAND_CELLS, AKA_SNIFF_CELLS, AKA_SCRATCH_CELLS,
    AKA_LOUNGE_CELLS, AKA_DROWSY_CELLS, AKA_SLEEP_CELLS, AKA_SNACK_CELLS,
    AKA_BOW_CELLS, AKA_YAWN_CELLS
};
static const char *g_name[G_COUNT] = {
    "walk", "trot", "run", "jump", "sit", "stand", "sniff", "scratch",
    "lounge", "drowsy", "sleep", "snack", "bow", "yawn"
};

static int group_of(int cell) {
    int g;
    if (cell < 0 || cell >= AKA_CELLS_USED) return -1;
    for (g = 0; g < G_COUNT; g++) {
        if (cell >= g_base[g] && cell < g_base[g] + g_cells[g]) return g;
    }
    return -1;
}

static double pdist(const AkaFilmSlot *a, const AkaFilmSlot *b) {
    double dx = (double)a->x - (double)b->x;
    double dy = (double)a->y - (double)b->y;
    return sqrt(dx * dx + dy * dy);
}

typedef struct {
    int flips, hops, legs;
    double maxStep;
    double maxJumpStep;
    int mask;
    int gaitSamples[3];
    int gaitBad;
    int errors;
} RunInfo;

static void err_msg(int *errors, int verbose, uint32_t seed, int w, int h,
                    const char *msg, int i, double v) {
    (*errors)++;
    if (verbose) {
        if (v == v)
            printf("  FAIL seed=%u %dx%d slot=%d: %s (%.4f)\n",
                   seed, w, h, i, msg, v);
        else
            printf("  FAIL seed=%u %dx%d slot=%d: %s\n", seed, w, h, i, msg);
    }
}

static void check_film(uint32_t seed, int w, int h,
                       const AkaFilmSlot *slots, const AkaFilmStats *st,
                       RunInfo *info, int verbose) {
    const double W = (double)w, H = (double)h;
    int errors = 0;
    int i;
    double homex, homey;
    double Sx, Sy;
    int dir, runFlip;
    int flips = 0, hopsFound = 0;
    double maxStep = 0.0, maxJumpStep = 0.0;
    int mask = 0;
    int gaitSamples[3] = {0, 0, 0};
    int gaitBad = 0;
    int requiredMask = (1 << G_WALK) | (1 << G_TROT) | (1 << G_RUN) |
                       (1 << G_SNIFF) | (1 << G_SIT) | (1 << G_SCRATCH) |
                       (1 << G_BOW) | (1 << G_YAWN) | (1 << G_DROWSY) |
                       (1 << G_SLEEP) | (1 << G_LOUNGE);
    (void)requiredMask;

    memset(info, 0, sizeof(*info));
    if (!slots || !st) {
        err_msg(&errors, verbose, seed, w, h, "null slots/stats", -1, NAN);
        info->errors = errors;
        return;
    }

    /* cell range, bounds, event, finiteness, group mask */
    for (i = 0; i < AKA_FILM_SLOTS; i++) {
        int cell = (int)slots[i].cell;
        int gr = group_of(cell);
        double x = (double)slots[i].x, y = (double)slots[i].y;
        if (gr < 0) {
            err_msg(&errors, verbose, seed, w, h, "cell out of used range", i, (double)cell);
        } else {
            mask |= (1 << gr);
        }
        if (!(x == x) || !(y == y) || fabs(x) > 1e7 || fabs(y) > 1e7) {
            err_msg(&errors, verbose, seed, w, h, "non-finite position", i, NAN);
        }
        if (x < 36.0 - 1e-3 || x > W - 36.0 + 1e-3) {
            err_msg(&errors, verbose, seed, w, h, "x out of bounds", i, x);
        }
        if (y < 36.0 - 1e-3 || y > H - 36.0 + 1e-3) {
            err_msg(&errors, verbose, seed, w, h, "y out of bounds", i, y);
        }
        if (slots[i].event != 0) {
            err_msg(&errors, verbose, seed, w, h, "event != 0", i, (double)slots[i].event);
        }
    }

    /* fixed story 0..540 */
    homex = (double)slots[0].x;
    homey = (double)slots[0].y;
    if (homex < 0.42 * W - 0.01 || homex > 0.58 * W + 0.01) {
        err_msg(&errors, verbose, seed, w, h, "home.x out of [0.42W,0.58W]", 0, homex);
    }
    if (homey < 0.48 * H - 0.01 || homey > 0.64 * H + 0.01) {
        err_msg(&errors, verbose, seed, w, h, "home.y out of [0.48H,0.64H]", 0, homey);
    }
    for (i = 0; i < 90; i++) {
        int ec = AKA_CELL_LOUNGE + ((i / 4) % AKA_LOUNGE_CELLS);
        if ((int)slots[i].cell != ec)
            err_msg(&errors, verbose, seed, w, h, "lounge fixed cell", i, (double)slots[i].cell);
        if (slots[i].flip != 0)
            err_msg(&errors, verbose, seed, w, h, "lounge fixed flip", i, (double)slots[i].flip);
        if (pdist(&slots[i], &slots[0]) > 1e-3)
            err_msg(&errors, verbose, seed, w, h, "lounge not at home", i, pdist(&slots[i], &slots[0]));
    }
    {
        double diff = (double)slots[177].x - (double)slots[89].x;
        dir = (diff >= 0.0) ? 1 : -1;
        if (fabs(fabs(diff) - 96.0) > 0.05)
            err_msg(&errors, verbose, seed, w, h, "run total displacement != 96*dir", 177, diff);
    }
    runFlip = (dir < 0) ? 1 : 0;
    for (i = 90; i <= 177; i++) {
        int ec = AKA_CELL_RUN + ((i - 90) % AKA_RUN_CELLS);
        double ex = homex + (double)dir * 96.0 * (double)(i - 90 + 1) / 88.0;
        if ((int)slots[i].cell != ec)
            err_msg(&errors, verbose, seed, w, h, "run fixed cell", i, (double)slots[i].cell);
        if ((int)slots[i].flip != runFlip)
            err_msg(&errors, verbose, seed, w, h, "run fixed flip", i, (double)slots[i].flip);
        if (fabs((double)slots[i].x - ex) > 0.03)
            err_msg(&errors, verbose, seed, w, h, "run fixed x", i, (double)slots[i].x - ex);
        if (fabs((double)slots[i].y - homey) > 1e-3)
            err_msg(&errors, verbose, seed, w, h, "run fixed y", i, (double)slots[i].y - homey);
    }
    Sx = (double)slots[177].x;
    Sy = (double)slots[177].y;
    {
        static const int fb[5] = { 178, 253, 325, 385, 505 };
        static const int fe[5] = { 252, 324, 384, 504, 540 };
        static const int fbase[5] = {
            AKA_CELL_SIT, AKA_CELL_SNACK, AKA_CELL_DROWSY,
            AKA_CELL_SLEEP, AKA_CELL_YAWN
        };
        static const int fhold[5] = { 3, 4, 5, 6, 3 };
        static const int fcells[5] = {
            AKA_SIT_CELLS, AKA_SNACK_CELLS, AKA_DROWSY_CELLS,
            AKA_SLEEP_CELLS, AKA_YAWN_CELLS
        };
        int k;
        for (k = 0; k < 5; k++) {
            for (i = fb[k]; i <= fe[k]; i++) {
                int ec = fbase[k] + (((i - fb[k]) / fhold[k]) % fcells[k]);
                if ((int)slots[i].cell != ec)
                    err_msg(&errors, verbose, seed, w, h, "fixed activity cell", i, (double)slots[i].cell);
                if ((int)slots[i].flip != runFlip)
                    err_msg(&errors, verbose, seed, w, h, "fixed activity flip", i, (double)slots[i].flip);
                if (fabs((double)slots[i].x - Sx) > 1e-3 ||
                    fabs((double)slots[i].y - Sy) > 1e-3)
                    err_msg(&errors, verbose, seed, w, h, "fixed activity position", i, (double)slots[i].x - Sx);
            }
        }
    }

    /* home stopped by slot 1776, then lounge through 1799 */
    for (i = 1776; i < AKA_FILM_SLOTS; i++) {
        if (group_of((int)slots[i].cell) != G_LOUNGE)
            err_msg(&errors, verbose, seed, w, h, "slot >=1776 not lounge", i, (double)slots[i].cell);
        if (slots[i].flip != 0)
            err_msg(&errors, verbose, seed, w, h, "slot >=1776 flip != 0", i, (double)slots[i].flip);
        if (fabs((double)slots[i].x - homex) > 1e-3 ||
            fabs((double)slots[i].y - homey) > 1e-3)
            err_msg(&errors, verbose, seed, w, h, "slot >=1776 not at home", i,
                    pdist(&slots[i], &slots[0]));
    }

    /* seam */
    if (slots[1799].cell != slots[0].cell || slots[1799].cell != AKA_CELL_LOUNGE) {
        err_msg(&errors, verbose, seed, w, h, "seam cell != lounge[0]", 1799, (double)slots[1799].cell);
    }
    if (slots[1799].flip != slots[0].flip || slots[1799].flip != 0) {
        err_msg(&errors, verbose, seed, w, h, "seam flip != 0", 1799, (double)slots[1799].flip);
    }
    if (fabs((double)slots[1799].x - (double)slots[0].x) > 1e-3 ||
        fabs((double)slots[1799].y - (double)slots[0].y) > 1e-3) {
        err_msg(&errors, verbose, seed, w, h, "seam position mismatch", 1799,
                pdist(&slots[1799], &slots[0]));
    }

    /* jump segments: 36 slots, exact cell/lift formula, baseY >= 92 */
    i = 0;
    while (i < AKA_FILM_SLOTS) {
        int gr = group_of((int)slots[i].cell);
        if (gr == G_JUMP) {
            int i0 = i;
            double baseY, jx;
            int len, k;
            while (i < AKA_FILM_SLOTS && group_of((int)slots[i].cell) == G_JUMP) i++;
            len = i - i0;
            hopsFound++;
            if (len != 36)
                err_msg(&errors, verbose, seed, w, h, "jump segment length != 36", i0, (double)len);
            baseY = (double)slots[i0].y;
            jx = (double)slots[i0].x;
            if (baseY < 92.0 - 1e-3)
                err_msg(&errors, verbose, seed, w, h, "jump baseY < 92", i0, baseY);
            for (k = 0; k < len && k < 36; k++) {
                int idx = i0 + k;
                int ec = AKA_CELL_JUMP + ((k / 3) % AKA_JUMP_CELLS);
                double ey = baseY;
                if ((int)slots[idx].cell != ec)
                    err_msg(&errors, verbose, seed, w, h, "jump cell", idx, (double)slots[idx].cell);
                if (fabs((double)slots[idx].x - jx) > 1e-3)
                    err_msg(&errors, verbose, seed, w, h, "jump x not constant", idx, (double)slots[idx].x - jx);
                if (k >= 9 && k <= 29) {
                    double t = (double)(k - 9) / 30.0;
                    double T = 0.7;
                    double lift = 0.5 * 900.0 * t * (T - t);
                    ey = baseY - lift;
                }
                if (fabs((double)slots[idx].y - ey) > 0.03)
                    err_msg(&errors, verbose, seed, w, h, "jump lift mismatch", idx,
                            (double)slots[idx].y - ey);
            }
        } else {
            i++;
        }
    }
    if (hopsFound < 1 || hopsFound > 2)
        err_msg(&errors, verbose, seed, w, h, "hops not in [1,2]", -1, (double)hopsFound);
    if (hopsFound != st->hops)
        err_msg(&errors, verbose, seed, w, h, "stats.hops != jump segments", -1, (double)st->hops);

    /* per-slot displacement */
    for (i = 1; i < AKA_FILM_SLOTS; i++) {
        double d = pdist(&slots[i - 1], &slots[i]);
        int bothJump = (group_of((int)slots[i - 1].cell) == G_JUMP &&
                        group_of((int)slots[i].cell) == G_JUMP);
        if (bothJump) {
            if (d > maxJumpStep) maxJumpStep = d;
            if (d > 12.0 + 1e-3)
                err_msg(&errors, verbose, seed, w, h, "jump slot displacement > 12", i, d);
        } else {
            if (d > maxStep) maxStep = d;
            if (d > 1.5 + 1e-4)
                err_msg(&errors, verbose, seed, w, h, "non-jump slot displacement > 1.5", i, d);
        }
    }

    /* flips: rules, no 1-slot jitter, stats */
    for (i = 1; i < AKA_FILM_SLOTS; i++) {
        if (slots[i].flip != slots[i - 1].flip) {
            int prevGr;
            flips++;
            prevGr = group_of((int)slots[i - 1].cell);
            if (i - 1 > 0 && pdist(&slots[i - 1], &slots[i - 2]) > 1e-3)
                err_msg(&errors, verbose, seed, w, h, "flip while moving", i, (double)slots[i].flip);
            if (prevGr == G_STAND) {
                int cnt = 0, j = i - 1;
                while (j >= 0 && group_of((int)slots[j].cell) == G_STAND &&
                       pdist(&slots[j], &slots[i - 1]) <= 1e-3) {
                    cnt++;
                    j--;
                }
                if (cnt < 6)
                    err_msg(&errors, verbose, seed, w, h, "flip after <6 stand slots", i, (double)cnt);
            } else if (prevGr == G_WALK || prevGr == G_TROT || prevGr == G_RUN || prevGr == G_JUMP) {
                err_msg(&errors, verbose, seed, w, h, "flip from moving group", i, (double)prevGr);
            }
        }
    }
    for (i = 1; i < AKA_FILM_SLOTS - 1; i++) {
        if (slots[i].flip != slots[i - 1].flip &&
            slots[i + 1].flip != slots[i].flip) {
            err_msg(&errors, verbose, seed, w, h, "1-slot flip jitter", i, (double)slots[i].flip);
        }
    }
    if (flips != st->flips)
        err_msg(&errors, verbose, seed, w, h, "stats.flips mismatch", -1, (double)st->flips);
    if (flips < 2)
        err_msg(&errors, verbose, seed, w, h, "flips < 2", -1, (double)flips);
    if (st->legs < 2)
        err_msg(&errors, verbose, seed, w, h, "legs < 2", -1, (double)st->legs);

    /* adjacent activity segments must differ (stand >= 12 slots counts) */
    {
        int prevAct = -1;
        i = 0;
        while (i < AKA_FILM_SLOTS) {
            int gr = group_of((int)slots[i].cell);
            int j;
            if (gr == G_SIT || gr == G_SNIFF || gr == G_SCRATCH || gr == G_LOUNGE ||
                gr == G_DROWSY || gr == G_SLEEP || gr == G_SNACK || gr == G_BOW ||
                gr == G_YAWN || gr == G_STAND) {
                j = i;
                while (j < AKA_FILM_SLOTS && group_of((int)slots[j].cell) == gr) j++;
                if (!(gr == G_STAND && (j - i) < 12)) {
                    if (gr == prevAct)
                        err_msg(&errors, verbose, seed, w, h, "adjacent same activity", i, (double)gr);
                    prevAct = gr;
                }
                i = j;
            } else {
                i++;
            }
        }
    }

    /* run near boundary < 30 pt toward that boundary */
    for (i = 1; i < AKA_FILM_SLOTS; i++) {
        if (group_of((int)slots[i].cell) == G_RUN) {
            double dx = (double)slots[i].x - (double)slots[i - 1].x;
            if (dx > 1e-5 && (double)slots[i].x > W - 66.0 + 1e-3)
                err_msg(&errors, verbose, seed, w, h, "run toward right boundary <30", i, (double)slots[i].x);
            if (dx < -1e-5 && (double)slots[i].x < 66.0 - 1e-3)
                err_msg(&errors, verbose, seed, w, h, "run toward left boundary <30", i, (double)slots[i].x);
        }
    }

    /* gait lock: steady walk/trot/run slots where cell advances +1 */
    {
        static const double stride[3] = { 8.5, 10.0, 24.0 };
        for (i = 1; i < AKA_FILM_SLOTS; i++) {
            int g0 = group_of((int)slots[i - 1].cell);
            int g1 = group_of((int)slots[i].cell);
            int cells, cp, ci;
            double d, dp, dn, expected;
            if (g1 > G_RUN || g0 != g1) continue;
            cells = g_cells[g1];
            cp = (int)slots[i - 1].cell - g_base[g1];
            ci = (int)slots[i].cell - g_base[g1];
            if (ci != (cp + 1) % cells) continue;
            if (i < 2 || i + 1 >= AKA_FILM_SLOTS) continue;
            if (group_of((int)slots[i - 2].cell) != g1 ||
                group_of((int)slots[i + 1].cell) != g1) continue;
            d = pdist(&slots[i - 1], &slots[i]);
            dp = pdist(&slots[i - 2], &slots[i - 1]);
            dn = pdist(&slots[i], &slots[i + 1]);
            if (d < 0.01) continue;
            if (fabs(d - dp) > 0.002 || fabs(d - dn) > 0.002) continue;
            expected = stride[g1] / (double)cells;
            gaitSamples[g1]++;
            if (fabs(d - expected) > expected * 0.06 + 1e-4) {
                gaitBad++;
                err_msg(&errors, verbose, seed, w, h, "gait lock displacement off", i, d);
            }
        }
    }

    info->flips = flips;
    info->hops = hopsFound;
    info->legs = st->legs;
    info->maxStep = maxStep;
    info->maxJumpStep = maxJumpStep;
    info->mask = mask;
    info->gaitSamples[0] = gaitSamples[0];
    info->gaitSamples[1] = gaitSamples[1];
    info->gaitSamples[2] = gaitSamples[2];
    info->gaitBad = gaitBad;
    info->errors = errors;
}

static void print_groups(int mask) {
    int g, first = 1;
    for (g = 0; g < G_COUNT; g++) {
        if (mask & (1 << g)) {
            printf("%s%s", first ? "" : ",", g_name[g]);
            first = 0;
        }
    }
}

int main(void) {
    static const int sizes[3][2] = { {402, 874}, {390, 844}, {430, 932} };
    static const uint32_t seeds[6] = {
        0u, 1u, 0x51b4a7e3u, 0xdeadbeefu, 0x12345678u, 0xcafebabeu
    };
    static const uint32_t extraSeeds[7] = {
        0x9e3779b9u, 0x7fffffffu, 0xffffffffu, 0x80000000u,
        0x00c0ffeeu, 0x13579bdfu, 0x2468ace0u
    };
    AkaFilmSlot *slots = (AkaFilmSlot *)malloc(sizeof(AkaFilmSlot) * AKA_FILM_SLOTS);
    int errors = 0;
    int si, s;
    int aggMask[3] = {0, 0, 0};
    int reqMask = (1 << G_WALK) | (1 << G_TROT) | (1 << G_RUN) |
                  (1 << G_SNIFF) | (1 << G_SIT) | (1 << G_SCRATCH) |
                  (1 << G_BOW) | (1 << G_YAWN) | (1 << G_DROWSY) |
                  (1 << G_SLEEP) | (1 << G_LOUNGE);
    long gaitTotal[3] = {0, 0, 0};
    double globalMaxStep = 0.0, globalMaxJump = 0.0;

    if (!slots) { printf("out of memory\n"); return 1; }

    /* invalid argument handling */
    if (AkamugiFilmBuild(1u, 402.0f, 874.0f, NULL, NULL) != 0) {
        printf("FAIL: NULL slots must return 0\n"); errors++;
    }
    if (AkamugiFilmBuild(1u, 159.9f, 500.0f, slots, NULL) != 0) {
        printf("FAIL: W<160 must return 0\n"); errors++;
    }
    if (AkamugiFilmBuild(1u, 500.0f, 159.9f, slots, NULL) != 0) {
        printf("FAIL: H<160 must return 0\n"); errors++;
    }

    for (si = 0; si < 3; si++) {
        int w = sizes[si][0], h = sizes[si][1];
        int sizeMask = 0;
        for (s = 0; s < 6; s++) {
            AkaFilmStats st;
            RunInfo info;
            int ok = AkamugiFilmBuild(seeds[s], (float)w, (float)h, slots, &st);
            if (!ok) {
                printf("FAIL seed=%u %dx%d: AkamugiFilmBuild returned 0\n",
                       seeds[s], w, h);
                errors++;
                continue;
            }
            check_film(seeds[s], w, h, slots, &st, &info, 1);
            errors += info.errors;
            sizeMask |= info.mask;
            aggMask[si] |= info.mask;
            for (int k = 0; k < 3; k++) gaitTotal[k] += info.gaitSamples[k];
            if (info.maxStep > globalMaxStep) globalMaxStep = info.maxStep;
            if (info.maxJumpStep > globalMaxJump) globalMaxJump = info.maxJumpStep;
            printf("seed=%-10u %dx%d ok flips=%d hops=%d legs=%d maxStep=%.3f maxJump=%.3f groups=[",
                   seeds[s], w, h, info.flips, info.hops, info.legs,
                   info.maxStep, info.maxJumpStep);
            print_groups(info.mask);
            printf("]\n");
        }
        if ((sizeMask & reqMask) != reqMask) {
            printf("FAIL %dx%d: 6-seed group coverage missing: ", w, h);
            for (int g = 0; g < G_COUNT; g++) {
                if ((reqMask & (1 << g)) && !(sizeMask & (1 << g)))
                    printf("%s ", g_name[g]);
            }
            printf("\n");
            errors++;
        }
    }

    /* gait lock sample total over the 6-seed matrix */
    {
        long total = gaitTotal[0] + gaitTotal[1] + gaitTotal[2];
        printf("gait lock samples: walk=%ld trot=%ld run=%ld total=%ld (need >=200)\n",
               gaitTotal[0], gaitTotal[1], gaitTotal[2], total);
        if (total < 200) { printf("FAIL: gait lock samples < 200\n"); errors++; }
        if (gaitTotal[0] <= 0 || gaitTotal[1] <= 0 || gaitTotal[2] <= 0) {
            printf("FAIL: gait lock missing a gait sample class\n"); errors++;
        }
    }

    /* extended deterministic seed scan: 520 consecutive + specials, all sizes */
    printf("--- seed scan ---\n");
    for (si = 0; si < 3; si++) {
        int w = sizes[si][0], h = sizes[si][1];
        int failCount = 0, runs = 0;
        long gs[3] = {0, 0, 0};
        int legsMin = 9999, legsMax = 0, flipsMin = 9999, flipsMax = 0;
        int hops1 = 0, hops2 = 0;
        double mStep = 0.0, mJump = 0.0;
        int totalSeeds = 520 + 7;
        for (int idx = 0; idx < totalSeeds; idx++) {
            uint32_t sd = (idx < 520) ? (uint32_t)idx : extraSeeds[idx - 520];
            AkaFilmStats st;
            RunInfo info;
            int ok = AkamugiFilmBuild(sd, (float)w, (float)h, slots, &st);
            runs++;
            if (!ok) {
                printf("SCAN FAIL seed=%u %dx%d returned 0\n", sd, w, h);
                failCount++;
                continue;
            }
            check_film(sd, w, h, slots, &st, &info, 0);
            if (info.errors) {
                printf("SCAN FAIL seed=%u %dx%d errors=%d\n", sd, w, h, info.errors);
                failCount++;
            }
            if (info.legs < legsMin) legsMin = info.legs;
            if (info.legs > legsMax) legsMax = info.legs;
            if (info.flips < flipsMin) flipsMin = info.flips;
            if (info.flips > flipsMax) flipsMax = info.flips;
            if (info.hops == 1) hops1++;
            if (info.hops == 2) hops2++;
            if (info.maxStep > mStep) mStep = info.maxStep;
            if (info.maxJumpStep > mJump) mJump = info.maxJumpStep;
            for (int k = 0; k < 3; k++) gs[k] += info.gaitSamples[k];
        }
        printf("scan %dx%d: seeds=%d fail=%d legs=[%d,%d] flips=[%d,%d] hops1=%d hops2=%d maxStep=%.3f maxJump=%.3f gaitSamples=%ld/%ld/%ld\n",
               w, h, runs, failCount, legsMin, legsMax, flipsMin, flipsMax,
               hops1, hops2, mStep, mJump, gs[0], gs[1], gs[2]);
        errors += failCount;
    }

    /* extra legal size sanity (must always return 1) */
    {
        AkaFilmStats st;
        if (AkamugiFilmBuild(0u, 160.0f, 160.0f, slots, &st) != 1) {
            printf("FAIL: 160x160 must return 1\n"); errors++;
        }
        if (AkamugiFilmBuild(0x9e3779b9u, 402.0f, 874.0f, slots, NULL) != 1) {
            printf("FAIL: stats==NULL must still return 1\n"); errors++;
        }
    }

    printf("global maxStep(non-jump)=%.3f maxJumpStep=%.3f\n", globalMaxStep, globalMaxJump);
    if (errors) {
        printf("AKAMUGI CHECK FAILED errors=%d\n", errors);
        free(slots);
        return 1;
    }
    printf("AKAMUGI CHECK PASS\n");
    free(slots);
    return 0;
}
