
/**
 * Hunter Adams (vha3@cornell.edu)
 * 
 * This demonstration animates two balls bouncing about the screen.
 * Through a serial interface, the user can change the ball color.
 *
 * HARDWARE CONNECTIONS
  - GPIO 16 ---> VGA Hsync
  - GPIO 17 ---> VGA Vsync
  - GPIO 18 ---> VGA Green lo-bit --> 470 ohm resistor --> VGA_Green
  - GPIO 19 ---> VGA Green hi_bit --> 330 ohm resistor --> VGA_Green
  - GPIO 20 ---> 330 ohm resistor ---> VGA-Blue
  - GPIO 21 ---> 330 ohm resistor ---> VGA-Red
  - RP2040 GND ---> VGA-GND
 *
 * RESOURCES USED
 *  - PIO state machines 0, 1, and 2 on PIO instance 0
 *  - DMA channels (2, by claim mechanism)
 *  - 153.6 kBytes of RAM (for pixel color data)
 *
 */

// Include the VGA grahics library
#include "VGA/vga16_graphics_v3.h"
// Include standard libraries
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
// Include Pico libraries
#include "pico/stdlib.h"
#include "pico/divider.h"
#include "pico/multicore.h"
#include "pico/sync.h"
// Include hardware libraries
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/clocks.h"
#include "hardware/pll.h"
// Include protothreads
#include "pt_cornell_rp2040_v1_4.h"

// Screen width/height
#define VGA_WIDTH 640
#define VGA_HEIGHT 480

// Binary Angular Measurement (BAM)
#define BAM_SIZE 256
#define DEG_SIZE 360
#define PI 3.14159265358979323846f

// LED
#define LED_PIN 25

// Keypad pin configurations
#define BASE_KEYPAD_PIN 9
#define KEYROWS         4
#define NUMKEYS         12

// Mini map
#define MAP_X 10
#define MAP_Y 10
#define MAP_WIDTH  150
#define MAP_HEIGHT 100

#define MAP_CENTER_X (MAP_X + MAP_WIDTH/2)
#define MAP_CENTER_Y (MAP_Y + MAP_HEIGHT/2)

#define MAP_SCALE 10

// Minimap Line Clip
#define LEFT   1
#define RIGHT  2
#define BOTTOM 4
#define TOP    8


// === the fixed point macros ========================================
typedef signed int fix15 ;
#define multfix15(a,b) ((fix15)((((signed long long)(a))*((signed long long)(b)))>>15))
#define float2fix15(a) ((fix15)((a)*32768.0)) // 2^15
#define fix2float15(a) ((float)(a)/32768.0)
#define absfix15(a) abs(a) 
#define int2fix15(a) ((fix15)(a << 15))
#define fix2int15(a) ((int)(a >> 15))
#define char2fix15(a) (fix15)(((fix15)(a)) << 15)
#define divfix(a,b) (fix15)(div_s64s64( (((signed long long)(a)) << 15), ((signed long long)(b))))


// Typedefs
typedef struct {float x; float y;} vector2d_t;
typedef struct {vector2d_t v1; vector2d_t v2; bool isPortal;} wall_t;
typedef struct {wall_t wall[8]; int NumWalls; float floor; float ceiling; } sector_t;
// typedef struct {float x; float y; float height; uint8_t angle;} player_t;
typedef struct {float x; float y; float height; float angle;} player_t;

wall_t init_wall(float x0, float y0, float x1, float y1);

#include "map.h"

// typedef struct {int NumWalls; int floor; int ceil; wall_t wall;} sector_t;


// Global Variables //

// Keypad
unsigned int keycodes[NUMKEYS] = {      0x57, 0x6E, 0x5E, 0x3E, 0x6D,
                                        0x5D, 0x3D, 0x6B, 0x5B, 0x3B,
                                        0x67, 0x37} ;
unsigned int scancodes[KEYROWS] = {   0xE, 0xD, 0xB, 0x7} ;
unsigned int button = 0x70 ;

int CurrentKeyPressed = -1;

