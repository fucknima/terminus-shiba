/* akamugi_dump: print the 1800-slot Akamugi v7 film as JSON.
 * usage: ./akamugi_dump <seed> <width> <height>
 */
#include <stdio.h>
#include <stdlib.h>
#include "akamugi_film.h"

int main(int argc, char **argv) {
    unsigned long seed;
    float w, h;
    AkaFilmSlot *slots;
    AkaFilmStats st;
    int i;

    if (argc != 4) {
        fprintf(stderr, "usage: %s <seed> <width> <height>\n", argv[0]);
        return 1;
    }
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
