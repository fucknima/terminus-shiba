/* akamugi_check.c — assertions for the Akamugi v7.2 90 s film (header-only sim)
 * build: clang -O2 -I demo/app/remotecall tools/akamugi_check.c -lm
 *        gcc   -O2 -I demo/app/remotecall tools/akamugi_check.c -lm
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "akamugi_film.h"

enum {
    G_WALK = 0,
    G_TROT = 1,
    G_RUN = 2,
    G_JUMP = 3,
    G_SIT = 4,
    G_STAND = 5,
    G_SNIFF = 6,
    G_SCRATCH = 7,
    G_LOUNGE = 8,
    G_DROWSY = 9,
    G_SLEEP = 10,
    G_SNACK = 11,
    G_BOW = 12,
    G_YAWN = 13,
    G_PET = 14,
    G_BEG = 15,
    G_WAVE = 16,
    G_SMILE = 17,
    G_TILT = 18,
    G_LICK = 19,
    G_SIT_DOWN = 20,
    G_SIT_UP = 21,
    G_LIE_DOWN = 22,
    G_LIE_UP = 23,
    G_WAKE = 24,
    G_T_SIT_SCRATCH = 25,
    G_T_SCRATCH_SIT = 26,
    G_T_SIT_PET = 27,
    G_T_PET_SIT = 28,
    G_T_SIT_TILT = 29,
    G_T_TILT_SIT = 30,
    G_T_SIT_BEG = 31,
    G_T_BEG_SIT = 32,
    G_T_SIT_WAVE = 33,
    G_T_WAVE_SIT = 34,
    G_T_SIT_SMILE = 35,
    G_T_SMILE_SIT = 36,
    G_T_SIT_LICK = 37,
    G_T_LICK_SIT = 38,
    G_T_LOUNGE_YAWN = 39,
    G_T_YAWN_DROWSY = 40,
    G_T_DROWSY_SLEEP = 41,
    G_T_SLEEP_WAKE = 42,
    G_T_WAKE_LOUNGE = 43,
    G_T_STAND_SNIFF = 44,
    G_T_SNIFF_STAND = 45,
    G_T_STAND_BOW = 46,
    G_T_BOW_STAND = 47,
    G_COUNT = AKA_GRP_COUNT
};
static const int g_base[G_COUNT] = {
    0, 16, 28, 40, 52, 60, 68, 76, 80, 88, 92, 96,
    102, 106, 110, 114, 118, 122, 126, 130, 134, 138, 142, 146,
    150, 154, 156, 158, 160, 162, 164, 166, 168, 170, 172, 174,
    176, 178, 180, 182, 184, 186, 188, 190, 192, 194, 196, 198,
};
static const int g_cells[G_COUNT] = {
    16, 12, 12, 12, 8, 8, 8, 4, 8, 4, 4, 6,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
};
/* v7.23 gaits: stride locked to planted-foot travel over 16/12/12 frame cycles (hold 1) */
static const double g_stride[3] = { 12.0 / 0.62, 14.0 / 0.46, 16.0 / 0.30 };
static const int g_cycle[3] = { 16, 12, 12 };

static int group_of(int cell) {
    int g;
    if (cell < 0 || cell >= AKA_CELLS_USED) return -1;
    for (g = 0; g < G_COUNT; g++) {
        if (cell >= g_base[g] && cell < g_base[g] + g_cells[g]) return g;
    }
    return -1;
}

static int is_moving_grp(int g) { return g >= G_WALK && g <= G_JUMP; }
static int is_gait_grp(int g) { return g >= G_WALK && g <= G_RUN; }
static int is_activity_grp(int g) {
    return (g == G_SIT) || (g >= G_SNIFF && g <= G_T_BOW_STAND);
}

static double pdist(const AkaFilmSlot *a, const AkaFilmSlot *b) {
    double dx = (double)a->x - (double)b->x;
    double dy = (double)a->y - (double)b->y;
    return sqrt(dx * dx + dy * dy);
}

enum {
    BK_SIT = AKA_BLK_SIT, BK_GROOM = AKA_BLK_GROOM, BK_PET = AKA_BLK_PET,
    BK_TILT = AKA_BLK_TILT, BK_BEG = AKA_BLK_BEG, BK_WAVE = AKA_BLK_WAVE,
    BK_SMILE = AKA_BLK_SMILE, BK_LICK = AKA_BLK_LICK, BK_SNIFF = AKA_BLK_SNIFF,
    BK_SCRATCH = AKA_BLK_SCRATCH, BK_LOUNGE = AKA_BLK_LOUNGE,
    BK_LAZE = AKA_BLK_LAZE, BK_SNACK = AKA_BLK_SNACK, BK_BOW = AKA_BLK_BOW,
    BK_SLEEP = AKA_BLK_SLEEP, BK_COUNT = AKA_BLK_COUNT
};

typedef struct {
    int start, end, kind;
    double x, y;
} BlockRec;

