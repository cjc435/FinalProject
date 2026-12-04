#ifndef MAP_H
#define MAP_H

#define NUM_SECTORS 2

sector_t sector[2];

void init_all_sectors(void)
{
    // Sector 0
    sector[0].floor = 0;
    sector[0].ceiling = 1;
    sector[0].NumWalls = 5;
    sector[0].wall[0] = init_wall(20, 10, 25, 16);
    sector[0].wall[1] = init_wall(25, 16, 16, 20);
    sector[0].wall[2] = init_wall(16, 20, 8, 13);
    sector[0].wall[3] = init_wall(8, 13, 19, 10);
    sector[0].wall[4] = init_wall(19, 10, 20, 10);
    sector[0].wall[5] = init_wall(0, 0, 0, 0);
    sector[0].wall[6] = init_wall(0, 0, 0, 0);
    sector[0].wall[7] = init_wall(0, 0, 0, 0);

    // Sector 1
    sector[1].floor = 0;
    sector[1].ceiling = 1;
    sector[1].NumWalls = 3;
    sector[1].wall[0] = init_wall(14, 6, 24, 5);
    sector[1].wall[1] = init_wall(24, 5, 21, 3);
    sector[1].wall[2] = init_wall(21, 3, 14, 6);
    sector[1].wall[3] = init_wall(0, 0, 0, 0);
    sector[1].wall[4] = init_wall(0, 0, 0, 0);
    sector[1].wall[5] = init_wall(0, 0, 0, 0);
    sector[1].wall[6] = init_wall(0, 0, 0, 0);
    sector[1].wall[7] = init_wall(0, 0, 0, 0);

}

#endif
