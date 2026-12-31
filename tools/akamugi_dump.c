/* akamugi_dump: print the 2700-slot Akamugi v7.22 film as JSON (or --summary).
 * usage: ./akamugi_dump <seed> <width> <height> [--summary]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "akamugi_film.h"

enum {
    DG_WALK = 0,
    DG_TROT = 1,
    DG_RUN = 2,
    DG_JUMP = 3,
    DG_SIT = 4,
    DG_STAND = 5,
    DG_SNIFF = 6,
    DG_SCRATCH = 7,
    DG_LOUNGE = 8,
    DG_DROWSY = 9,
    DG_SLEEP = 10,
    DG_SNACK = 11,
    DG_BOW = 12,
    DG_YAWN = 13,
    DG_PET = 14,
    DG_BEG = 15,
    DG_WAVE = 16,
    DG_SMILE = 17,
    DG_TILT = 18,
    DG_LICK = 19,
    DG_SIT_DOWN = 20,
    DG_SIT_UP = 21,
    DG_LIE_DOWN = 22,
    DG_LIE_UP = 23,
    DG_WAKE = 24,
    DG_T_SIT_SCRATCH = 25,
    DG_T_SCRATCH_SIT = 26,
    DG_T_SIT_PET = 27,
    DG_T_PET_SIT = 28,
    DG_T_SIT_TILT = 29,
    DG_T_TILT_SIT = 30,
    DG_T_SIT_BEG = 31,
    DG_T_BEG_SIT = 32,
    DG_T_SIT_WAVE = 33,
    DG_T_WAVE_SIT = 34,
    DG_T_SIT_SMILE = 35,
    DG_T_SMILE_SIT = 36,
    DG_T_SIT_LICK = 37,
    DG_T_LICK_SIT = 38,
    DG_T_LOUNGE_YAWN = 39,
    DG_T_YAWN_DROWSY = 40,
    DG_T_DROWSY_SLEEP = 41,
    DG_T_SLEEP_WAKE = 42,
    DG_T_WAKE_LOUNGE = 43,
    DG_T_STAND_SNIFF = 44,
    DG_T_SNIFF_STAND = 45,
    DG_T_STAND_BOW = 46,
    DG_T_BOW_STAND = 47,
    DG_COUNT = AKA_GRP_COUNT
};
static const int dg_base[DG_COUNT] = {
    0, 16, 28, 40, 52, 60, 68, 76, 80, 88, 92, 96,
    102, 106, 110, 114, 118, 122, 126, 130, 134, 138, 142, 146,
    150, 154, 156, 158, 160, 162, 164, 166, 168, 170, 172, 174,
    176, 178, 180, 182, 184, 186, 188, 190, 192, 194, 196, 198,
};
static const int dg_cells[DG_COUNT] = {
    16, 12, 12, 12, 8, 8, 8, 4, 8, 4, 4, 6,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
};
static const char *dg_name[DG_COUNT] = {
    "walk", "trot", "run", "jump", "sit", "stand", "sniff", "scratch", "lounge", "drowsy", "sleep", "snack",
    "bow", "yawn", "pet", "beg", "wave", "smile", "tilt", "lick", "sit_down", "sit_up", "lie_down", "lie_up",
    "wake", "t_sit_scratch", "t_scratch_sit", "t_sit_pet", "t_pet_sit", "t_sit_tilt", "t_tilt_sit", "t_sit_beg", "t_beg_sit", "t_sit_wave", "t_wave_sit", "t_sit_smile",
    "t_smile_sit", "t_sit_lick", "t_lick_sit", "t_lounge_yawn", "t_yawn_drowsy", "t_drowsy_sleep", "t_sleep_wake", "t_wake_lounge", "t_stand_sniff", "t_sniff_stand", "t_stand_bow", "t_bow_stand",
};
static int dgroup(int cell) {
    int g;
    if (cell < 0 || cell >= AKA_CELLS_USED) return -1;
    for (g = 0; g < DG_COUNT; g++)
        if (cell >= dg_base[g] && cell < dg_base[g] + dg_cells[g]) return g;
    return -1;
}

static void print_summary(unsigned long seed, float w, float h,
                          const AkaFilmSlot *slots, const AkaFilmStats *st) {
    int i, nrec = 0;
    double xmin = 1e9, xmax = -1e9, ymin = 1e9, ymax = -1e9;
    double cw = ((double)w - 72.0) / 3.0, ch = ((double)h - 72.0) / 2.0;
    int zmask = 0;
    if (cw < 1.0) cw = 1.0;
    if (ch < 1.0) ch = 1.0;
    printf("seed=%lu %gx%g slots=%d duration=%.1fs\n",
           seed, (double)w, (double)h, AKA_FILM_SLOTS, AKA_FILM_DURATION);
    printf("stats: flips=%d hops=%d legs=%d\n", st->flips, st->hops, st->legs);
    for (i = 0; i < AKA_FILM_SLOTS; i++) {
        double x = (double)slots[i].x, y = aka_logical_y(&slots[i]);
        int col, row;
        if (x < xmin) xmin = x; if (x > xmax) xmax = x;
        if (y < ymin) ymin = y; if (y > ymax) ymax = y;
        col = (int)floor((x - 36.0) / cw);
        row = (int)floor((y - 36.0) / ch);
        if (col < 0) col = 0; if (col > 2) col = 2;
        if (row < 0) row = 0; if (row > 1) row = 1;
        zmask |= 1 << (row * 3 + col);
    }
    printf("coverage: xspan=%.1f (%.3f of W-72) yspan=%.1f (%.3f of H-72) zones=%d\n",
           xmax - xmin, (xmax - xmin) / ((double)w - 72.0),
           ymax - ymin, (ymax - ymin) / ((double)h - 72.0),
           (!!(zmask & 1)) + (!!(zmask & 2)) + (!!(zmask & 4)) +
           (!!(zmask & 8)) + (!!(zmask & 16)) + (!!(zmask & 32)));
    printf("blocks:\n");
    i = 0;
    while (i < AKA_FILM_SLOTS) {
        int g = dgroup((int)slots[i].cell);
        if ((g == DG_SIT) || (g >= DG_SNIFF && g <= DG_T_BOW_STAND)) {
            int j = i, run = 0, lastG = -1;
            while (j < AKA_FILM_SLOTS) {
                int gg = dgroup((int)slots[j].cell);
                if (!((gg == DG_SIT) || (gg >= DG_SNIFF && gg <= DG_T_BOW_STAND))) break;
                if (gg != lastG) { lastG = gg; run++; }
                j++;
            }
            if (i > 0 && j < AKA_FILM_SLOTS) {
                const char *kind;
                int g0 = dgroup((int)slots[i].cell);
                (void)run;
                kind = (g0 >= 0 && g0 < DG_COUNT) ? dg_name[g0] : "?";
                printf("  [%d] %-7s start=%d dur=%d stop=(%.1f, %.1f) flip=%u\n",
                       nrec, kind, i, j - i, (double)slots[i].x,
                       aka_logical_y(&slots[i]), (unsigned)slots[i].flip);
                nrec++;
            }
            i = j;
        } else {
            i++;
        }
    }
    printf("block_count=%d\n", nrec);
}

int main(int argc, char **argv) {
    unsigned long seed;
    float w, h;
    AkaFilmSlot *slots;
    AkaFilmStats st;
    int i, summary = 0;

    if (argc != 4 && !(argc == 5 && strcmp(argv[4], "--summary") == 0)) {
        fprintf(stderr, "usage: %s <seed> <width> <height> [--summary]\n", argv[0]);
        return 1;
    }
    if (argc == 5) summary = 1;
    seed = strtoul(argv[1], NULL, 0);
    w = (float)atof(argv[2]);
    h = (float)atof(argv[3]);

    slots = (AkaFilmSlot *)malloc(AKA_FILM_SLOTS * sizeof(AkaFilmSlot));
    if (!slots) {
        fprintf(stderr, "out of memory\n");
        return 1;
    }
    if (!AkamugiFilmBuild((uint32_t)seed, w, h, slots, &st)) {
        fprintf(stderr, "AkamugiFilmBuild failed (seed=%lu w=%.1f h=%.1f)\n",
                seed, (double)w, (double)h);
        free(slots);
        return 1;
    }

    if (summary) {
        print_summary(seed, w, h, slots, &st);
        free(slots);
        return 0;
    }

    printf("{\"seed\":%lu,\"width\":%.3f,\"height\":%.3f,"
           "\"stats\":{\"flips\":%d,\"hops\":%d,\"legs\":%d},\"slots\":[\n",
           seed, (double)w, (double)h, st.flips, st.hops, st.legs);
    for (i = 0; i < AKA_FILM_SLOTS; i++) {
        printf("[%u,%.3f,%.3f,%u]%s\n",
               (unsigned)slots[i].cell,
               (double)slots[i].x,
               (double)slots[i].y,
               (unsigned)slots[i].flip,
               (i + 1 < AKA_FILM_SLOTS) ? "," : "");
    }
    printf("]}\n");
    free(slots);
    return 0;
}
