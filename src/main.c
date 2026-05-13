#include "raylib.h"
#include <_stdio.h>
#include <stdio.h>
#include <stdlib.h>

#define CELL_SIZE 30
#define NUM_COLS 20
#define NUM_ROWS 15

#define SCREEN_WIDTH (CELL_SIZE * NUM_COLS)
#define SCREEN_HEIGHT (CELL_SIZE * NUM_ROWS)
#define TICK_RATE 0.15f

#define LIGHT_GREEN_TILE (Color){124, 209, 79, 255}
#define DARK_GREEN_TILE (Color){92, 168, 52, 255}
#define SNAKE_COLOR (Color){5, 51, 153, 255}

#define MOVE_BUFFER_SIZE 3

typedef enum direction { RIGHT, DOWN, LEFT, UP } Direction;

typedef struct move_buffer {
  Direction moves[MOVE_BUFFER_SIZE];
  int count;
  int head; // points to the next item to pop
  int tail; // points at the next insertation space
} MoveBuffer;

MoveBuffer *new_move_buffer() {
  MoveBuffer *buf = malloc(sizeof(MoveBuffer));
  buf->count = 0;
  buf->tail = 0;
  buf->head = 0;
  return buf;
}

void move_buffer_push(MoveBuffer *buf, Direction direction) {
  if (buf->count >= MOVE_BUFFER_SIZE) {
    return;
  }
  buf->moves[buf->tail] = direction;
  buf->tail = (buf->tail + 1) % MOVE_BUFFER_SIZE;
  buf->count++;
}

Direction move_buffer_pop(MoveBuffer *buf) {

  Direction dir = buf->moves[buf->head];
  buf->head = (buf->head + 1) % MOVE_BUFFER_SIZE;
  buf->count--;

  return dir;
}

typedef struct position {
  int x;
  int y;
} Position;

typedef struct snake_node {
  Position position;
  struct snake_node *prev;
  struct snake_node *next;
} SnakeNode;

typedef struct snake {
  // Direction direction;
  // The head is the head of the snake, then the head->next iterates from head
  // to tail
  SnakeNode *head;
  // The tail is the tail of the snake, then the head->prev iterates from tail
  // to head
  SnakeNode *tail;
} Snake;

SnakeNode *new_snake_node(Position position) {
  SnakeNode *node = malloc(sizeof(SnakeNode));
  node->position = position;
  return node;
}

void free_snake_node(SnakeNode *node) {
  free(node);
  node = NULL;
}

void snake_add_to_head(Snake *snake, SnakeNode *node) {
  node->next = snake->head;
  if (snake->head != NULL) {
    snake->head->prev = node;
  }
  if (snake->tail == NULL) {
    snake->tail = node;
  }
  snake->head = node;
}

Snake *new_snake() {
  Snake *snake = malloc(sizeof(Snake));
  Position pos = {.x = 0, .y = 0};
  SnakeNode *head = new_snake_node(pos);
  snake_add_to_head(snake, head);
  return snake;
}

void free_snake(Snake *snake) {
  SnakeNode *head = snake->head;
  while (head != NULL) {
    free_snake_node(head);
  }
  free(snake);
  snake = NULL;
}

Position snake_head_position(Snake *snake) { return snake->head->position; }

void snake_advance(Snake *snake, Position pos) {
  // FIXME: DON'T THINK THIS WILL WORK PROPERLY, AS YOU COULD EAT AND THEN EAT
  // AGAIN AT THE NEXT SQUARE
  // TODO: STORE THE LOCATION OF TAIL BEFORE ADVANCING, SO GROW MECHANICS KNOW
  // WHERE TO GO
  // NOTE:
  // WHAT ABOUT IF WE EAT SOMETHING THEN WE ACTUALLY GROW AT THE HEAD AND DON'T
  // ADVANCE THE SNAKE, THAT ONLY WORKS IF WE MAKE SURE THE CHERRIES CANT GROW
  // AT SPACES OCCUPIED BY THE SNAKE ALREADY

  SnakeNode *curr = snake->tail;

  while (curr->prev != NULL) {
    curr->position = curr->prev->position;
    curr = curr->prev;
  }
  curr->position = pos;
}

