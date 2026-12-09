#ifndef MAP_H
#define MAP_H

#include "VGA/vga16_graphics_v3.h"

#define NUM_SECTORS 8

sector_t sector[NUM_SECTORS];

player_t player;

void init_all_sectors(void)
{
    // Sector 0
    sector[0].floor = 0;
    sector[0].ceiling = 1;
    sector[0].color = BLUE;
    sector[0].NumWalls = 4;
    sector[0].wall[0] = init_wall(22, 14, 22, 16);
    sector[0].wall[1] = init_wall(22, 16, 21, 16);
    sector[0].wall[2] = init_wall(21, 16, 21, 14);
    sector[0].wall[3] = init_wall(21, 14, 22, 14);
    sector[0].wall[4] = init_wall(0, 0, 0, 0);
    sector[0].wall[5] = init_wall(0, 0, 0, 0);
    sector[0].wall[6] = init_wall(0, 0, 0, 0);
    sector[0].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 1
    sector[1].floor = 0;
    sector[1].ceiling = 2;
    sector[1].color = RED;
    sector[1].NumWalls = 4;
    sector[1].wall[0] = init_wall(23, 14, 23, 16);
    sector[1].wall[1] = init_wall(23, 16, 22, 16);
    sector[1].wall[2] = init_wall(22, 16, 22, 14);
    sector[1].wall[3] = init_wall(22, 14, 23, 14);
    sector[1].wall[4] = init_wall(0, 0, 0, 0);
    sector[1].wall[5] = init_wall(0, 0, 0, 0);
    sector[1].wall[6] = init_wall(0, 0, 0, 0);
    sector[1].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 2
    sector[2].floor = 0;
    sector[2].ceiling = 3;
    sector[2].color = YELLOW;
    sector[2].NumWalls = 4;
    sector[2].wall[0] = init_wall(24, 14, 24, 16);
    sector[2].wall[1] = init_wall(24, 16, 23, 16);
    sector[2].wall[2] = init_wall(23, 16, 23, 14);
    sector[2].wall[3] = init_wall(23, 14, 24, 14);
    sector[2].wall[4] = init_wall(0, 0, 0, 0);
    sector[2].wall[5] = init_wall(0, 0, 0, 0);
    sector[2].wall[6] = init_wall(0, 0, 0, 0);
    sector[2].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 3
    sector[3].floor = 0;
    sector[3].ceiling = 4;
    sector[3].color = GREEN;
    sector[3].NumWalls = 4;
    sector[3].wall[0] = init_wall(26, 13, 26, 17);
    sector[3].wall[1] = init_wall(26, 17, 24, 17);
    sector[3].wall[2] = init_wall(24, 17, 24, 13);
    sector[3].wall[3] = init_wall(24, 13, 26, 13);
    sector[3].wall[4] = init_wall(0, 0, 0, 0);
    sector[3].wall[5] = init_wall(0, 0, 0, 0);
    sector[3].wall[6] = init_wall(0, 0, 0, 0);
    sector[3].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 4
    sector[4].floor = 0;
    sector[4].ceiling = 4;
    sector[4].color = PINK;
    sector[4].NumWalls = 4;
    sector[4].wall[0] = init_wall(21, 9, 21, 10);
    sector[4].wall[1] = init_wall(21, 10, 20, 10);
    sector[4].wall[2] = init_wall(20, 10, 20, 9);
    sector[4].wall[3] = init_wall(20, 9, 21, 9);
    sector[4].wall[4] = init_wall(0, 0, 0, 0);
    sector[4].wall[5] = init_wall(0, 0, 0, 0);
    sector[4].wall[6] = init_wall(0, 0, 0, 0);
    sector[4].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 5
    sector[5].floor = 0;
    sector[5].ceiling = 4;
    sector[5].color = PINK;
    sector[5].NumWalls = 4;
    sector[5].wall[0] = init_wall(21, 20, 21, 21);
    sector[5].wall[1] = init_wall(21, 21, 20, 21);
    sector[5].wall[2] = init_wall(20, 21, 20, 20);
    sector[5].wall[3] = init_wall(20, 20, 21, 20);
    sector[5].wall[4] = init_wall(0, 0, 0, 0);
    sector[5].wall[5] = init_wall(0, 0, 0, 0);
    sector[5].wall[6] = init_wall(0, 0, 0, 0);
    sector[5].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 6
    sector[6].floor = 0;
    sector[6].ceiling = 4;
    sector[6].color = CYAN;
    sector[6].NumWalls = 4;
    sector[6].wall[0] = init_wall(26, 9, 26, 10);
    sector[6].wall[1] = init_wall(26, 10, 25, 10);
    sector[6].wall[2] = init_wall(25, 10, 25, 9);
    sector[6].wall[3] = init_wall(25, 9, 26, 9);
    sector[6].wall[4] = init_wall(0, 0, 0, 0);
    sector[6].wall[5] = init_wall(0, 0, 0, 0);
    sector[6].wall[6] = init_wall(0, 0, 0, 0);
    sector[6].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 7
    sector[7].floor = 0;
    sector[7].ceiling = 4;
    sector[7].color = CYAN;
    sector[7].NumWalls = 4;
    sector[7].wall[0] = init_wall(26, 20, 26, 21);
    sector[7].wall[1] = init_wall(26, 21, 25, 21);
    sector[7].wall[2] = init_wall(25, 21, 25, 20);
    sector[7].wall[3] = init_wall(25, 20, 26, 20);
    sector[7].wall[4] = init_wall(0, 0, 0, 0);
    sector[7].wall[5] = init_wall(0, 0, 0, 0);
    sector[7].wall[6] = init_wall(0, 0, 0, 0);
    sector[7].wall[7] = init_wall(0, 0, 0, 0);

}

void init_player(player_t *player)
{
    player->x = 15;
    player->y = 15;
    player->height = 1;
    player->angle = 0;
}

#endif