enum DebouncerState {
  NotPressed,
  MaybePressed,
  Pressed,
  MaybeNotPressed
};

// VGA
char color = WHITE ;
semaphore_t draw_semaphore ;

// Rendering
player_t player;



// BAM
uint8_t degree_to_bam[DEG_SIZE];

float sin_lut[BAM_SIZE];
float cos_lut[BAM_SIZE];


// Functions // 

// BAM
// void init_lookup_tables(void) {

//     // Float degrees -> uint8_t BAM
//     for (int i = 0; i < DEG_SIZE; i++) {
//         degree_to_bam[i] = (uint8_t)(i * 256.0f / 360.0f);
//     }

//     // BAM -> float sine/cosine
//     for (int i = 0; i < BAM_SIZE; i++) {

//         float radians = i * 2.0f * PI / BAM_SIZE;

//         sin_lut[i] = sinf(radians);
//         cos_lut[i] = cosf(radians);
//     }
// }
// uint8_t angle_to_bam(float angle) {
//     // Normalize angle to [0, 360)
//     while (angle < 0.0f)
//         angle += 360.0f;

//     while (angle >= 360.0f)
//         angle -= 360.0f;

//     int index = (int)angle;

//     return degree_to_bam[index];
// }

// float bam_to_angle(uint8_t angle) {
//   return (float)angle * (360.0 / 256.0); 
// }

// Bounds function
float clamp(float in, float min, float max) {
  float out = in < min ? min : in;
  return out > max ? max : out;
}

// 3D -> Screen space functions
float ConvertHorizontalFovToScreen(float x) {
  return (x + ((VGA_WIDTH-1.0)/2.0));
}

float ConvertVerticalFovToScreen(float y) {
  return ((-y) + ((VGA_HEIGHT-1.0)/2.0));
}


wall_t init_wall(float x0, float y0, float x1, float y1)
{
    wall_t wall;

    wall.v1.x = x0;
    wall.v1.y = y0;
    wall.v2.x = x1;
    wall.v2.y = y1;
    wall.isPortal = false;

    return wall;
}

// void init_sector(sector_t sector, wall_t &wall, int NumWalls, int floor, int ceiling) {
//   wall->v1.x = x0;
//   wall->v1.y = y0;
//   wall->v2.x = x1;
//   wall->v2.y = y1;
// }


// Rendering Functions
void TransformWallAroundPlayer(player_t player, wall_t *wall) {
  
  // Move the wall around the player
  float dx1 = wall->v1.x - player.x;
  float dy1 = wall->v1.y - player.y;

  float dx2 = wall->v2.x - player.x;
  float dy2 = wall->v2.y - player.y;

  // Rotate the wall around the player
  // float cos = cos_lut[player.angle];
  // float sin = sin_lut[player.angle];
  float cos = cosf(player.angle);
  float sin = sinf(player.angle);

  // NOTE: The equasion with the + sign determines where 0 degrees is located, i.e. positive x or y axis
  wall->v1.x = dx1 * cos + dy1 * sin;
  wall->v1.y = dx1 * sin - dy1 * cos;

  wall->v2.x = dx2 * cos + dy2 * sin;
  wall->v2.y = dx2 * sin - dy2 * cos;
}


