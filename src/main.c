#include "raylib.h"
#include <stdio.h>

#define CELL_SIZE 30
#define NUM_COLS 20
#define NUM_ROWS 15

#define SCREEN_WIDTH CELL_SIZE *NUM_COLS
#define SCREEN_HEIGHT CELL_SIZE *NUM_ROWS
#define TICK_RATE 0.15f

#define LIGHT_GREEN_TILE (Color){124, 209, 79, 255}
#define DARK_GREEN_TILE (Color){92, 168, 52, 255}
#define SNAKE_COLOR (Color){5, 51, 153, 255}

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

  Direction buffered_direction = RIGHT;

  int score = 0;
  char score_text[24] = "Score: 0";

  while (!WindowShouldClose()) // Detect window close button or ESC key
  {

    // Update
    //----------------------------------------------------------------------------------
    // TODO: Update your variables here
    //----------------------------------------------------------------------------------

    float dt = GetFrameTime();

    if (IsKeyPressed(KEY_LEFT) && s.direction != RIGHT) {
      buffered_direction = LEFT;
    } else if (IsKeyPressed(KEY_RIGHT) && s.direction != LEFT) {
      buffered_direction = RIGHT;
    } else if (IsKeyPressed(KEY_UP) && s.direction != DOWN) {
      buffered_direction = UP;
    } else if (IsKeyPressed(KEY_DOWN) && s.direction != UP) {
      buffered_direction = DOWN;
    }

    tick_timer += dt;
    if (tick_timer >= TICK_RATE) {

      tick_timer -= TICK_RATE;
      s.direction = buffered_direction;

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
    sprintf(score_text, "Score: %d", score);
    DrawText(score_text, 0, 0, 32, BLACK);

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
        DrawRectangleRec(r, col % 2 ? LIGHT_GREEN_TILE : DARK_GREEN_TILE);
      } else {
        DrawRectangleRec(r, col % 2 ? DARK_GREEN_TILE : LIGHT_GREEN_TILE);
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

  DrawRectangleRec(r, SNAKE_COLOR);
}
