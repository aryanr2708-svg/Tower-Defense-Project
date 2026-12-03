#include <math.h>
#include <time.h>
#include <string.h>
#include "raylib.h"
#include "map.h"
#define SCREEN_W (COLS*TILE_SIZE)
#define TOOLBAR_H 70
#define SCREEN_H (ROWS*TILE_SIZE + TOOLBAR_H)
#define TOOLBAR_Y (ROWS*TILE_SIZE + 8)
#define MAX_ENEMIES 150
#define GAME_LENGTH 60.0f
#define SWARM_TIME 45.0f
#define MAX_DEFENDERS 30
#define DEFENDER_LIMIT 15
#define ENEMY_REACH 30
#define SPRITE_OFFSET 90
typedef enum{SOLDIER,TANK,ABSORBER} DefenderType;
typedef enum{MENU,PLACE_TOWER,PLAYING,LOST,WON} GameState;
typedef enum{E_SOLDIER,E_TANK,E_PLANE} EnemyType;
Texture2D defenderTex[3];
typedef struct{
    int row,col;
    DefenderType type;
    float cooldown,flash,shotX,shotY,hp,angle;
    bool active;
}Defender;
Defender defenders[MAX_DEFENDERS];
typedef struct{
    float x,y,speed,hp,maxHp,attackCooldown,angle;
    int damage,reward;
    bool active;
    EnemyType type;
}Enemy;
Enemy enemies[MAX_ENEMIES];
typedef struct{
    int row,col;
    float hp, maxHp;
} Tower;
//stats of enemies
float enemyHp[3]    ={100,500,600};
float enemySpeed[3] ={50,30,90};
int enemyDamage[3]={20,75,50};
int enemyReward[3]={50,100,50};
float enemyRadius[3]={10,14,8};
//stats of each defender
int defenderCost[3]={50,150,200};
float defenderHp[3]={100,500,600};
float defenderRange[3] ={130,100,0};
float defenderDamage[3]={20,75,0};
float defenderRate[3]  ={0.5f,1.5f,0};
const char* defenderNames[3]={"Soldier","Tank","Absorber"};
bool PlaceDefender(int row,int col,DefenderType type){
    for(int i=0;i<MAX_DEFENDERS;i++){
        if(!defenders[i].active){
            defenders[i].row=row;
            defenders[i].col=col;
            defenders[i].hp=defenderHp[type];
            defenders[i].type=type;
            defenders[i].cooldown=0;
            defenders[i].flash=0;
            defenders[i].active=true;
            grid[row][col]='D';
            defenders[i].angle=0;
            return true;
        }
    }
    return false;
}
int field[2][ROWS][COLS]; //0=soldier, 1=tank
bool Blocked(int r,int c, bool waterBlock){
    char g=grid[r][c];
    return g=='#' || (waterBlock && g=='?');
}
void BuildField(int f[ROWS][COLS],bool waterBlock,int tr,int tc){
    static int qr[ROWS*COLS], qc[ROWS*COLS];
    for(int r=0;r<ROWS;r++){
        for(int c=0;c<COLS;c++){
            f[r][c]=-1;
        }
    }
    int head=0, tail=0;
    f[tr][tc]=0;
    qr[tail]=tr;
    qc[tail]=tc;
    tail++;
    while(head<tail){
        int r=qr[head],c=qc[head];
        head++;
        for(int dr=-1;dr<=1;dr++){
            for(int dc=-1;dc<=1;dc++){
                if(dr==0 && dc==0) continue;
                int nr=r+dr, nc=c+dc;
                if(nr<0 || nr>=ROWS || nc<0 || nc>=COLS) continue;
                if(f[nr][nc]!=-1) continue;
                if(Blocked(nr,nc,waterBlock)) continue;
                if(dr!=0 && dc!=0){ //diagonal
                    if(Blocked(r,nc,waterBlock) || Blocked(nr,c,waterBlock)) continue;
                }
                f[nr][nc]=f[r][c]+1;
                qr[tail]=nr;
                qc[tail]=nc;
                tail++;
            }
        }
    }
}
void Build_Field(int tr,int tc){
    BuildField(field[0], true,  tr, tc);
    BuildField(field[1], false, tr, tc);
}
int SpawnEnemy(EnemyType type){
    for(int i=0;i<MAX_ENEMIES;i++){
        if(!enemies[i].active){
            int tries=0;
            bool valid;
            do{
                int side=GetRandomValue(0,3);
                int posX = GetRandomValue(0,COLS-1)*TILE_SIZE + TILE_SIZE/2;
                int posY = GetRandomValue(0,ROWS-1)*TILE_SIZE + TILE_SIZE/2;
                if(side==0){ //top
                    enemies[i].x=posX; enemies[i].y=0;
                }
                else if(side==1){ //right
                    enemies[i].x=COLS*TILE_SIZE; enemies[i].y=posY;
                }
                else if(side==2){  //bottom
                    enemies[i].x=posX; enemies[i].y=ROWS*TILE_SIZE;
                }    
                else{  //left
                    enemies[i].x=0; enemies[i].y=posY;
                }
                valid =true;
                if(type!=E_PLANE){
                    int c=enemies[i].x/TILE_SIZE;
                    if(c>=COLS) c=COLS-1;
                    int r=enemies[i].y/TILE_SIZE;
                    if(r>=ROWS) r=ROWS-1;
                    valid=field[type==E_TANK?1:0][r][c]>=0;
                }
                tries++;
            }while(!valid && tries<30);
            enemies[i].type=type;
            enemies[i].angle=0;
            enemies[i].hp=enemyHp[type];
            enemies[i].maxHp=enemyHp[type];
            enemies[i].speed=enemySpeed[type];
            enemies[i].damage=enemyDamage[type];
            enemies[i].reward=enemyReward[type];
            enemies[i].attackCooldown=0;
            enemies[i].active=true;
            return i;
        }
    }
    return -1;
}
int CountDefenders(void){
    int n=0;
    for(int i=0;i<MAX_DEFENDERS;i++){
        if(defenders[i].active) n++;
    }
    return n;
}
void ResetRound(void){
    memset(enemies,0,sizeof(enemies));  //sets all bytes to 0 so that actives become false
    memset(defenders,0,sizeof(defenders));
}
float CenterX(int col){ return col*TILE_SIZE + TILE_SIZE/2; }
float CenterY(int row){ return row*TILE_SIZE + TILE_SIZE/2; }
float Dist(float x1,float y1,float x2,float y2){
    float dx=x2-x1, dy=y2-y1;
    return sqrtf(dx*dx+dy*dy);
}
void DrawSprite(Texture2D tex, float cx, float cy, float size,float angle){
    Rectangle src  = { 0, 0, tex.width, tex.height };
    Rectangle dest = { cx, cy, size, size };
    DrawTexturePro(tex, src, dest, (Vector2){size/2, size/2}, angle, WHITE);
}
void DrawBar(float x,float y,float w,float frac){ //health bar of towers
    Color c = (frac > 0.3f) ? GREEN : RED;
    DrawRectangle(x, y, w*frac, 4, c);
}
Texture2D enemyTex[3];
float enemySize[3]={30, 42, 34}; 
int main(void){
    InitWindow(SCREEN_W, SCREEN_H, "Tower Defense");
    defenderTex[SOLDIER] = LoadTexture("assets/user_soldier.png");
    defenderTex[TANK] = LoadTexture("assets/user_tank.png");
    defenderTex[ABSORBER] = LoadTexture("assets/absorber.png");
    enemyTex[E_SOLDIER] = LoadTexture("assets/enemy_soldier.png");
    enemyTex[E_TANK] = LoadTexture("assets/enemy_tank.png");
    enemyTex[E_PLANE]  = LoadTexture("assets/enemy_plane.png");
    LoadMapTextures();
    SetTargetFPS(60);
    SetRandomSeed(time(NULL));
    GameState state = MENU;
    Tower tower;
    int btw=240,bth=60,gap=30;
    int startY=200;
    Rectangle buttons[NUM_MAPS];
    for(int i=0;i<NUM_MAPS;i++){
        buttons[i]=(Rectangle){(SCREEN_W-btw)/2,startY+i*(bth+gap),btw,bth};
    }
    float spawnTimer=0;
    int money=0;
    DefenderType selectedDefender=SOLDIER;
    Rectangle toolbar[3];
    for(int i=0;i<3;i++){
        toolbar[i]=(Rectangle){10+i*160, TOOLBAR_Y, 150, 54};
    }
    float gameTime=0;
    bool swarmDone=false;
    int lastreward=0;
    float rewardtimer=0;
    while(!WindowShouldClose()){
        float dt = GetFrameTime();
        //update
        if(state==MENU){
            if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePos = GetMousePosition();
                for(int i=0;i<NUM_MAPS;i++){
                    if(CheckCollisionPointRec(mousePos,buttons[i])){
                        LoadMap(i);
                        state=PLACE_TOWER;
                    }
                }
            }
        }
        else if(state==PLACE_TOWER){
            if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                int col= GetMouseX()/TILE_SIZE;
                int row=GetMouseY()/TILE_SIZE;
                if(row>=0 && row<ROWS && col>=0 && col<COLS){
                    if(grid[row][col]=='.'){
                        tower.row=row;
                        tower.col=col;
                        tower.hp=tower.maxHp=500;
                        money=1000;
                        grid[row][col]='T';
                        Build_Field(row, col);
                        state=PLAYING;
                    }
                }
            }
        }
        else if(state==PLAYING){
            gameTime+=dt;
            if(rewardtimer>0){
                rewardtimer-=dt;
            }
            float interval=2.0f-1.2f*(gameTime/GAME_LENGTH);
            spawnTimer+=dt;
            if(spawnTimer>=interval){
                int r=GetRandomValue(0,99);
                EnemyType t=(r<50)?E_SOLDIER:(r<80)?E_PLANE:E_TANK;
                SpawnEnemy(t);
                spawnTimer=0;
            }
            if(gameTime>=SWARM_TIME && !swarmDone){
                for(int s=0;s<15;s++){
                    EnemyType st=(EnemyType)(s%3);
                    int idx=SpawnEnemy(st);
                    if(idx!=-1){
                        enemies[idx].hp=enemies[idx].maxHp=enemyHp[st]*0.6f;
                        enemies[idx].reward=enemyReward[st]/2;
                    }
                }
                swarmDone=true;
            }
            for(int d=0;d<MAX_DEFENDERS;d++){  //shooting nearest enemy
                if(!defenders[d].active) continue;
                defenders[d].cooldown-=dt;
                defenders[d].flash-=dt;
                if(defenderDamage[defenders[d].type]==0) continue;
                if(defenders[d].cooldown>0) continue;
                float dx=CenterX(defenders[d].col);
                float dy=CenterY(defenders[d].row);
                int best=-1;
                float bestDist=defenderRange[defenders[d].type];
                for(int e=0;e<MAX_ENEMIES;e++){
                    if(!enemies[e].active) continue;
                    float dist=Dist(dx,dy,enemies[e].x,enemies[e].y);
                    if(dist<=bestDist){
                        bestDist=dist;
                        best=e;
                    }
                }
                if(best!=-1){
                    enemies[best].hp-=defenderDamage[defenders[d].type];
                    defenders[d].cooldown=defenderRate[defenders[d].type];
                    defenders[d].flash=0.1f;
                    defenders[d].shotX=enemies[best].x;
                    defenders[d].shotY=enemies[best].y;
                    defenders[d].angle = atan2f(enemies[best].y-dy, enemies[best].x-dx)*RAD2DEG + SPRITE_OFFSET;
                    if(enemies[best].hp<=0){
                        enemies[best].active=false;
                        money+=enemies[best].reward;
                        lastreward=enemies[best].reward;
                        rewardtimer=1.0f;
                    }
                }
            }
            float tx=CenterX(tower.col);
            float ty=CenterY(tower.row);
            for(int e=0;e<MAX_ENEMIES;e++){
                if(!enemies[e].active) continue;
                enemies[e].attackCooldown-=dt;
                int target=-1;
                float best=ENEMY_REACH;
                for(int d=0;d<MAX_DEFENDERS;d++){
                    if(!defenders[d].active) continue;
                    float dist=Dist(enemies[e].x,enemies[e].y,CenterX(defenders[d].col),CenterY(defenders[d].row));
                    if(dist<=best){
                        best=dist;
                        target=d;
                    }
                }
                float distT=Dist(enemies[e].x,enemies[e].y,tx,ty);
                if(target!=-1){
                    if(enemies[e].attackCooldown<=0){
                        defenders[target].hp-=enemies[e].damage;
                        enemies[e].attackCooldown=1.0f;
                        if(defenders[target].hp<=0){
                            defenders[target].active=false;
                            grid[defenders[target].row][defenders[target].col]='.';
                        }
                    }
                }
                else if(distT<=ENEMY_REACH){
                    if(enemies[e].attackCooldown<=0){
                        tower.hp-=enemies[e].damage;
                        enemies[e].attackCooldown=1.0f;
                    }
                }
                else{
                    float mx=tx, my=ty; //waypoint to walk towards; planes fly straight at the tower
                    if(enemies[e].type!=E_PLANE){
                        int t=(enemies[e].type==E_TANK)?1:0;
                        int c=(int)(enemies[e].x/TILE_SIZE);
                        int r=(int)(enemies[e].y/TILE_SIZE);
                        if(c>=COLS) c=COLS-1;
                        if(r>=ROWS) r=ROWS-1;
                        if(c<0) c=0;
                        if(r<0) r=0;
                        int bestVal=field[t][r][c];
                        int bestR=r, bestC=c;
                        for(int dr=-1;dr<=1;dr++){
                            for(int dc=-1;dc<=1;dc++){
                                if(dr==0 && dc==0) continue;
                                int nr=r+dr, nc=c+dc;
                                if(nr<0 || nr>=ROWS || nc<0 || nc>=COLS) continue;
                                int v=field[t][nr][nc];
                                if(v<0) continue; //wall, or water this enemy cannot cross
                                if(dr!=0 && dc!=0){ //do not cut a diagonal through a blocked corner
                                    if(Blocked(r,nc,t==0) || Blocked(nr,c,t==0)) continue;
                                }
                                if(bestVal<0 || v<bestVal){
                                    bestVal=v;
                                    bestR=nr;
                                    bestC=nc;
                                }
                            }
                        }
                        if(bestR!=r || bestC!=c){
                            mx=CenterX(bestC);
                            my=CenterY(bestR);
                        }
                    }
                    float dT=Dist(enemies[e].x,enemies[e].y,mx,my);
                    if(dT>0.001f){
                        enemies[e].angle = atan2f(my-enemies[e].y, mx-enemies[e].x)*RAD2DEG + SPRITE_OFFSET;
                        float step=enemies[e].speed*dt;
                        if(step>dT) step=dT;
                        enemies[e].x+=(mx-enemies[e].x)/dT*step;
                        enemies[e].y+=(my-enemies[e].y)/dT*step;
                    }
                }
            }
            if(tower.hp<=0){
                state=LOST;
            }
            else if(gameTime>=GAME_LENGTH){
                state=WON;
            }
            if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                Vector2 mousePos=GetMousePosition();
                bool onToolbar=false;
                for(int i=0;i<3;i++){
                    if(CheckCollisionPointRec(mousePos,toolbar[i])){
                        selectedDefender=i;
                        onToolbar=true;
                    }
                }
                if(!onToolbar){
                    int col=GetMouseX()/TILE_SIZE;
                    int row=GetMouseY()/TILE_SIZE;
                    if(row>=0 && row<ROWS && col>=0 && col<COLS){
                        if(grid[row][col]=='.' && money>=defenderCost[selectedDefender] && CountDefenders()<DEFENDER_LIMIT){
                            if(PlaceDefender(row,col,selectedDefender)){
                                money-=defenderCost[selectedDefender];
                            }
                        }
                    }
                }
            }
        }
        else if(state==LOST || state==WON){
            if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                ResetRound();
                gameTime=0;
                rewardtimer=0; 
                spawnTimer=0;
                swarmDone=false;
                state=MENU;
            }
        }
        BeginDrawing(); //draw
        ClearBackground(DARKGREEN);
        if(state==MENU){
            int titleW = MeasureText("Select a Map", 36);
            DrawText("Select a Map", (SCREEN_W-titleW)/2, 100, 36, WHITE);
            for(int i=0;i<NUM_MAPS;i++){
                bool hovered= CheckCollisionPointRec(GetMousePosition(),buttons[i]);
                Color btncolor=hovered? YELLOW:LIGHTGRAY;
                DrawRectangleRec(buttons[i], btncolor);
                if(hovered) DrawRectangleLinesEx(buttons[i], 3, WHITE);
                int textW = MeasureText(mapNames[i], 28);
                DrawText(mapNames[i],buttons[i].x + (buttons[i].width - textW)/2,buttons[i].y + (buttons[i].height - 28)/2,28, BLACK);
            }
        }
        else if(state==PLACE_TOWER){
            DrawMap();
            DrawText("Click a tile to place your tower",(SCREEN_W-MeasureText("Click a tile to place your tower",24))/2,TOOLBAR_Y+10,24,WHITE);
            int col=GetMouseX()/TILE_SIZE;
            int row=GetMouseY()/TILE_SIZE;
            if(row>=0 && row<ROWS && col>=0 && col<COLS){
                Color c=(grid[row][col]=='.')? GREEN:RED;
                DrawRectangleLines(col*TILE_SIZE,row*TILE_SIZE,TILE_SIZE,TILE_SIZE,c);
            }
        }
        else if(state==PLAYING){
            DrawMap();
            DrawRectangle(0,0,120,28,Fade(BLACK,0.5f));
            DrawText(TextFormat("Time: %d",(int)(GAME_LENGTH-gameTime)+1),8,5,20,WHITE);
            DrawText(TextFormat("Defenders: %d/%d",CountDefenders(),DEFENDER_LIMIT),135,5,20,WHITE);
            DrawRectangle(tower.col*TILE_SIZE, tower.row*TILE_SIZE, TILE_SIZE, TILE_SIZE, GOLD);
            DrawRectangleLines(tower.col*TILE_SIZE, tower.row*TILE_SIZE, TILE_SIZE, TILE_SIZE, BLACK);
            DrawBar(tower.col*TILE_SIZE,tower.row*TILE_SIZE-6,TILE_SIZE,tower.hp/tower.maxHp);
            if(rewardtimer>0){
                DrawText(TextFormat("+Rs.%d",lastreward),SCREEN_W-120,5,24,Fade(GOLD,rewardtimer));
            }
            for(int d=0;d<MAX_DEFENDERS;d++){
                if(!defenders[d].active) continue;
                Texture2D tex=defenderTex[defenders[d].type];
                DrawSprite(defenderTex[defenders[d].type], CenterX(defenders[d].col), CenterY(defenders[d].row), TILE_SIZE, defenders[d].angle);
                if(defenders[d].flash>0){
                    DrawLineEx((Vector2){CenterX(defenders[d].col),CenterY(defenders[d].row)},(Vector2){defenders[d].shotX,defenders[d].shotY},2,YELLOW);
                }
                DrawBar(defenders[d].col*TILE_SIZE,defenders[d].row*TILE_SIZE-6,TILE_SIZE,defenders[d].hp/defenderHp[defenders[d].type]);
            }
            for(int e=0;e<MAX_ENEMIES;e++){
                if(enemies[e].active){
                    EnemyType t=enemies[e].type;
                    Color ec=(t==E_TANK)? MAROON : (t==E_PLANE)? ORANGE : RED;
                    DrawSprite(enemyTex[t],enemies[e].x,enemies[e].y,enemySize[t],enemies[e].angle);
                    DrawBar(enemies[e].x-12,enemies[e].y-enemySize[t]/2-6,24,enemies[e].hp/enemies[e].maxHp);
                }
            }
            int hc=GetMouseX()/TILE_SIZE;
            int hr=GetMouseY()/TILE_SIZE;
            if(hr>=0 && hr<ROWS && hc>=0 && hc<COLS){
                bool ok=(grid[hr][hc]=='.' && money>=defenderCost[selectedDefender] && CountDefenders()<DEFENDER_LIMIT);
                DrawRectangleLines(hc*TILE_SIZE,hr*TILE_SIZE,TILE_SIZE,TILE_SIZE,ok? GREEN:RED);
            }
            for(int i=0;i<3;i++){
                bool afford = money>=defenderCost[i];
                Rectangle r = toolbar[i];
                DrawRectangleRec(r, afford ? WHITE : LIGHTGRAY);
                if(selectedDefender==i){
                    DrawRectangleLinesEx(r,3,YELLOW);
                }
                Texture2D t = defenderTex[i];
                Rectangle src = {0,0,t.width,t.height};
                Rectangle dst = {r.x+5, r.y+5, r.height-10, r.height-10};
                DrawTexturePro(t, src, dst, (Vector2){0,0}, 0, afford ? WHITE : Fade(WHITE,0.4f));
                int tx = r.x + r.height;
                DrawText(defenderNames[i], tx, r.y+9, 18, BLACK);
                DrawText(TextFormat("Rs.%d",defenderCost[i]), tx, r.y+30, 18, afford ? DARKGREEN : MAROON);
            }
            const char *moneyText = TextFormat("Money: Rs.%d", money);
            int mw = MeasureText(moneyText, 16);
            DrawText(moneyText, SCREEN_W - mw - 8, TOOLBAR_Y + 19, 16, GOLD);
        }
        else if(state==LOST){
            DrawMap();
            DrawRectangle(0,0,SCREEN_W,SCREEN_H,Fade(BLACK,0.6f));
            int w=MeasureText("TOWER DESTROYED",40);
            DrawText("TOWER DESTROYED",(SCREEN_W-w)/2,280,40,RED);
            int w2=MeasureText("Click to return to menu",22);
            DrawText("Click to return to menu",(SCREEN_W-w2)/2,340,22,WHITE);
        }
        else if(state==WON){
            DrawMap();
            DrawRectangle(0,0,SCREEN_W,SCREEN_H,Fade(BLACK,0.6f));
            int w=MeasureText("YOU SURVIVED!",40);
            DrawText("YOU SURVIVED!",(SCREEN_W-w)/2,280,40,GOLD);
            int w2=MeasureText("Click to return to menu",22);
            DrawText("Click to return to menu",(SCREEN_W-w2)/2,340,22,WHITE);
        }
        EndDrawing();
    }
    UnloadMapTextures();
    for(int i = 0; i < 3; i++) UnloadTexture(defenderTex[i]);
    for(int i = 0; i < 3; i++) UnloadTexture(enemyTex[i]);
    CloseWindow();
    return 0;
}