// Convert 2D coordinates to player's projection view
bool ProjectTo3DSpace(wall_t wall, float FloorHeight, float CeilHeight, 
  float *x0, float *x1, float *yf0, float *yf1, float *yc0, float *yc1) {

    // Clipping:
    // If the depth (x in this case since 0 degrees points RIGHT across the x axis) becomes negative, the projection equation 
    // displays invalid walls (i.e. walls behind you, etc). For floating point, NEAR is used instead to avoid dividing by 
    // small values as well. 

    // Bounds:
    //   x = (-inf, inf) -> (0, inf) or (NEAR, inf) for floats
    //   y = (-inf, inf) -> (-inf, inf)

    const float NEAR = 0.1f;

    // If the wall is behind the player, ignore it completely
    if(wall.v1.x < NEAR && wall.v2.x < NEAR) return 1;
    // For walls with one point behind the y axis and the other in front, find the intersection point and clamp the point
    // to 0/NEAR (depending on float/int). This retains the proper "distance" for projections but avoids dividing by 
    // negative/small values. Done via calculating the equation for the line between the two points, then using that to 
    // find the new y value where x=0/NEAR for the invalid point
    if (wall.v1.x < NEAR) {
        float t = (NEAR - wall.v1.x) / (wall.v2.x - wall.v1.x);
        wall.v1.y += t * (wall.v2.y - wall.v1.y);
        wall.v1.x = NEAR;
    } else if (wall.v2.x < NEAR) {
        float t = (NEAR - wall.v2.x) / (wall.v1.x - wall.v2.x);
        wall.v2.y += t * (wall.v1.y - wall.v2.y);
        wall.v2.x = NEAR;
    }

    // Projection: 
    // Convert 3D coordinates to 2D screen space coordinates on the VGA
    // See https://sunshine2k.de/articles/algorithm/camperspscreentransform/simplisticcameraperspectivescreentransform.html
    // Screen goes from 0 -> 640 in x and 0 -> 480 in y

    const float d = VGA_WIDTH/2; 
    // Note that d represents the distance from the player to the "view plane", or screen.
    // d is calculated assuming a 90 degree FOV (field of view), which simplifies d to 1. 
    // The calculation then reduces to just being half the screen width

    // Note:
    // This is where the 3D projection occurs, and the coordinates represent different values during these calculations 
    //    i.e. the following converts 2D coordinates to 3D coordinates
    //      x -> z
    //      y -> x
    //        -> y (introduced as floor / ceiling)
    //    via the projection equasion:
    //       x' = x / z
    //       y' = y / z
    //
    //  x now means left right, y means up down, and z is distance from the camera
    //  0/1 indicates point 0/1 of the wall
    //  c/f means ceiling/floor
    *x0 = wall.v1.y * d / wall.v1.x;
    *x1 = wall.v2.y * d / wall.v2.x;

    *yf0 = FloorHeight * d / wall.v1.x;
    *yf1 = FloorHeight * d / wall.v2.x;

    *yc0 = CeilHeight * d / wall.v1.x;
    *yc1 = CeilHeight * d / wall.v2.x;

    return 0;
}

void RasterizeWall(float Screen_x0, float Screen_x1, float Screen_yf0, float Screen_yf1, float Screen_yc0, float Screen_yc1) {
    // Back-facing
    if (Screen_x1 <= Screen_x0) return;
    // Entirely off one side of the screen
    if (Screen_x1 < 0 || Screen_x0 >= VGA_WIDTH) return;

    float stepf = (Screen_yf1 - Screen_yf0) / (Screen_x1 - Screen_x0);
    float stepc = (Screen_yc1 - Screen_yc0) / (Screen_x1 - Screen_x0);
        
    // Clamp the column range in float space BEFORE casting
    float fxs = ceilf(Screen_x0);   if (fxs < 0)              fxs = 0;
    float fxe = floorf(Screen_x1);  if (fxe > VGA_WIDTH - 1)  fxe = VGA_WIDTH - 1;
    if (fxs > fxe) return;
    short xs = (short)fxs;
    short xe = (short)fxe;

    // Start the heights at the first drawn column, measured from the unclamped endpoint
    float yf = Screen_yf0 + (fxs - Screen_x0) * stepf;
    float yc = Screen_yc0 + (fxs - Screen_x0) * stepc;

    for (short ScreenColumn = xs; ScreenColumn <= xe; ScreenColumn++) {  
        float top    = clamp(yc, 0, VGA_HEIGHT - 1);
        float bottom = clamp(yf, 0, VGA_HEIGHT - 1);
        // Remember VGA Y values are flipped, so 0 is the top and HEIGHT is the bottom of the screen
        if (bottom > top) {
            drawVLine(ScreenColumn, (short)top, (short)(bottom - top), WHITE);
        }
        yf += stepf;
        yc += stepc;
    }

    // drawLine((short)Screen_x0, (short)Screen_yf0, (short)Screen_x1, (short)Screen_yf1, WHITE);
    // drawLine((short)Screen_x0, (short)Screen_yc0, (short)Screen_x1, (short)Screen_yc1, WHITE);
    // drawLine((short)Screen_x0, (short)Screen_yf0, (short)Screen_x0, (short)Screen_yc0, WHITE);
    // drawLine((short)Screen_x1, (short)Screen_yf1, (short)Screen_x1, (short)Screen_yc1, WHITE);

}

