#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

#define NUM_SECTORS 2

static sector_t sectors[NUM_SECTORS ? NUM_SECTORS : 1] = {
    // Sector 0
    {
        .wall = {
            {{18, 6}, {22, 11}, false},
            {{22, 11}, {21, 20}, false},
            {{21, 20}, {7, 20}, false},
            {{7, 20}, {6, 9}, false},
            {{6, 9}, {18, 6}, false},
        },
        .NumWalls = 5,
        .floor = 0,
        .celing = 1
    },
    // Sector 1
    {
        .wall = {
            {{9, 11}, {15, 10}, false},
            {{15, 10}, {14, 12}, false},
            {{14, 12}, {9, 11}, false},
        },
        .NumWalls = 3,
        .floor = 0,
        .celing = 1
    },
};

static player_t player = {
    .x = 15,
    .y = 15,
    .height = 0.5,
    .angle = 0
};

#endif
