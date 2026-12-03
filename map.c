#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "map.h"
const char *mapNames[NUM_MAPS]={"Meadow","Lake","Canyon"};
static const char *maps[NUM_MAPS][ROWS]={
    {
            "................",
            "...#........#...",
            "................",
            ".....##.........",
            ".....#.......#..",
            ".............#..",
            "..#.............",
            "..#......##.....",
            "..........#.....",
            "................",
            "....#......#....",
            "....#......#....",
            "................",
            ".##.........#...",
            "................",
            "................"
    },
    {
        
            "................",
            "...........#....",
            "..###...........",
            ".....??????.....",
            "....????????....",
            "...??????????...",
            "...??????????...",
            "...??????????...",
            "...??????????...",
            "....????????##..",
            ".....??????.....",
            "................",
            "...##.......##..",
            "................",
            "........##......",
            "................"
    },
    {
            "................",
            "................",
            "..#..........#..",
            "................",
            "####..####..####",
            "................",
            "................",
            "................",
            "................",
            "................",
            "................",
            "##..####..####..",
            "................",
            "..#..........#..",
            "................",
            "................"
    }
};
char grid[ROWS][COLS];
static Texture2D grassTex, stoneTex,waterTex;
void LoadMapTextures(void){
    grassTex = LoadTexture("assets/grass.png");
    stoneTex = LoadTexture("assets/stone.png");
    waterTex=LoadTexture("assets/water.png");
}
void UnloadMapTextures(void){
    UnloadTexture(grassTex);
    UnloadTexture(stoneTex);
    UnloadTexture(waterTex);
}
void LoadMap(int index){
    for(int r=0;r<ROWS;r++){
        const char *row=maps[index][r];
        int len=strlen(row);
        for(int c=0;c<COLS;c++){
            grid[r][c]=(c<len)?row[c]:'.';
        }
    }
}
void DrawMap(void) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            Texture2D tex=grassTex;
            if(grid[r][c] == '#'){
                tex=stoneTex;
            }
            else if(grid[r][c]=='?'){
               tex=waterTex;
            }
            Rectangle src  = { 0, 0, tex.width, tex.height };
            Rectangle dest = { c * TILE_SIZE, r * TILE_SIZE, TILE_SIZE, TILE_SIZE };
            DrawTexturePro(tex, src, dest, (Vector2){0, 0}, 0, WHITE);
        }
    }
}