bool PointInsideSector(float x, float y, sector_t *sector) {

    bool inside = false;

    for (int i = 0, j = sector->NumWalls - 1;
         i < sector->NumWalls;
         j = i++) {

        float xi = sector->wall[i].v1.x;
        float yi = sector->wall[i].v1.y;

        float xj = sector->wall[j].v1.x;
        float yj = sector->wall[j].v1.y;

        bool intersect =
            ((yi > y) != (yj > y)) &&
            (x < (xj - xi) * (y - yi) / (yj - yi) + xi);

        if (intersect) {
            inside = !inside;
        }
    }

    return inside;
}

void RasterizeFloorCeiling(sector_t sectors[], int numSectors) {

    const float d = VGA_WIDTH / 2.0f;

    const float centerX = (VGA_WIDTH - 1.0f) / 2.0f;
    const float centerY = (VGA_HEIGHT - 1.0f) / 2.0f;

    const float cosA = cosf(player.angle);
    const float sinA = sinf(player.angle);

    // Loop through every screen pixel
    for (int y = 0; y < VGA_HEIGHT; y++) {

        for (int x = 0; x < VGA_WIDTH; x++) {

            float nearestDepth = 1.0e30f;
            bool found = false;
            bool isFloor = false;

            // Floor: pixels below the horizon
            if (y > centerY) {

                for (int s = 0; s < numSectors; s++) {

                    float heightDiff =
                        player.height - sectors[s].floor;

                    if (heightDiff <= 0.0f) continue;

                    float depth =
                        heightDiff * d / (y - centerY);

                    if (depth >= nearestDepth) continue;

                    float lateral =
                        (x - centerX) * depth / d;

                    float wx = player.x
                             + depth * cosA
                             + lateral * sinA;

                    float wy = player.y
                             + depth * sinA
                             - lateral * cosA;

                    if (PointInsideSector(wx, wy, &sectors[s])) {
                        nearestDepth = depth;
                        found = true;
                        isFloor = true;
                    }
                }
            }

            // Ceiling: pixels above the horizon
            else {

                for (int s = 0; s < numSectors; s++) {

                    float heightDiff =
                        sectors[s].ceiling - player.height;

                    if (heightDiff <= 0.0f) continue;

                    float depth =
                        heightDiff * d / (centerY - y);

                    if (depth >= nearestDepth) continue;

                    float lateral =
                        (x - centerX) * depth / d;

                    float wx = player.x
                             + depth * cosA
                             + lateral * sinA;

                    float wy = player.y
                             + depth * sinA
                             - lateral * cosA;

                    if (PointInsideSector(wx, wy, &sectors[s])) {
                        nearestDepth = depth;
                        found = true;
                        isFloor = false;
                    }
                }
            }

            // Draw flat floor / ceiling
            if (found) {

                char pixelColor = isFloor ? RED : BLUE;

                drawVLine(x, y, 1, pixelColor);
            }
        }
    }
}

