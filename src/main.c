#include "raylib.h"
#include <stdio.h>

#define CELL_SIZE 30
#define NUM_COLS 20
#define NUM_ROWS 15

#define SCREEN_WIDTH CELL_SIZE *NUM_COLS
#define SCREEN_HEIGHT CELL_SIZE *NUM_ROWS
#define TICK_RATE 0.15f

typedef enum direction { RIGHT, DOWN, LEFT, UP } Direction;

typedef struct snake {
  int x;
  int y;
  Direction direction;
} Snake;

void draw_background(void);
void draw_snake(Snake *snake);

int main(void) {

  // SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  // SetConfigFlags(FLAG_FULLSCREEN_MODE);

  // int screen_width = GetScreenWidth();
  // int screen_height = GetScreenHeight();

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake");

  SetTargetFPS(60);

  // ToggleFullscreen();
  //
  Snake s = {.x = 0, .y = 0, .direction = RIGHT};
  float tick_timer = 0.0f;

  while (!WindowShouldClose()) // Detect window close button or ESC key
  {

    // Update
    //----------------------------------------------------------------------------------
    // TODO: Update your variables here
    //----------------------------------------------------------------------------------

    float dt = GetFrameTime();

    if (IsKeyPressed(KEY_LEFT) && s.direction != RIGHT) {
      s.direction = LEFT;
    } else if (IsKeyPressed(KEY_RIGHT) && s.direction != LEFT) {
      s.direction = RIGHT;
    } else if (IsKeyPressed(KEY_UP) && s.direction != DOWN) {
      s.direction = UP;
    } else if (IsKeyPressed(KEY_DOWN) && s.direction != UP) {
      s.direction = DOWN;
    }

    tick_timer += dt;
    if (tick_timer >= TICK_RATE) {

      tick_timer -= TICK_RATE;

      switch (s.direction) {
      case DOWN:
        s.y++;
        break;
      case UP:
        s.y--;
        break;
      case RIGHT:
        s.x++;
        break;
      case LEFT:
        s.x--;
        break;
      }
    }

    // Draw
    //----------------------------------------------------------------------------------
    BeginDrawing();

    ClearBackground(DARKGREEN);
    draw_background();
    draw_snake(&s);

    EndDrawing();
    //----------------------------------------------------------------------------------
  }

  // De-Initialization
  //--------------------------------------------------------------------------------------
  CloseWindow(); // Close window and OpenGL context
  //--------------------------------------------------------------------------------------

  return 0;
}

void draw_background(void) {

  for (int col = 0; col < NUM_COLS; col++) {
    for (int row = 0; row < NUM_ROWS; row++) {

      Rectangle r = {
          col * CELL_SIZE,
          row * CELL_SIZE,
          CELL_SIZE,
          CELL_SIZE,
      };

      if (row % 2) {
        DrawRectangleRec(r, col % 2 ? LIME : GREEN);
      } else {
        DrawRectangleRec(r, col % 2 ? GREEN : LIME);
      }
    }
  }
}

void draw_snake(Snake *snake) {
  Rectangle r = {
      snake->x * CELL_SIZE,
      snake->y * CELL_SIZE,
      CELL_SIZE,
      CELL_SIZE,
  };

  DrawRectangleRec(r, BLUE);
}