void snake_grow(Snake *snake, Position pos) {
  SnakeNode *node = new_snake_node(pos);
  snake_add_to_head(snake, node);
}

typedef enum snake_state { ALIVE, DEAD } SnakeState;

typedef struct game_context {
  int score;
  SnakeState state;
  Snake *snake;
} GameContext;

void draw_background(void);
void draw_snake_node(SnakeNode *node);
void draw_snake(Snake *snake);
void update_title_bar(GameContext *context);

int main(void) {

  // SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  // SetConfigFlags(FLAG_FULLSCREEN_MODE);

  // int screen_width = GetScreenWidth();
  // int screen_height = GetScreenHeight();

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake");

  SetTargetFPS(60);

  // ToggleFullscreen();
  //
  // Snake s = {.direction = RIGHT};
  Snake *snake = new_snake();
  float tick_timer = 0.0f;

  // Direction buffered_direction = RIGHT;
  MoveBuffer *buf = new_move_buffer();
  Direction direction = RIGHT;

  GameContext context = {.state = ALIVE, .score = 0, .snake = snake};

  Position cherry = {.x = 10, .y = 10};

  while (!WindowShouldClose()) // Detect window close button or ESC key
  {

    // Update
    //----------------------------------------------------------------------------------
    // TODO: Update your variables here
    //----------------------------------------------------------------------------------

    float dt = GetFrameTime();

    Direction last =
        buf->count == 0
            ? direction
            : buf->moves[(buf->tail - 1 + MOVE_BUFFER_SIZE) % MOVE_BUFFER_SIZE];

    if (IsKeyPressed(KEY_LEFT) && last != RIGHT) {
      move_buffer_push(buf, LEFT);
    } else if (IsKeyPressed(KEY_RIGHT) && last != LEFT) {
      move_buffer_push(buf, RIGHT);
    } else if (IsKeyPressed(KEY_UP) && last != DOWN) {
      move_buffer_push(buf, UP);
    } else if (IsKeyPressed(KEY_DOWN) && last != UP) {
      move_buffer_push(buf, DOWN);
    }

    tick_timer += dt;
    if (tick_timer >= TICK_RATE) {

      tick_timer -= TICK_RATE;
      if (buf->count > 0) {
        direction = move_buffer_pop(buf);
      }

      Position pos = snake_head_position(snake);

      switch (direction) {
      case DOWN:
        pos.y++;
        break;
      case UP:
        pos.y--;
        break;
      case RIGHT:
        pos.x++;
        break;
      case LEFT:
        pos.x--;
        break;
      }

      // Check bounds
      if (pos.x < 0 || pos.x >= NUM_COLS || pos.y < 0 || pos.y >= NUM_ROWS) {
        context.state = DEAD;
        break;
      }

      // TODO: CHECK IF SNAKE ATE THEMSELVES..

      if (pos.x == cherry.x && pos.y == cherry.y) {
        snake_grow(snake, pos);
        context.score++;
      } else {
        snake_advance(snake, pos);
      }
    }

    // Draw
    //----------------------------------------------------------------------------------
    BeginDrawing();

    ClearBackground(DARKGREEN);
    draw_background();
    draw_snake(snake);
    update_title_bar(&context);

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

void draw_snake_node(SnakeNode *node) {
  Rectangle r = {
      node->position.x * CELL_SIZE,
      node->position.y * CELL_SIZE,
      CELL_SIZE,
      CELL_SIZE,
  };

  DrawRectangleRec(r, SNAKE_COLOR);
}

void draw_snake(Snake *snake) {
  SnakeNode *curr = snake->head;
  while (curr != NULL) {
    draw_snake_node(curr);
    curr = curr->next;
  }
}

void update_title_bar(GameContext *context) {
  char title_text[64] = "";

  sprintf(title_text, "%s - Score: %d",
          context->state == ALIVE ? "Alive" : "Dead", context->score);
  SetWindowTitle(title_text);
}