/*
STEPS:
  Sectors
    Find current player's sector
        Keep track, only check for changes
    Organize sectors from farthest to closest
        Sectors in the player's current sector go last, so outside, current, inside
    Loop through the sectors from closest to farthest

  Walls
      From that loop, start rendering the walls
          Apply world translation to center around the player
          Apply clipping against the view frustum
          Use projection to convert 2D -> 3D
          Convert a 3D projection -> screen space
          Use linear interpolation to draw each column of the wall

  List of fncs
    FindCurrentSector()
    SortSectorsByDistance() (closest -> farthest)
    - loop by sectors -
      SortWallsByDistance() (closest -> farthest)
      - loop by walls -
        TransformWallAroundPlayer() -done
        ProjectTo3DSpace()          -done
        ConvertToScreenSpace()      -done
        DrawWallColumns()           -done
*/
void Render(sector_t *sector) {

  float FloorHeight = sector->floor - player.height;
  float CeilHeight =  sector->ceiling - player.height;


  for (int i=0; i<sector->NumWalls; i++) {
    wall_t CurrentWall = sector->wall[i];

    // Translate the 2D wall coordinates around the player. Includes shifting and rotation
    TransformWallAroundPlayer(player, &CurrentWall);

    // Convert 2D coordinates to player's projection view (3D space)
    float x0; float x1; float yf0; float yf1; float yc0; float yc1;
    bool skip = ProjectTo3DSpace(CurrentWall, FloorHeight, CeilHeight, &x0, &x1, &yf0, &yf1, &yc0, &yc1);
    if(skip) continue;

    // Convert 3D coordinates to screen space coordinates x,y
    float Screen_x0 =  ConvertHorizontalFovToScreen  (x0);
    float Screen_x1 =  ConvertHorizontalFovToScreen  (x1);
    float Screen_yf0 = ConvertVerticalFovToScreen    (yf0);
    float Screen_yf1 = ConvertVerticalFovToScreen    (yf1);
    float Screen_yc0 = ConvertVerticalFovToScreen    (yc0);
    float Screen_yc1 = ConvertVerticalFovToScreen    (yc1);
  
    // Draw the wall on the screen
    RasterizeWall(Screen_x0, Screen_x1, Screen_yf0, Screen_yf1, Screen_yc0, Screen_yc1);
  }

}

// Minimap Functions
int MiniMapClip(float x, float y) {

    int code = 0;

    if (x < MAP_X) code |= LEFT;
    else if (x > MAP_X + MAP_WIDTH) code |= RIGHT;

    if (y < MAP_Y) code |= TOP;
    else if (y > MAP_Y + MAP_HEIGHT) code |= BOTTOM;

    return code;
}

int ClipLine(int *x0, int *y0, int *x1, int *y1) {

    int code0 = MiniMapClip(*x0, *y0);
    int code1 = MiniMapClip(*x1, *y1);

    while (1) {

        if (!(code0 | code1)) return 1;

        if (code0 & code1) return 0;

        int codeOut = code0 ? code0 : code1;

        float x, y;

        if (codeOut & TOP) {
            x = *x0 + (*x1 - *x0) *
                (MAP_Y - *y0) / (*y1 - *y0);
            y = MAP_Y;
        }
        else if (codeOut & BOTTOM) {
            x = *x0 + (*x1 - *x0) *
                (MAP_Y + MAP_HEIGHT - *y0) / (*y1 - *y0);
            y = MAP_Y + MAP_HEIGHT;
        }
        else if (codeOut & RIGHT) {
            y = *y0 + (*y1 - *y0) *
                (MAP_X + MAP_WIDTH - *x0) / (*x1 - *x0);
            x = MAP_X + MAP_WIDTH;
        }
        else {
            y = *y0 + (*y1 - *y0) *
                (MAP_X - *x0) / (*x1 - *x0);
            x = MAP_X;
        }

        if (codeOut == code0) {
            *x0 = (int)x;
            *y0 = (int)y;
            code0 = MiniMapClip(*x0, *y0);
        }
        else {
            *x1 = (int)x;
            *y1 = (int)y;
            code1 = MiniMapClip(*x1, *y1);
        }
    }
}

void MiniMap(wall_t wall[], int numWalls) {

  // Draw walls
  for (int i = 0; i < numWalls; i++) {
    int sx[2], sy[2];
    wall_t CurrentWall = wall[i];

    TransformWallAroundPlayer(player, &CurrentWall);

    sx[0] = MAP_CENTER_X + CurrentWall.v1.x * MAP_SCALE;
    sy[0] = MAP_CENTER_Y + CurrentWall.v1.y * MAP_SCALE;

    sx[1] = MAP_CENTER_X + CurrentWall.v2.x * MAP_SCALE;
    sy[1] = MAP_CENTER_Y + CurrentWall.v2.y * MAP_SCALE;

    // Clip wall to MiniMap boundary
    if (ClipLine(&sx[0], &sy[0], &sx[1], &sy[1])) {
        drawLine(sx[0], sy[0], sx[1], sy[1], WHITE);
    }
  }

  // Draw MiniMap boundary
  drawRect(MAP_X, MAP_Y,
          MAP_WIDTH, MAP_HEIGHT, WHITE);

  // Draw Player
  fillCircle(MAP_CENTER_X,
            MAP_CENTER_Y, 1, RED);
}

