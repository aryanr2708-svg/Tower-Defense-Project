//#ifndef MAP_H
//#define MAP_H
#define TILE_SIZE 40
#define ROWS 16
#define COLS 16
#define NUM_MAPS 3
extern char grid[ROWS][COLS];
extern const char *mapNames[NUM_MAPS];
void LoadMap(int index);
void DrawMap(void);
void LoadMapTextures(void);
void UnloadMapTextures(void);
//endif