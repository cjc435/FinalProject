#ifndef MAP_H
#define MAP_H

#include "VGA/vga16_graphics_v3.h"

#define NUM_SECTORS 4

sector_t sector[NUM_SECTORS];

player_t player;

void init_all_sectors(void)
{
    // Sector 0
    sector[0].floor = 0;
    sector[0].ceiling = 1;
    sector[0].color = BLUE;
    sector[0].NumWalls = 4;
    sector[0].wall[0] = init_wall(24, 6, 27, 12);
    sector[0].wall[1] = init_wall(27, 12, 24, 13);
    sector[0].wall[2] = init_wall(24, 13, 23, 8);
    sector[0].wall[3] = init_wall(23, 8, 24, 6);
    sector[0].wall[4] = init_wall(0, 0, 0, 0);
    sector[0].wall[5] = init_wall(0, 0, 0, 0);
    sector[0].wall[6] = init_wall(0, 0, 0, 0);
    sector[0].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 1
    sector[1].floor = 0;
    sector[1].ceiling = 1;
    sector[1].color = RED;
    sector[1].NumWalls = 4;
    sector[1].wall[0] = init_wall(28, 19, 25, 22);
    sector[1].wall[1] = init_wall(25, 22, 20, 20);
    sector[1].wall[2] = init_wall(20, 20, 26, 17);
    sector[1].wall[3] = init_wall(26, 17, 28, 19);
    sector[1].wall[4] = init_wall(0, 0, 0, 0);
    sector[1].wall[5] = init_wall(0, 0, 0, 0);
    sector[1].wall[6] = init_wall(0, 0, 0, 0);
    sector[1].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 2
    sector[2].floor = 0;
    sector[2].ceiling = 1;
    sector[2].color = PINK;
    sector[2].NumWalls = 4;
    sector[2].wall[0] = init_wall(7, 10, 6, 8);
    sector[2].wall[1] = init_wall(6, 8, 8, 3);
    sector[2].wall[2] = init_wall(8, 3, 10, 5);
    sector[2].wall[3] = init_wall(10, 5, 7, 10);
    sector[2].wall[4] = init_wall(0, 0, 0, 0);
    sector[2].wall[5] = init_wall(0, 0, 0, 0);
    sector[2].wall[6] = init_wall(0, 0, 0, 0);
    sector[2].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 3
    sector[3].floor = 0;
    sector[3].ceiling = 1;
    sector[3].color = CYAN;
    sector[3].NumWalls = 4;
    sector[3].wall[0] = init_wall(5, 17, 8, 16);
    sector[3].wall[1] = init_wall(8, 16, 9, 18);
    sector[3].wall[2] = init_wall(9, 18, 6, 20);
    sector[3].wall[3] = init_wall(6, 20, 5, 17);
    sector[3].wall[4] = init_wall(0, 0, 0, 0);
    sector[3].wall[5] = init_wall(0, 0, 0, 0);
    sector[3].wall[6] = init_wall(0, 0, 0, 0);
    sector[3].wall[7] = init_wall(0, 0, 0, 0);

}

void init_player(player_t *player)
{
    player->x = 15;
    player->y = 15;
    player->height = 1;
    player->angle = 0;
}

#endif
