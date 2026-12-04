#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

#define NUM_SECTORS 2

static sector_t sectors[NUM_SECTORS ? NUM_SECTORS : 1] = {
    // Sector 0
    {
        .wall = {
            {{21, 9}, {23, 17}, false},
            {{23, 17}, {13, 18}, false},
            {{13, 18}, {7, 12}, false},
            {{7, 12}, {21, 9}, false},
        },
        .NumWalls = 4,
        .floor = 0,
        .celing = 1
    },
    // Sector 1
    {
        .wall = {
            {{17, 5}, {26, 6}, false},
            {{26, 6}, {28, 12}, false},
            {{28, 12}, {8, 7}, false},
            {{8, 7}, {12, 4}, false},
            {{12, 4}, {16, 4}, false},
            {{16, 4}, {17, 5}, false},
        },
        .NumWalls = 6,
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
