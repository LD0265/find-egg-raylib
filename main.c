#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "raylib.h"

#define GRID_SIZE 21 // Odd so that there's a center square
#define SQUARE_SIZE 50

#define WIDTH GRID_SIZE* SQUARE_SIZE
#define HEIGHT GRID_SIZE* SQUARE_SIZE

#define BG_COLOR DARKGRAY
#define BOX_OUTLINE_COLOR WHITE
#define CURSOR_COLOR RED
#define TEXT_COLOR BLUE
#define DEBUG_CIRCLE_COLOR YELLOW
#define DEBUG_CIRCLE_COLLIDE_COLOR MAGENTA

typedef struct
{
    bool selected;
    bool used;
    int  x, y;               // Grid relative
    int  actual_x, actual_y; // Screen relative
    int  dist_from_egg;      // 0 means box is the egg
} box;

typedef struct
{
    box  boxes[GRID_SIZE][GRID_SIZE];
    box  egg_box;
    int  cursor_x;
    int  cursor_y;
    bool debug;
} grid;

grid grid_new(void);
void grid_draw(grid*);
void grid_update_boxes(grid*);
int  box_dist(box*, box*);

int main(void)
{
    InitWindow(WIDTH, HEIGHT, "Find egg game");

    grid game = grid_new();

    SetRandomSeed(time(NULL));

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BG_COLOR);

        switch (GetKeyPressed()) {
        case KEY_UP:
            game.cursor_y--;
            break;

        case KEY_DOWN:
            game.cursor_y++;
            break;

        case KEY_LEFT:
            game.cursor_x--;
            break;

        case KEY_RIGHT:
            game.cursor_x++;
            break;

        case KEY_ENTER:
            game.boxes[game.cursor_x][game.cursor_y].used = true;
            break;

        case KEY_R:
            bool old_dbg = game.debug;
            game = grid_new();
            game.debug = old_dbg;
            break;

        case KEY_D:
            game.debug = !game.debug;
            break;

        case KEY_Q:
            return 0;
            break;

        default:
            break;
        }

        game.cursor_x = ((game.cursor_x % GRID_SIZE) + GRID_SIZE) % GRID_SIZE;
        game.cursor_y = ((game.cursor_y % GRID_SIZE) + GRID_SIZE) % GRID_SIZE;

        grid_update_boxes(&game);
        grid_draw(&game);

        EndDrawing();
    }

    return 0;
}

grid grid_new(void)
{
    grid g;
    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++)
            g.boxes[i][j] = (box){.selected = false,
                                  .used = false,
                                  .x = i,
                                  .y = j,
                                  .actual_x = i * SQUARE_SIZE,
                                  .actual_y = j * SQUARE_SIZE,
                                  .dist_from_egg = 0};

    int egg_x = GetRandomValue(0, GRID_SIZE - 1);
    int egg_y = GetRandomValue(0, GRID_SIZE - 1);

    g.egg_box = g.boxes[egg_x][egg_y];
    g.egg_box.dist_from_egg = 0;

    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++) {
            int dist = box_dist(&g.boxes[i][j], &g.egg_box);
            g.boxes[i][j].dist_from_egg = dist;
        }

    g.cursor_x = GRID_SIZE / 2;
    g.cursor_y = GRID_SIZE / 2;
    g.debug = false;

    return g;
}

void grid_draw(grid* g)
{
    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++) {
            box       curr_box = g->boxes[i][j];
            Rectangle r = {curr_box.actual_x, curr_box.actual_y, SQUARE_SIZE,
                           SQUARE_SIZE};

            if (curr_box.selected)
                DrawRectangleLinesEx(r, SQUARE_SIZE / 10, CURSOR_COLOR);
            else
                DrawRectangleLinesEx(r, SQUARE_SIZE / 50, BOX_OUTLINE_COLOR);

            if (curr_box.used) {
                char buff[8];
                sprintf(buff, "%d", curr_box.dist_from_egg);
                DrawText(buff, curr_box.actual_x + SQUARE_SIZE / 4,
                         curr_box.actual_y + SQUARE_SIZE / 4, SQUARE_SIZE / 2,
                         TEXT_COLOR);

                if (curr_box.dist_from_egg == 0)
                    DrawText("YOU FOUND THE EGG!!!!!!!!\n", 0, 0, SQUARE_SIZE,
                             GREEN);
            }
        }

    // Draw circle around used boxes
    if (g->debug) {
        int ring_count[GRID_SIZE][GRID_SIZE] = {0};
        int used_count = 0;

        for (int i = 0; i < GRID_SIZE; i++)
            for (int j = 0; j < GRID_SIZE; j++) {
                box* curr_box = &g->boxes[i][j];
                if (!curr_box->used)
                    continue;
                used_count++;
                for (int di = 0; di < GRID_SIZE; di++)
                    for (int dj = 0; dj < GRID_SIZE; dj++)
                        if (box_dist(&g->boxes[di][dj], curr_box) ==
                            curr_box->dist_from_egg)
                            // Store circle square locations
                            ring_count[di][dj]++;
            }

        for (int i = 0; i < GRID_SIZE; i++)
            for (int j = 0; j < GRID_SIZE; j++) {
                if (ring_count[i][j] == 0)
                    continue;
                Rectangle debug_rect = {g->boxes[i][j].actual_x,
                                        g->boxes[i][j].actual_y, SQUARE_SIZE,
                                        SQUARE_SIZE};
                // If circles meet, color collision
                Color c = ring_count[i][j] == used_count && used_count > 1
                              ? DEBUG_CIRCLE_COLLIDE_COLOR
                              : DEBUG_CIRCLE_COLOR;
                DrawRectangleLinesEx(debug_rect, SQUARE_SIZE / 15, c);
            }
    }
}

void grid_update_boxes(grid* g)
{
    for (int i = 0; i < GRID_SIZE; i++)
        for (int j = 0; j < GRID_SIZE; j++)
            g->boxes[i][j].selected =
                (g->cursor_x == i && g->cursor_y == j) ? true : false;
}

int box_dist(box* a, box* b) { return abs(b->x - a->x) + abs(b->y - a->y); }