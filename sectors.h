
sector_t sector[4];
void init_all_sectors() 
{
  sector[0].floor = 0;
  sector[0].ceiling = 1;
  sector[0].NumWalls = 1;
  sector[0].wall[0] = init_wall(6,4,6,-4);
  sector[0].wall[1] = init_wall(0,0,0,0);
  sector[0].wall[3] = init_wall(0,0,0,0);
  sector[0].wall[4] = init_wall(0,0,0,0);
  sector[0].wall[5] = init_wall(0,0,0,0);
  sector[0].wall[6] = init_wall(0,0,0,0);
}