typedef struct {
    int flips, hops, legs, blocks;
    double maxStep, maxJumpStep;
    double coverX, coverY;
    int zones;
    int gaitSamples[3];
    int gaitSlots[3];
    int gaitBad;
    int kindMask;
    char seq[96];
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

static int classify_block(const AkaFilmSlot *slots, int a, int b, int *outKind) {
    return aka_classify_block(slots, a, b, outKind);
}

static void check_block_cells(const AkaFilmSlot *slots, int a, int b, int kind,
                              int *errors, int verbose, uint32_t seed, int w, int h) {
    const AkaBlkDef *d;
    int si, pos = a;
    if (kind < 0 || kind >= BK_COUNT) return;
    d = &aka_blk_def[kind];
    for (si = 0; si < d->nseg; si++) {
        int g = d->seg[si].group, n = d->seg[si].slots, k;
        int hold = aka_grp_hold[g];
        for (k = 0; k < n && pos + k < b; k++) {
            int ec = aka_grp_def[g].base + ((k / hold) % aka_grp_def[g].cells);
            if ((int)slots[pos + k].cell != ec)
                err_msg(errors, verbose, seed, w, h, "block cell pattern", pos + k, (double)slots[pos + k].cell);
        }
        pos += n;
    }
}

static void check_film(uint32_t seed, int w, int h,
                       const AkaFilmSlot *slots, const AkaFilmStats *st,
                       RunInfo *info, int verbose) {
    const double W = (double)w, H = (double)h;
    int errors = 0;
    int i;
    double homex, homey;
    int flips = 0, hopsFound = 0;
    double maxStep = 0.0, maxJumpStep = 0.0;
    int gaitSamples[3] = {0, 0, 0};
    int gaitSlots[3] = {0, 0, 0};
    int gaitBad = 0;
    BlockRec recs[10];
    int nrec = 0;

    memset(info, 0, sizeof(*info));
    info->seq[0] = 0;
    if (!slots || !st) {
        err_msg(&errors, verbose, seed, w, h, "null slots/stats", -1, NAN);
        info->errors = errors;
        return;
    }

    /* per-slot validity + bounds */
    for (i = 0; i < AKA_FILM_SLOTS; i++) {
        int cell = (int)slots[i].cell;
        int gr = group_of(cell);
        double x = (double)slots[i].x, y = (double)slots[i].y;
        if (cell < 0 || cell >= AKA_CELLS_USED)
            err_msg(&errors, verbose, seed, w, h, "cell >= used", i, (double)cell);
        if (gr < 0)
            err_msg(&errors, verbose, seed, w, h, "cell out of used range", i, (double)cell);
        if (gr >= G_WALK && gr <= G_RUN) gaitSlots[gr]++;
        if (!(x == x) || !(y == y) || fabs(x) > 1e7 || fabs(y) > 1e7)
            err_msg(&errors, verbose, seed, w, h, "non-finite position", i, NAN);
        if (x < 36.0 - 1e-3 || x > W - 36.0 + 1e-3)
            err_msg(&errors, verbose, seed, w, h, "x out of bounds", i, x);
        if (y < 36.0 - 1e-3 || y > H - 36.0 + 1e-3)
            err_msg(&errors, verbose, seed, w, h, "y out of bounds", i, y);
        if (slots[i].event != 0)
            err_msg(&errors, verbose, seed, w, h, "event != 0", i, (double)slots[i].event);
    }

    /* opening lounge 0..89 @ home */
    homex = (double)slots[0].x;
    homey = aka_logical_y(&slots[0]);
    if (homex < 0.20 * W - 0.02 || homex > 0.80 * W + 0.02)
        err_msg(&errors, verbose, seed, w, h, "home.x out of [0.20W,0.80W]", 0, homex);
    if (homey < 0.30 * H - 0.02 || homey > 0.75 * H + 0.02)
        err_msg(&errors, verbose, seed, w, h, "home.y out of [0.30H,0.75H]", 0, homey);
    if (slots[0].cell != AKA_CELL_LOUNGE)
        err_msg(&errors, verbose, seed, w, h, "slot0 cell != LOUNGE", 0, (double)slots[0].cell);
    for (i = 0; i < 90; i++) {
        int ec = AKA_CELL_LOUNGE + ((i / aka_grp_hold[G_LOUNGE]) % AKA_LOUNGE_CELLS);
        if ((int)slots[i].cell != ec)
            err_msg(&errors, verbose, seed, w, h, "opening lounge cell", i, (double)slots[i].cell);
        if (slots[i].flip != 0)
            err_msg(&errors, verbose, seed, w, h, "opening lounge flip", i, (double)slots[i].flip);
        if (pdist(&slots[i], &slots[0]) > 1e-3)
            err_msg(&errors, verbose, seed, w, h, "opening lounge not at home", i, pdist(&slots[i], &slots[0]));
    }
    for (i = 90; i < 90 + AKA_SETTLE_SLOTS; i++) {
        if (group_of((int)slots[i].cell) != G_STAND)
            err_msg(&errors, verbose, seed, w, h, "opening stand bridge not stand", i, (double)slots[i].cell);
    }

    /* seam */
    if (slots[AKA_FILM_SLOTS - 1].cell != AKA_CELL_LOUNGE)
        err_msg(&errors, verbose, seed, w, h, "seam cell != lounge[0]", AKA_FILM_SLOTS - 1, (double)slots[AKA_FILM_SLOTS - 1].cell);
    if (slots[AKA_FILM_SLOTS - 1].cell != slots[0].cell)
        err_msg(&errors, verbose, seed, w, h, "seam cell != slot0", AKA_FILM_SLOTS - 1, (double)slots[AKA_FILM_SLOTS - 1].cell);
    if (slots[AKA_FILM_SLOTS - 1].flip != slots[0].flip || slots[AKA_FILM_SLOTS - 1].flip != 0)
        err_msg(&errors, verbose, seed, w, h, "seam flip != 0", AKA_FILM_SLOTS - 1, (double)slots[AKA_FILM_SLOTS - 1].flip);
    if (fabs((double)slots[AKA_FILM_SLOTS - 1].x - homex) > 1e-3 ||
        fabs(aka_logical_y(&slots[AKA_FILM_SLOTS - 1]) - homey) > 1e-3)
        err_msg(&errors, verbose, seed, w, h, "seam position mismatch", AKA_FILM_SLOTS - 1,
                pdist(&slots[AKA_FILM_SLOTS - 1], &slots[0]));

    /* tail: activity at home, flip 0, >=A_SETTLE stand before; final lounge
     * suffix ends at the seam cell with the phase aligned to the opening. */
    {
        int j = AKA_FILM_SLOTS - 1, ts, ls, off;
        while (j >= 0 && is_activity_grp(group_of((int)slots[j].cell))) j--;
        ts = j + 1;
        if (AKA_FILM_SLOTS - ts < 4)
            err_msg(&errors, verbose, seed, w, h, "tail too short", ts, (double)(AKA_FILM_SLOTS - ts));
        for (i = 0; i < AKA_SETTLE_SLOTS; i++) {
            if (ts - 1 - i < 0 || group_of((int)slots[ts - 1 - i].cell) != G_STAND)
                err_msg(&errors, verbose, seed, w, h, "tail stand bridge too short", ts - 1 - i, -1.0);
        }
        for (i = ts; i < AKA_FILM_SLOTS; i++) {
            if (slots[i].flip != 0)
                err_msg(&errors, verbose, seed, w, h, "tail flip != 0", i, (double)slots[i].flip);
            if (fabs((double)slots[i].x - homex) > 1e-3 ||
                fabs(aka_logical_y(&slots[i]) - homey) > 1e-3)
                err_msg(&errors, verbose, seed, w, h, "tail not at home", i, pdist(&slots[i], &slots[0]));
        }
        ls = AKA_FILM_SLOTS - 1;
        while (ls >= ts && group_of((int)slots[ls].cell) == G_LOUNGE) ls--;
        ls++;
        if (AKA_FILM_SLOTS - ls < 4)
            err_msg(&errors, verbose, seed, w, h, "tail lounge suffix too short", ls, (double)(AKA_FILM_SLOTS - ls));
        off = aka_tail_offset(AKA_FILM_SLOTS - ls);
        for (i = ls; i < AKA_FILM_SLOTS; i++) {
            int k = i - ls;
            int ec = AKA_CELL_LOUNGE + (((k + off) / aka_grp_hold[G_LOUNGE]) % AKA_LOUNGE_CELLS);
            if ((int)slots[i].cell != ec) {
                err_msg(&errors, verbose, seed, w, h, "tail lounge cell pattern", i, (double)slots[i].cell);
                break;
            }
        }
        if (ls > ts) {
            static const int want_g[10] = {
                G_LOUNGE, G_T_LOUNGE_YAWN, G_YAWN, G_T_YAWN_DROWSY,
                G_DROWSY, G_T_DROWSY_SLEEP, G_SLEEP, G_T_SLEEP_WAKE,
                G_WAKE, G_T_WAKE_LOUNGE
            };
            static const int want_n[10] = { 36, 4, 40, 4, 30, 4, -1, 4, 30, 4 };
            int p = ts, q = 0;
            if (group_of((int)slots[p].cell) == G_LIE_DOWN) {
                int e = p;
                while (e < ls && group_of((int)slots[e].cell) == G_LIE_DOWN) e++;
                if (e - p != AKA_LIE_TRANS_SLOTS)
                    err_msg(&errors, verbose, seed, w, h, "tail lie-down transition length", p, (double)(e - p));
                p = e;
            }
            while (q < 10 && p < ls) {
                int e = p;
                if (p >= ls || group_of((int)slots[p].cell) != want_g[q]) {
                    err_msg(&errors, verbose, seed, w, h, "tail sleep program group", p, (double)(p < ls ? group_of((int)slots[p].cell) : -1));
                    break;
                }
                while (e < ls && group_of((int)slots[e].cell) == want_g[q]) e++;
                if (want_n[q] >= 0) {
                    if (e - p != want_n[q])
                        err_msg(&errors, verbose, seed, w, h, "tail sleep program length", p, (double)(e - p));
                } else if (e - p < 48 || ((e - p) % 48) != 0) {
                    err_msg(&errors, verbose, seed, w, h, "tail sleep length", p, (double)(e - p));
                }
                p = e; q++;
            }
            if (p != ls)
                err_msg(&errors, verbose, seed, w, h, "tail sleep program extra slots", p, (double)(ls - p));
        }
    }

    /* jumps: 36 slots, cells, linear baseline + lift, baseY>=92, gait speed */
    i = 0;
    while (i < AKA_FILM_SLOTS) {
        int gr = group_of((int)slots[i].cell);
        if (gr == G_JUMP) {
            int i0 = i, len, k;
            double x0, y0, vx, vy, vmag;
            while (i < AKA_FILM_SLOTS && group_of((int)slots[i].cell) == G_JUMP) i++;
            len = i - i0;
            hopsFound++;
            if (len != 36)
                err_msg(&errors, verbose, seed, w, h, "jump segment length != 36", i0, (double)len);
            if (i0 <= 0 || i >= AKA_FILM_SLOTS)
                err_msg(&errors, verbose, seed, w, h, "jump not mid-leg", i0, -1.0);
            if (i0 > 0 && !is_gait_grp(group_of((int)slots[i0 - 1].cell)))
                err_msg(&errors, verbose, seed, w, h, "jump start not after gait", i0 - 1, (double)group_of((int)slots[i0 - 1].cell));
            if (i < AKA_FILM_SLOTS && !is_gait_grp(group_of((int)slots[i].cell)))
                err_msg(&errors, verbose, seed, w, h, "jump end not before gait", i, (double)group_of((int)slots[i].cell));
            {
                int a = i0, b = i;
                while (a > 0 && is_moving_grp(group_of((int)slots[a - 1].cell))) a--;
                while (b < AKA_FILM_SLOTS && is_moving_grp(group_of((int)slots[b].cell))) b++;
                if (b - a < 90)
                    err_msg(&errors, verbose, seed, w, h, "jump leg < 90 slots", i0, (double)(b - a));
            }
            x0 = (double)slots[i0].x; y0 = (double)slots[i0].y;
            vx = (double)slots[i0 + 1].x - x0;
            vy = (double)slots[i0 + 1].y - y0;
            vmag = sqrt(vx * vx + vy * vy);
            if (i0 > 0) {
                int gp = group_of((int)slots[i0 - 1].cell);
                if (is_gait_grp(gp)) {
                    double expect = g_stride[gp] / (double)g_cycle[gp];
                    if (fabs(vmag - expect) > 0.05)
                        err_msg(&errors, verbose, seed, w, h, "jump speed != gait cruise", i0, vmag - expect);
                }
            }
            for (k = 0; k < len && k < 36; k++) {
                int idx = i0 + k;
                int ec = AKA_CELL_JUMP + ((k / 3) % AKA_JUMP_CELLS);
                double ex = x0 + vx * (double)k;
                double ey = y0 + vy * (double)k;
                double by = ey;
                if ((int)slots[idx].cell != ec)
                    err_msg(&errors, verbose, seed, w, h, "jump cell", idx, (double)slots[idx].cell);
                if (by < 92.0 - 0.05)
                    err_msg(&errors, verbose, seed, w, h, "jump baseY < 92", idx, by);
                if (k >= 9 && k <= 29) {
                    double t = (double)(k - 9) / 30.0;
                    double T = 0.7;
                    double lift = 0.5 * 900.0 * t * (T - t);
                    ey -= lift;
                }
                if (fabs((double)slots[idx].x - ex) > 0.08)
                    err_msg(&errors, verbose, seed, w, h, "jump x linear mismatch", idx, (double)slots[idx].x - ex);
                if (fabs((double)slots[idx].y - ey) > 0.08)
                    err_msg(&errors, verbose, seed, w, h, "jump lift mismatch", idx, (double)slots[idx].y - ey);
            }
        } else {
            i++;
        }
    }
    if (hopsFound < 1 || hopsFound > 2)
        err_msg(&errors, verbose, seed, w, h, "hops not in [1,2]", -1, (double)hopsFound);
    if (hopsFound != st->hops)
        err_msg(&errors, verbose, seed, w, h, "stats.hops != jump segments", -1, (double)st->hops);

    /* per-slot displacement (logical ground position: pose ground shifts excluded) */
    for (i = 1; i < AKA_FILM_SLOTS; i++) {
        double dx = (double)slots[i].x - (double)slots[i - 1].x;
        double dy = aka_logical_y(&slots[i]) - aka_logical_y(&slots[i - 1]);
        double d = sqrt(dx * dx + dy * dy);
        int bothJump = (group_of((int)slots[i - 1].cell) == G_JUMP &&
                        group_of((int)slots[i].cell) == G_JUMP);
        if (bothJump) {
            if (d > maxJumpStep) maxJumpStep = d;
            if (d > 16.0 + 1e-3)
                err_msg(&errors, verbose, seed, w, h, "jump slot displacement > 16", i, d);
        } else {
            if (d > maxStep) maxStep = d;
            if (d > 4.5 + 1e-3)
                err_msg(&errors, verbose, seed, w, h, "non-jump slot displacement > 4.5", i, d);
        }
    }

    /* flips */
    for (i = 1; i < AKA_FILM_SLOTS; i++) {
        if (slots[i].flip != slots[i - 1].flip) {
            int gcur = group_of((int)slots[i].cell);
            int gprev = group_of((int)slots[i - 1].cell);
            flips++;
            if (gcur != G_STAND) {
                if (!(is_moving_grp(gcur) && !is_moving_grp(gprev)))
                    err_msg(&errors, verbose, seed, w, h, "flip not at stand/leg-first", i, (double)slots[i].flip);
            }
        }
    }
    for (i = 1; i < AKA_FILM_SLOTS - 1; i++) {
        if (slots[i].flip != slots[i - 1].flip &&
            slots[i + 1].flip != slots[i].flip)
            err_msg(&errors, verbose, seed, w, h, "1-slot flip jitter", i, (double)slots[i].flip);
    }
    if (flips != st->flips)
        err_msg(&errors, verbose, seed, w, h, "stats.flips mismatch", -1, (double)st->flips);
    if (flips < 2)
        err_msg(&errors, verbose, seed, w, h, "flips < 2", -1, (double)flips);

    /* blocks (activity runs flanked by stand, excluding opening & tail) */
    i = 0;
    while (i < AKA_FILM_SLOTS) {
        int gr = group_of((int)slots[i].cell);
        if (is_activity_grp(gr)) {
            int j = i, b, kind = -1;
            while (j < AKA_FILM_SLOTS && is_activity_grp(group_of((int)slots[j].cell))) j++;
            if (i > 0 && j < AKA_FILM_SLOTS) {
                if (i < 3 || j + 3 > AKA_FILM_SLOTS) {
                    err_msg(&errors, verbose, seed, w, h, "activity block near edge", i, -1.0);
                } else {
                    for (b = 1; b <= 3; b++) {
                        if (group_of((int)slots[i - b].cell) != G_STAND)
                            err_msg(&errors, verbose, seed, w, h, "block missing pre-stand >=3", i - b, (double)group_of((int)slots[i - b].cell));
                        if (group_of((int)slots[j + b - 1].cell) != G_STAND)
                            err_msg(&errors, verbose, seed, w, h, "block missing post-stand >=3", j + b - 1, (double)group_of((int)slots[j + b - 1].cell));
                    }
                }
                if (!classify_block(slots, i, j, &kind)) {
                    err_msg(&errors, verbose, seed, w, h, "bad block kind/duration", i, (double)(j - i));
                    kind = -1;
                } else {
                    check_block_cells(slots, i, j, kind, &errors, verbose, seed, w, h);
                }
                {
                    double bx = (double)slots[i].x, by = aka_logical_y(&slots[i]);
                    int k;
                    for (k = i; k < j; k++) {
                        if (fabs((double)slots[k].x - bx) > 1e-3 ||
                            fabs(aka_logical_y(&slots[k]) - by) > 1e-3)
                            err_msg(&errors, verbose, seed, w, h, "block moves", k,
                                    fabs(aka_logical_y(&slots[k]) - by));
                        if (slots[k].flip != slots[i].flip)
                            err_msg(&errors, verbose, seed, w, h, "block flip changes", k, (double)slots[k].flip);
                    }
                }
                if (nrec < 10) {
                    recs[nrec].start = i; recs[nrec].end = j;
                    recs[nrec].kind = kind;
                    recs[nrec].x = (double)slots[i].x;
                    recs[nrec].y = aka_logical_y(&slots[i]);
                    nrec++;
                }
            } else {
                if (i == 0) {
                    if (j != 90)
                        err_msg(&errors, verbose, seed, w, h, "opening activity run != 90", i, (double)j);
                } else {
                    int g0 = group_of((int)slots[i].cell);
                    if (g0 != G_LOUNGE && g0 != G_LIE_DOWN)
                        err_msg(&errors, verbose, seed, w, h, "tail activity not lounge/lie-down", i, (double)gr);
                }
            }
            i = j;
        } else {
            i++;
        }
    }
    if (nrec < 5)
        err_msg(&errors, verbose, seed, w, h, "action blocks < 5", -1, (double)nrec);
    {
        int prevSame[BK_COUNT], k, b;
        for (k = 0; k < BK_COUNT; k++) prevSame[k] = -1;
        for (i = 0; i < nrec; i++) {
            int kd = recs[i].kind;
            if (i > 0 && kd >= 0 && kd == recs[i - 1].kind)
                err_msg(&errors, verbose, seed, w, h, "adjacent same block kind", recs[i].start, (double)kd);
            for (b = 0; b < i; b++) {
                double dx = recs[i].x - recs[b].x;
                double dy = recs[i].y - recs[b].y;
                double d = sqrt(dx * dx + dy * dy);
                if (d < 60.0 - 1e-3)
                    err_msg(&errors, verbose, seed, w, h, "block stops < 60 pt apart", recs[i].start, d);
            }
            if (kd >= 0) {
                if (prevSame[kd] >= 0) {
                    int pe = recs[prevSame[kd]].end;
                    if (recs[i].start - pe < 750)
                        err_msg(&errors, verbose, seed, w, h, "same action cooldown < 750", recs[i].start, (double)(recs[i].start - pe));
                }
                prevSame[kd] = i;
            }
            if (kd >= 0 && aka_blk_def[kd].once) {
                int c = 0;
                for (b = 0; b < nrec; b++) if (recs[b].kind == kd) c++;
                if (c > 1)
                    err_msg(&errors, verbose, seed, w, h, "sleep/snack used > 1", recs[i].start, (double)c);
            }
            {
                char ch = '?';
                switch (kd) {
                case BK_SIT: ch = 'S'; break;
                case BK_GROOM: ch = 'G'; break;
                case BK_PET: ch = 'P'; break;
                case BK_TILT: ch = 'T'; break;
                case BK_BEG: ch = 'B'; break;
                case BK_WAVE: ch = 'W'; break;
                case BK_SMILE: ch = 'm'; break;
                case BK_LICK: ch = 'l'; break;
                case BK_SNIFF: ch = 'n'; break;
                case BK_SCRATCH: ch = 'x'; break;
                case BK_LOUNGE: ch = 'L'; break;
                case BK_LAZE: ch = 'd'; break;
                case BK_SNACK: ch = 'k'; break;
                case BK_BOW: ch = 'b'; break;
                case BK_SLEEP: ch = 'z'; break;
                default: break;
                }
                {
                    size_t L = strlen(info->seq);
                    if (L + 1 < sizeof(info->seq)) {
                        info->seq[L] = ch;
                        info->seq[L + 1] = 0;
                    }
                }
            }
        }
    }

    /* moving spans: legs count, roam leg distance 80..480, straight line, return to home */
    {
        int mseg = 0, lastA = -1, lastB = -1, inMove = 0, a = 0;
        for (i = 0; i < AKA_FILM_SLOTS; i++) {
            int mv = is_moving_grp(group_of((int)slots[i].cell));
            if (mv && !inMove) { a = i; inMove = 1; }
            else if (!mv && inMove) {
                mseg++;
                lastA = a; lastB = i;
                inMove = 0;
            }
        }
        if (inMove) { mseg++; lastA = a; lastB = AKA_FILM_SLOTS; }
        if (st->legs < 5 || st->legs > 8)
            err_msg(&errors, verbose, seed, w, h, "legs not in [5,8]", -1, (double)st->legs);
        if (mseg != st->legs + 1)
            err_msg(&errors, verbose, seed, w, h, "moving spans != legs+1", -1, (double)mseg);
        {
            int span = 0;
            for (i = 0; i < AKA_FILM_SLOTS; ) {
                int g = group_of((int)slots[i].cell);
                int j, isLast;
                if (!is_moving_grp(g)) { i++; continue; }
                j = i;
                while (j < AKA_FILM_SLOTS && is_moving_grp(group_of((int)slots[j].cell))) j++;
                span++;
                isLast = (j == lastB && i == lastA);
                if (i <= 0 || j >= AKA_FILM_SLOTS) {
                    err_msg(&errors, verbose, seed, w, h, "moving span at edge", i, -1.0);
                } else if (isLast) {
                    if (fabs((double)slots[j].x - homex) > 0.02 ||
                        fabs((double)slots[j].y - homey) > 0.02)
                        err_msg(&errors, verbose, seed, w, h, "return leg end != home", j, pdist(&slots[j], &slots[0]));
                } else {
                    double d = pdist(&slots[i - 1], &slots[j]);
                    int gspan = -1;
                    if (d < 80.0 - 0.05 || d > 480.0 + 0.05)
                        err_msg(&errors, verbose, seed, w, h, "roam leg distance not 80..480", i, d);
                    {
                        int k;
                        for (k = i; k < j; k++) {
                            int gg = group_of((int)slots[k].cell);
                            if (!is_gait_grp(gg)) continue;
                            if (gspan < 0) gspan = gg;
                            else if (gspan != gg)
                                err_msg(&errors, verbose, seed, w, h, "mixed gait in leg", k, (double)gg);
                        }
                        if (gspan >= 0) {
                            int eg = (d < 150.0) ? G_WALK : ((d <= 320.0) ? G_TROT : G_RUN);
                            if (gspan != eg)
                                err_msg(&errors, verbose, seed, w, h, "gait mismatch with distance", i, (double)gspan);
                        }
                    }
                    {
                        double ox = (double)slots[i - 1].x, oy = (double)slots[i - 1].y;
                        double tx = (double)slots[j].x, ty = (double)slots[j].y;
                        double L = sqrt((tx - ox) * (tx - ox) + (ty - oy) * (ty - oy));
                        int k;
                        if (L > 0.01) {
                            for (k = i; k < j; k++) {
                                if (group_of((int)slots[k].cell) == G_JUMP) continue;
                                {
                                    double px = (double)slots[k].x - ox;
                                    double py = (double)slots[k].y - oy;
                                    double cross = fabs(px * (ty - oy) - py * (tx - ox)) / L;
                                    if (cross > 0.8)
                                        err_msg(&errors, verbose, seed, w, h, "leg path not straight", k, cross);
                                }
                            }
                        }
                    }
                }
                i = j;
            }
            (void)span;
        }
    }

    /* gait lock: steady gait slots where cell advances +1 must match stride/cycle */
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
        expected = g_stride[g1] / (double)cells;
        gaitSamples[g1]++;
        if (fabs(d - expected) > expected * 0.06 + 1e-4) {
            gaitBad++;
            err_msg(&errors, verbose, seed, w, h, "gait lock displacement off", i, d);
        }
    }

    /* full screen coverage */
    {
        double xmin = 1e18, xmax = -1e18, ymin = 1e18, ymax = -1e18;
        double cw = (W - 72.0) / 3.0, ch = (H - 72.0) / 2.0;
        int zmask = 0;
        if (cw < 1.0) cw = 1.0;
        if (ch < 1.0) ch = 1.0;
        for (i = 0; i < AKA_FILM_SLOTS; i++) {
            double x = (double)slots[i].x, y = aka_logical_y(&slots[i]);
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
        info->coverX = (xmax - xmin) / (W - 72.0);
        info->coverY = (ymax - ymin) / (H - 72.0);
        info->zones = 0;
        for (i = 0; i < 6; i++) if (zmask & (1 << i)) info->zones++;
        if (info->coverX < 0.8 - 0.002)
            err_msg(&errors, verbose, seed, w, h, "x coverage < 0.8(W-72)", -1, info->coverX);
        if (info->coverY < 0.7 - 0.002)
            err_msg(&errors, verbose, seed, w, h, "y coverage < 0.7(H-72)", -1, info->coverY);
        if (info->zones < 4)
            err_msg(&errors, verbose, seed, w, h, "6-zone coverage < 4", -1, (double)info->zones);
    }

    info->flips = flips;
    info->hops = hopsFound;
    info->legs = st->legs;
    info->blocks = nrec;
    info->maxStep = maxStep;
    info->maxJumpStep = maxJumpStep;
    info->gaitSamples[0] = gaitSamples[0];
    info->gaitSamples[1] = gaitSamples[1];
    info->gaitSamples[2] = gaitSamples[2];
    info->gaitSlots[0] = gaitSlots[0];
    info->gaitSlots[1] = gaitSlots[1];
    info->gaitSlots[2] = gaitSlots[2];
    info->gaitBad = gaitBad;
    info->errors = errors;
}

int main(void) {
    static const int sizes[3][2] = { {402, 874}, {390, 844}, {430, 932} };
    static const uint32_t seeds[6] = {
        0u, 1u, 0x51b4a7e3u, 0xdeadbeefu, 0x12345678u, 0xcafebabeu
    };
    static const uint32_t extraSeeds[7] = {
        0x9e3779b9u, 0x51b4a7e3u, 0xdeadbeefu, 0x12345678u,
        0xcafebabeu, 0xffffffffu, 0x7fffffffu
    };
    static const char *szname[3] = { "402x874", "390x844", "430x932" };
    AkaFilmSlot *slots = (AkaFilmSlot *)malloc(sizeof(AkaFilmSlot) * AKA_FILM_SLOTS);
    int errors = 0;
    int si, s;
    long gaitTotal[3] = { 0, 0, 0 };
    long gaitSlotTotal[3] = { 0, 0, 0 };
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
    if (AkamugiFilmBuild(1u, 160.0f, 160.0f, slots, NULL) != 1) {
        printf("FAIL: 160x160 must return 1\n"); errors++;
    }
    if (AkamugiFilmBuild(0x9e3779b9u, 402.0f, 874.0f, slots, NULL) != 1) {
        printf("FAIL: stats==NULL must still return 1\n"); errors++;
    }

    printf("AKA_FILM_SLOTS=%d duration=%.1f s\n", AKA_FILM_SLOTS, AKA_FILM_DURATION);

    /* v7.20 layout + gait constants (must match tools/akamugi_cells.json) */
    {
        static const int want_base[G_COUNT] = {
    0, 16, 28, 40, 52, 60, 68, 76, 80, 88, 92, 96,
    102, 106, 110, 114, 118, 122, 126, 130, 134, 138, 142, 146,
    150, 154, 156, 158, 160, 162, 164, 166, 168, 170, 172, 174,
    176, 178, 180, 182, 184, 186, 188, 190, 192, 194, 196, 198,
        };
        static const int want_cells[G_COUNT] = {
    16, 12, 12, 12, 8, 8, 8, 4, 8, 4, 4, 6,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
        };
        static const double want_ratio[3] = { 12.0 / 0.62 / 16.0, 14.0 / 0.46 / 12.0, 16.0 / 0.30 / 12.0 };
        static const double want_speed[3] = { 12.0 / 0.62 * 30.0 / 16.0, 14.0 / 0.46 * 30.0 / 12.0, 16.0 / 0.30 * 30.0 / 12.0 };
        int k, bad = 0;
        if (AKA_CELLS_USED != 200) { printf("FAIL: AKA_CELLS_USED=%d != 200\n", AKA_CELLS_USED); errors++; bad = 1; }
        for (k = 0; k < G_COUNT; k++) {
            if (g_base[k] != want_base[k] || g_cells[k] != want_cells[k]) {
                printf("FAIL: group %d base/cells %d/%d != %d/%d\n",
                       k, g_base[k], g_cells[k], want_base[k], want_cells[k]);
                errors++; bad = 1;
            }
        }
        for (k = 0; k < 3; k++) {
            double ratio = g_stride[k] / (double)g_cycle[k];
            double speed = g_stride[k] * 30.0 / (double)g_cycle[k];
            if (g_cycle[k] != g_cells[k]) {
                printf("FAIL: gait %d cycle %d != cells %d (hold 1)\n", k, g_cycle[k], g_cells[k]);
                errors++; bad = 1;
            }
            if (fabs(ratio - want_ratio[k]) > 1e-4) {
                printf("FAIL: gait %d stride/cycle %.4f != %.4f\n", k, ratio, want_ratio[k]);
                errors++; bad = 1;
            }
            if (fabs(speed - want_speed[k]) > 1e-4) {
                printf("FAIL: gait %d nominal speed %.3f != %.3f\n", k, speed, want_speed[k]);
                errors++; bad = 1;
            }
        }
        printf("layout cells=%d walk=%d/%d trot=%d/%d run=%d/%d jump=%d/%d sit=%d/%d stand=%d/%d "
               "sniff=%d/%d scratch=%d/%d lounge=%d/%d drowsy=%d/%d sleep=%d/%d snack=%d/%d "
               "bow=%d/%d yawn=%d/%d%s\n",
               AKA_CELLS_USED,
               AKA_CELL_WALK, AKA_WALK_CELLS, AKA_CELL_TROT, AKA_TROT_CELLS,
               AKA_CELL_RUN, AKA_RUN_CELLS, AKA_CELL_JUMP, AKA_JUMP_CELLS,
               AKA_CELL_SIT, AKA_SIT_CELLS, AKA_CELL_STAND, AKA_STAND_CELLS,
               AKA_CELL_SNIFF, AKA_SNIFF_CELLS, AKA_CELL_SCRATCH, AKA_SCRATCH_CELLS,
               AKA_CELL_LOUNGE, AKA_LOUNGE_CELLS, AKA_CELL_DROWSY, AKA_DROWSY_CELLS,
               AKA_CELL_SLEEP, AKA_SLEEP_CELLS, AKA_CELL_SNACK, AKA_SNACK_CELLS,
               AKA_CELL_BOW, AKA_BOW_CELLS, AKA_CELL_YAWN, AKA_YAWN_CELLS,
               bad ? " (BAD)" : "");
        printf("gait lock expected: walk=12/16=%.4f trot=14/12=%.4f run=16/12=%.4f "
               "speed=36.3/76.1/133.3 pt/s thresholds walk<150 trot<=320 run>320\n",
               g_stride[0] / g_cycle[0], g_stride[1] / g_cycle[1], g_stride[2] / g_cycle[2]);
    }

    for (si = 0; si < 3; si++) {
        int w = sizes[si][0], h = sizes[si][1];
        printf("=== size %s ===\n", szname[si]);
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
            for (int k = 0; k < 3; k++) gaitTotal[k] += info.gaitSamples[k];
            for (int k = 0; k < 3; k++) gaitSlotTotal[k] += info.gaitSlots[k];
            if (info.maxStep > globalMaxStep) globalMaxStep = info.maxStep;
            if (info.maxJumpStep > globalMaxJump) globalMaxJump = info.maxJumpStep;
            printf("seed=%-10u %s ok flips=%d hops=%d legs=%d blocks=%d[%s] "
                   "maxStep=%.3f maxJump=%.3f coverX=%.3f coverY=%.3f zones=%d "
                   "gaitSamples=%d/%d/%d gaitSlots=%d/%d/%d\n",
                   seeds[s], szname[si], info.flips, info.hops, info.legs,
                   info.blocks, info.seq, info.maxStep, info.maxJumpStep,
                   info.coverX, info.coverY, info.zones,
                   info.gaitSamples[0], info.gaitSamples[1], info.gaitSamples[2],
                   info.gaitSlots[0], info.gaitSlots[1], info.gaitSlots[2]);
        }
    }

    /* gait lock sample total over the 6-seed matrix */
    {
        long total = gaitTotal[0] + gaitTotal[1] + gaitTotal[2];
        printf("gait lock samples (6 seeds x 3 sizes): walk=%ld trot=%ld run=%ld total=%ld (need >=200)\n",
               gaitTotal[0], gaitTotal[1], gaitTotal[2], total);
        if (total < 200) { printf("FAIL: gait lock samples < 200\n"); errors++; }
        if (gaitTotal[0] <= 0) { printf("FAIL: walk gait sample missing in matrix\n"); errors++; }
        if (gaitTotal[1] <= 0) { printf("FAIL: trot gait sample missing in matrix\n"); errors++; }
        if (gaitTotal[2] <= 0) { printf("FAIL: run gait sample missing in matrix\n"); errors++; }
        printf("gait slots (6 seeds x 3 sizes union): walk=%ld trot=%ld run=%ld\n",
               gaitSlotTotal[0], gaitSlotTotal[1], gaitSlotTotal[2]);
        if (gaitSlotTotal[0] < 30) { printf("FAIL: walk gait slots < 30 in matrix\n"); errors++; }
        if (gaitSlotTotal[1] <= 0) { printf("FAIL: trot gait slots missing in matrix\n"); errors++; }
        if (gaitSlotTotal[2] <= 0) { printf("FAIL: run gait slots missing in matrix\n"); errors++; }
    }

    /* 527 seeds x 3 sizes scan */
    printf("--- seed scan (527 seeds x 3 sizes) ---\n");
    for (si = 0; si < 3; si++) {
        int w = sizes[si][0], h = sizes[si][1];
        int failCount = 0, runs = 0;
        long gs[3] = { 0, 0, 0 };
        int legsMin = 9999, legsMax = 0, flipsMin = 9999, flipsMax = 0;
        int blocksMin = 9999, blocksMax = 0;
        int hops1 = 0, hops2 = 0;
        double mStep = 0.0, mJump = 0.0;
        double minCoverX = 9.0, minCoverY = 9.0;
        int minZones = 99;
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
            if (info.blocks < blocksMin) blocksMin = info.blocks;
            if (info.blocks > blocksMax) blocksMax = info.blocks;
            if (info.hops == 1) hops1++;
            if (info.hops == 2) hops2++;
            if (info.maxStep > mStep) mStep = info.maxStep;
            if (info.maxJumpStep > mJump) mJump = info.maxJumpStep;
            if (info.coverX < minCoverX) minCoverX = info.coverX;
            if (info.coverY < minCoverY) minCoverY = info.coverY;
            if (info.zones < minZones) minZones = info.zones;
            for (int k = 0; k < 3; k++) gs[k] += info.gaitSamples[k];
        }
        printf("scan %s: seeds=%d fail=%d legs=[%d,%d] flips=[%d,%d] hops1=%d hops2=%d "
               "blocks=[%d,%d] minCoverX=%.3f minCoverY=%.3f minZones=%d "
               "maxStep=%.3f maxJump=%.3f gait=%ld/%ld/%ld\n",
               szname[si], runs, failCount, legsMin, legsMax, flipsMin, flipsMax,
               hops1, hops2, blocksMin, blocksMax, minCoverX, minCoverY, minZones,
               mStep, mJump, gs[0], gs[1], gs[2]);
        errors += failCount;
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
