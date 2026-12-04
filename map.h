#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

#define NUM_SECTORS 1

static sector_t sectors[NUM_SECTORS ? NUM_SECTORS : 1] = {
    // Sector 0
    {
        .wall = {
            {{21, 11}, {22, 18}, false},
            {{22, 18}, {10, 19}, false},
            {{10, 19}, {9, 10}, false},
            {{9, 10}, {21, 11}, false},
        },
        .NumWalls = 4,
        .floor = 0,
        .celing = 1
    },
};

static player_t map_player = {
    .x = 15,
    .y = 15,
    .height = 0.5,
    .angle = 0
};

#endif
