#ifndef MAP_H
#define MAP_H

#include "VGA/vga16_graphics_v3.h"

#define NUM_SECTORS 4

sector_t sector[NUM_SECTORS];

player_t player;

void init_all_sectors(void)
{
    // Sector 0
<<<<<<< HEAD
    sector[0].floor = 0;
    sector[0].ceiling = 3;
    sector[0].color = BLUE;
    sector[0].NumWalls = 4;
    sector[0].wall[0] = init_wall(23, 18, 24, 19);
    sector[0].wall[1] = init_wall(24, 19, 27, 17);
    sector[0].wall[2] = init_wall(27, 17, 25, 16);
    sector[0].wall[3] = init_wall(25, 16, 23, 18);
=======
    sector[0].floor = 1;
    sector[0].ceiling = 6;
    sector[0].color = BLUE;
    sector[0].NumWalls = 4;
    sector[0].wall[0] = init_wall(14, 6, 22, 6);
    sector[0].wall[1] = init_wall(22, 6, 22, 11);
    sector[0].wall[2] = init_wall(22, 11, 13, 11);
    sector[0].wall[3] = init_wall(13, 11, 14, 6);
>>>>>>> d200e10 (new map editor)
    sector[0].wall[4] = init_wall(0, 0, 0, 0);
    sector[0].wall[5] = init_wall(0, 0, 0, 0);
    sector[0].wall[6] = init_wall(0, 0, 0, 0);
    sector[0].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 1
<<<<<<< HEAD
    sector[1].floor = 0;
    sector[1].ceiling = 1;
    sector[1].color = RED;
    sector[1].NumWalls = 4;
    sector[1].wall[0] = init_wall(21, 8, 21, 10);
    sector[1].wall[1] = init_wall(21, 10, 25, 9);
    sector[1].wall[2] = init_wall(25, 9, 23, 7);
    sector[1].wall[3] = init_wall(23, 7, 21, 8);
=======
    sector[1].floor = 1;
    sector[1].ceiling = 6;
    sector[1].color = BLUE;
    sector[1].NumWalls = 4;
    sector[1].wall[0] = init_wall(5, 7, 6, 13);
    sector[1].wall[1] = init_wall(6, 13, 2, 16);
    sector[1].wall[2] = init_wall(2, 16, 2, 11);
    sector[1].wall[3] = init_wall(2, 11, 5, 7);
>>>>>>> d200e10 (new map editor)
    sector[1].wall[4] = init_wall(0, 0, 0, 0);
    sector[1].wall[5] = init_wall(0, 0, 0, 0);
    sector[1].wall[6] = init_wall(0, 0, 0, 0);
    sector[1].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 2
<<<<<<< HEAD
    sector[2].floor = 0;
    sector[2].ceiling = 1;
    sector[2].color = GREEN;
    sector[2].NumWalls = 5;
    sector[2].wall[0] = init_wall(8, 7, 6, 9);
    sector[2].wall[1] = init_wall(6, 9, 7, 10);
    sector[2].wall[2] = init_wall(7, 10, 8, 11);
    sector[2].wall[3] = init_wall(8, 11, 9, 9);
    sector[2].wall[4] = init_wall(9, 9, 8, 7);
=======
    sector[2].floor = 1;
    sector[2].ceiling = 6;
    sector[2].color = PINK;
    sector[2].NumWalls = 4;
    sector[2].wall[0] = init_wall(12, 3, 9, 4);
    sector[2].wall[1] = init_wall(9, 4, 9, 6);
    sector[2].wall[2] = init_wall(9, 6, 13, 5);
    sector[2].wall[3] = init_wall(13, 5, 12, 3);
    sector[2].wall[4] = init_wall(0, 0, 0, 0);
>>>>>>> d200e10 (new map editor)
    sector[2].wall[5] = init_wall(0, 0, 0, 0);
    sector[2].wall[6] = init_wall(0, 0, 0, 0);
    sector[2].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 3
<<<<<<< HEAD
    sector[3].floor = 0;
    sector[3].ceiling = 5;
    sector[3].color = PINK;
    sector[3].NumWalls = 6;
    sector[3].wall[0] = init_wall(6, 13, 7, 14);
    sector[3].wall[1] = init_wall(7, 14, 5, 16);
    sector[3].wall[2] = init_wall(5, 16, 7, 17);
    sector[3].wall[3] = init_wall(7, 17, 4, 18);
    sector[3].wall[4] = init_wall(4, 18, 3, 14);
    sector[3].wall[5] = init_wall(3, 14, 6, 13);
=======
    sector[3].floor = 1;
    sector[3].ceiling = 10;
    sector[3].color = PINK;
    sector[3].NumWalls = 4;
    sector[3].wall[0] = init_wall(21, 2, 27, 4);
    sector[3].wall[1] = init_wall(27, 4, 27, 8);
    sector[3].wall[2] = init_wall(27, 8, 22, 3);
    sector[3].wall[3] = init_wall(22, 3, 21, 2);
    sector[3].wall[4] = init_wall(0, 0, 0, 0);
    sector[3].wall[5] = init_wall(0, 0, 0, 0);
>>>>>>> d200e10 (new map editor)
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
