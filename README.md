Tower Defense

A small tower defense game written in C with the raylib library, loosely inspired by Clash of Clans. Pick a map, place your tower, build defenders with the money you earn from kills, and survive for one minute.


How to play
Pick one of the three maps from the menu: Meadow, Lake or Canyon.
Click a grass tile to place your main tower. Rocks and water are blocked.
You start with Rs.1000. Choose a defender from the toolbar at the bottom, then click a free grass tile to place it.
Enemies come in from random sides of the map and walk towards your tower. They attack any defender in their way, and the tower once they reach it.
Defenders shoot the nearest enemy in range. Each kill gives you money (the amount appears briefly at the top right).
Survive for 60 seconds to win. If the tower's health reaches zero, you lose.
Around the 45 second mark a large swarm of mixed enemies arrives.
After a win or a loss, click anywhere to return to the menu and start again.

You can only have 15 defenders alive at once. If one is destroyed, its spot opens up and you can build another.

Controls

Mouse only: left click for everything (menu buttons, placing the tower, picking a defender, placing a defender).

Defenders
Defender	Cost	HP	Range	Damage	Fire rate
Soldier	    Rs.50	50	130 px	12	    every 0.5 s
Tank	    Rs.150	150	100 px	40	    every 1.5 s
Absorber	Rs.200	200	none	none	none

The absorber has no attack. It is a tough blocker that soaks up damage while your other defenders shoot.

Enemies
Enemy	HP	Speed	Damage per hit	Reward
Soldier	100	medium	10	Rs.20
Tank	300	slow	25	Rs.50
Plane	60	fast	8	Rs.15

Enemies hit once per second. Spawning speeds up over the minute (from one enemy every 2.0 s to every 0.8 s). The final swarm contains soldiers, tanks and planes in equal numbers, a bit weaker than normal and worth half the usual reward.

The tower has 500 HP.

Building and running (Windows)

Requirements: a C compiler (gcc from MSYS2 UCRT64) and raylib installed for it (pacman -S mingw-w64-ucrt-x86_64-raylib).

From the project folder, in PowerShell:

.\run.bat

run.bat compiles the game and starts it. The command it runs is:

gcc main.c map.c -o game.exe -lraylib -lopengl32 -lgdi32 -lwinmm

Run it from the project folder, because the game loads its images with relative paths (assets/...). If you add a new .c file, add it to the gcc line as well.

Project structure
main.c      game loop, states (menu, placing tower, playing, won, lost),
            enemies, defenders, shooting, fighting, drawing
map.c       the three maps, loading a map, drawing the tiles
map.h       map constants and the functions main.c uses
run.bat     compile and run script
assets/     sprite images
How it works (short version)
Maps are arrays of 16 strings, one character per tile (. grass, # rock). The chosen map is copied into a working grid. Placing the tower or a defender writes T or D into the grid so the tile counts as taken.
Game states (MENU, PLACE_TOWER, PLAYING, LOST, WON) decide what is updated and drawn each frame.
Enemies and defenders live in fixed-size arrays with an active flag. Creating one means finding a free slot and filling in every field; killing one means setting active to false.
Movement uses the time since the last frame (dt), so the game runs at the same speed on any computer.
Stats for each defender and enemy type are in lookup tables near the top of main.c, so balancing the game means editing numbers in one place.


Sprites: Tower Defense (Top-Down) by Kenney, released under CC0 (public domain). Made with raylib.