// Protothreads //

// sector_t sector;
// wall_t wall[4];

// Rendering on core 0
static PT_THREAD (protothread_render(struct pt *pt))
{
    // Mark beginning of thread
    PT_BEGIN(pt);

    // Render setup
    // Use temporarily: https://coordinategrid.com/
    // init_wall(&wall[0], 4, 2, 8, 2); // Initialize wall with coordinates
    // init_wall(&wall[1], 8, 2, 8, -2); // Initialize wall with coordinates
    // init_wall(&wall[2], 8, -2, 4, -2); // Initialize wall with coordinates
    // init_wall(&wall[3], 4, -2, 4, 2); // Initialize wall with coordinates
    /*
    init_wall(&wall[0], 6, 4, 6, -4); // Initialize wall with coordinates
    init_wall(&wall[1], -1, 5, -1, 10); // Initialize wall with coordinates
    init_wall(&wall[2], -1, 10, 1, 10); // Initialize wall with coordinates
    init_wall(&wall[3], 1, 10, 1, 5); // Initialize wall with coordinates

    // init_wall(&wall[0], 10, 0, 10, 1); // Initialize wall with coordinates

    sector[0].NumWalls = 4;
    sector[0].floor = 0;
    sector[0].ceiling = 1;
    sector[0].wall[0] = wall[0];
    sector[0].wall[1] = wall[1];
    sector[0].wall[2] = wall[2];
    sector[0].wall[3] = wall[3];
    */

    while(1) {
      // Wait for the signal that the buffer's changed
      PT_YIELD_UNTIL(pt, draw_start_signal()) ;
      // Clear the buffer
      clearLowFrame(0, BLACK);
      // Tell core 1 to draw as well  
      PT_SEM_SDK_SIGNAL(pt, &draw_semaphore);

      // Draw floor and ceiling first
      RasterizeFloorCeiling(sector, NUM_SECTORS);

      for (int i = 0; i < NUM_SECTORS; i++) {
          Render(&sector[i]);
      }

      static char AngleStr[32];
      // snprintf(AngleStr, sizeof(int), "%d", (int)bam_to_angle(player.angle));        
      snprintf(AngleStr, sizeof(int), "%d", (int) (player.angle * 180.0/M_PI));        
      drawTextGLCD(10, 10, "Angle:", WHITE, BLACK);
      drawTextGLCD(10, 20, AngleStr, WHITE, BLACK);

     // NEVER exit while
    } // END WHILE(1)
  PT_END(pt);
} // animation thread

