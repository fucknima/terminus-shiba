/* akamugi_dump: print the 2700-slot Akamugi v7.20 film as JSON (or --summary).
 * usage: ./akamugi_dump <seed> <width> <height> [--summary]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "akamugi_film.h"

enum {
    DG_WALK = 0, DG_TROT, DG_RUN, DG_JUMP, DG_SIT, DG_STAND, DG_SNIFF,
    DG_SCRATCH, DG_LOUNGE, DG_DROWSY, DG_SLEEP, DG_SNACK, DG_BOW, DG_YAWN,
    DG_PET, DG_BEG, DG_WAVE, DG_SMILE, DG_TILT, DG_LICK,
    DG_SIT_DOWN, DG_SIT_UP, DG_LIE_DOWN, DG_LIE_UP, DG_COUNT
};
static const int dg_base[DG_COUNT] = {
    AKA_CELL_WALK, AKA_CELL_TROT, AKA_CELL_RUN, AKA_CELL_JUMP,
    AKA_CELL_SIT, AKA_CELL_STAND, AKA_CELL_SNIFF, AKA_CELL_SCRATCH,
    AKA_CELL_LOUNGE, AKA_CELL_DROWSY, AKA_CELL_SLEEP, AKA_CELL_SNACK,
    AKA_CELL_BOW, AKA_CELL_YAWN, AKA_CELL_PET, AKA_CELL_BEG,
    AKA_CELL_WAVE, AKA_CELL_SMILE, AKA_CELL_TILT, AKA_CELL_LICK,
    AKA_CELL_SIT_DOWN, AKA_CELL_SIT_UP, AKA_CELL_LIE_DOWN, AKA_CELL_LIE_UP
};
static const int dg_cells[DG_COUNT] = {
    AKA_WALK_CELLS, AKA_TROT_CELLS, AKA_RUN_CELLS, AKA_JUMP_CELLS,
    AKA_SIT_CELLS, AKA_STAND_CELLS, AKA_SNIFF_CELLS, AKA_SCRATCH_CELLS,
    AKA_LOUNGE_CELLS, AKA_DROWSY_CELLS, AKA_SLEEP_CELLS, AKA_SNACK_CELLS,
    AKA_BOW_CELLS, AKA_YAWN_CELLS, AKA_PET_CELLS, AKA_BEG_CELLS,
    AKA_WAVE_CELLS, AKA_SMILE_CELLS, AKA_TILT_CELLS, AKA_LICK_CELLS,
    AKA_SIT_DOWN_CELLS, AKA_SIT_UP_CELLS, AKA_LIE_DOWN_CELLS, AKA_LIE_UP_CELLS
};
static const char *dg_name[DG_COUNT] = {
    "walk", "trot", "run", "jump", "sit", "stand", "sniff", "scratch",
    "lounge", "drowsy", "sleep", "snack", "bow", "yawn",
    "pet", "beg", "wave", "smile", "tilt", "lick",
    "sit_down", "sit_up", "lie_down", "lie_up"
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
        if ((g == DG_SIT) || (g >= DG_SNIFF && g <= DG_LIE_UP)) {
            int j = i, run = 0, lastG = -1;
            while (j < AKA_FILM_SLOTS) {
                int gg = dgroup((int)slots[j].cell);
                if (!((gg == DG_SIT) || (gg >= DG_SNIFF && gg <= DG_LIE_UP))) break;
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