// ==================================================
// === Keypad thread 
// ==================================================
// This thread runs on core 1. Controls player movements via keypad
static PT_THREAD (protothread_keypad(struct pt *pt))
{
    // Indicate thread beginning
    PT_BEGIN(pt) ;

    // Some variables
    static int i ;
    static uint32_t keypad ;

    // State Machine Variables
    static enum DebouncerState DebounceState = NotPressed;
    static int PotentialKeypress = -1;

    static const float TWO_PI       = 2.0f*M_PI;
    static const float FIVE_DEGREES = 0.0872665f;

    while(1) {

      // Scan the keypad!
      for (i=0; i<KEYROWS; i++) {
          // Set a row low
          gpio_put_masked((0xF << BASE_KEYPAD_PIN),
                          (scancodes[i] << BASE_KEYPAD_PIN)) ;
          // Small delay required
          sleep_us(1) ;
          // Read the keycode
          keypad = ((gpio_get_all() >> BASE_KEYPAD_PIN) & 0x7F) ;
          // Break if button(s) are pressed
          if ((~keypad) & button) break ;
      }
      // If we found a button . . .
      if ((~keypad) & button) {
          // Look for a valid keycode.
          for (i=0; i<NUMKEYS; i++) {
              if (keypad == keycodes[i]) break ;
          }
          // If we don't find one, report invalid keycode
          if (i==NUMKEYS) (i = -1) ;
      }
      // Otherwise, indicate invalid/non-pressed buttons
      else (i=-1) ;

      // Print key to terminal
      // printf("\n%d", i) ;

      // Debouncing State Machine //
      switch (DebounceState) {
        case NotPressed:
          if(i != -1) {
            DebounceState = MaybePressed;
            PotentialKeypress = i;
          }
          break;
        case MaybePressed:
          DebounceState = (i == PotentialKeypress) ? Pressed : NotPressed;
          break;
        case Pressed:
          DebounceState = (i == PotentialKeypress) ? Pressed : MaybeNotPressed;
          break;
        case MaybeNotPressed:
          DebounceState = (i == PotentialKeypress) ? Pressed : NotPressed;
          break;
        default:
          DebounceState = NotPressed;
          PotentialKeypress = -1;
      }

      // Post the current keypressed to a global
      CurrentKeyPressed = (DebounceState != NotPressed) ? PotentialKeypress : -1;

      // =================================
      // Keypad Player Movement
      // =================================
      float movement = 1;

        switch (CurrentKeyPressed) {
            // Forward
            case 2:
            //   player.x += cos_lut[player.angle] * movement;
            //   player.y += sin_lut[player.angle] * movement;
              player.x += cosf(player.angle) * movement;
              player.y += sinf(player.angle) * movement;
              break;

            // Backward
            case 5:
            //   player.x -= cos_lut[player.angle] * movement;
            //   player.y -= sin_lut[player.angle] * movement;
              player.x -= cosf(player.angle) * movement;
              player.y -= sinf(player.angle) * movement;
              break;

            // Strafe Left
            case 4:
            //   player.x -= sin_lut[player.angle] * movement;
            //   player.y += cos_lut[player.angle] * movement;
              player.x -= sinf(player.angle) * movement;
              player.y += cosf(player.angle) * movement;
              break;

            // Strafe Right
            case 6:
            //   player.x += sin_lut[player.angle] * movement;
            //   player.y -= cos_lut[player.angle] * movement;
              player.x += sinf(player.angle) * movement;
              player.y -= cosf(player.angle) * movement;
              break;

            // Fly Up
            case 7:
              player.height += movement;
              break;

            // Fly Down
            case 8:
              player.height -= movement;
              break;

            // Rotate Left  
            case 1:
              // player.angle -= 5;
              player.angle += FIVE_DEGREES;
              if (player.angle >= TWO_PI) player.angle -= TWO_PI;
              break;

            // Rotate Right
            case 3:
              // player.angle += 5;
              player.angle -= FIVE_DEGREES;
              if (player.angle < 0.0f) player.angle += TWO_PI;
              break;

            default:
              break;
        }

        
        // if(player.angle > 2*M_PI) {player.angle -= 2*M_PI;}
        // else if(player.angle < 2*M_PI) {player.angle += 2*M_PI;}

      PT_YIELD_usec(100000) ;    //30000
    }
    // Indicate thread end
    PT_END(pt) ;
}


// ==================================================
// === Serial thread 
// ==================================================
// This thread runs on core 1. Controls player movements via serial terminal for debug
static PT_THREAD (protothread_serial(struct pt *pt))
{
    PT_BEGIN(pt) ;
    static char classifier ;
    float movement = 1;

    while(1) {
        sprintf(pt_serial_out_buffer, "input a command: (w,a,s,d)\n");
        serial_write ;
        // spawn a thread to do the non-blocking serial read
        serial_read ;
        // convert input string to number
        sscanf(pt_serial_in_buffer,"%c", &classifier) ;

        // switch (classifier) {
            // // Forward
            // case 'w':
            // //   player.x += cos_lut[player.angle] * movement;
            // //   player.y += sin_lut[player.angle] * movement;
            //   player.x += cosf(player.angle) * movement;
            //   player.y += sinf(player.angle) * movement;
            //   break;

            // // Backward
            // case 'a':
            // //   player.x -= cos_lut[player.angle] * movement;
            // //   player.y -= sin_lut[player.angle] * movement;
            //   player.x -= cosf(player.angle) * movement;
            //   player.y -= sinf(player.angle) * movement;
            //   break;

            // // Strafe Left
            // case 's':
            // //   player.x -= sin_lut[player.angle] * movement;
            // //   player.y += cos_lut[player.angle] * movement;
            //   player.x -= sinf(player.angle) * movement;
            //   player.y += cosf(player.angle) * movement;
            //   break;

            // // Strafe Right
            // case 'd':
            // //   player.x += sin_lut[player.angle] * movement;
            // //   player.y -= cos_lut[player.angle] * movement;
            //   player.x += sinf(player.angle) * movement;
            //   player.y -= cosf(player.angle) * movement;
            //   break;

        //     // Fly Up
        //     case 'z':
        //       player.height += movement;
        //       break;

        //     // Fly Down
        //     case 'x':
        //       player.height -= movement;
        //       break;

        //     // Rotate Left  
        //     case 'q':
        //       player.angle -= 1;
        //       break;

        //     // Rotate Right
        //     case 'e':
        //       player.angle += 1;
        //       break;

        //     default:
        //       break;
        // }
    }
    PT_END(pt) ;
}


// ==================================================
// === Minimap Thread
// ==================================================
static PT_THREAD (protothread_minimap(struct pt *pt))
{
    PT_BEGIN(pt);

    while (1) {
        PT_SEM_SDK_WAIT(pt, &draw_semaphore) ;

        for (int i = 0; i < NUM_SECTORS; i++) {
            MiniMap(sector[i].wall, sector[i].NumWalls);
        }
    }

    PT_END(pt);
}


// ========================================
// === core 1 main -- started in main below
// ========================================
void core1_main(){
  // Add keypad movement thread
  pt_add_thread(protothread_keypad) ;
  // DEBUG PROTOTHREAD
  pt_add_thread(protothread_serial) ;
  // Minimap protothread
  pt_add_thread(protothread_minimap);
  // Start the scheduler
  pt_schedule_start ;
}

// ========================================
// === main
// ========================================
// USE ONLY C-sdk library
int main(){
  set_sys_clock_khz(150000, true) ;
  // initialize stio
  stdio_init_all() ;

  // set up LED gpio 25
  gpio_init(LED_PIN) ;  
  gpio_set_dir(LED_PIN, GPIO_OUT) ;
  gpio_put(LED_PIN, true);

  // initialize VGA
  initVGA() ;
  
  ////////////////// KEYPAD INITS ///////////////////////
  // Initialize the keypad GPIO's
  gpio_init_mask((0x7F << BASE_KEYPAD_PIN)) ;
  gpio_set_dir((BASE_KEYPAD_PIN+4), GPIO_IN);
  gpio_set_dir((BASE_KEYPAD_PIN+5), GPIO_IN);
  gpio_set_dir((BASE_KEYPAD_PIN+6), GPIO_IN);
  // Set row-pins to output
  gpio_set_dir_out_masked((0xF << BASE_KEYPAD_PIN)) ;
  // Set all output pins to low
  gpio_put_masked((0xF << BASE_KEYPAD_PIN), (0xF << BASE_KEYPAD_PIN)) ;
  // Turn on pulldown resistors for column pins (on by default)
  gpio_pull_up((BASE_KEYPAD_PIN+4)) ;
  gpio_pull_up((BASE_KEYPAD_PIN+5)) ;
  gpio_pull_up((BASE_KEYPAD_PIN+6)) ;

  // init_lookup_tables();

  init_player(&player);
  init_all_sectors();

  // start core 1 
  multicore_reset_core1();
  multicore_launch_core1(&core1_main);

  // add threads
  pt_add_thread(protothread_render);

  // start scheduler
  pt_schedule_start ;
} 