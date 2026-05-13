#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define CELL_SIZE 30
#define NUM_COLS 20
#define NUM_ROWS 15

#define SCREEN_WIDTH (CELL_SIZE * NUM_COLS)
#define SCREEN_HEIGHT (CELL_SIZE * NUM_ROWS)
#define TICK_RATE 0.15f

#define LIGHT_GREEN_TILE (Color){124, 209, 79, 255}
#define DARK_GREEN_TILE (Color){92, 168, 52, 255}
#define SNAKE_COLOR (Color){5, 51, 153, 255}
#define APPLE_COLOR (Color){224, 58, 40, 255}
#define APPLE_SIZE 20
#define NUM_APPLES 3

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

typedef Position Apple;

Position random_positon() {
  int x = arc4random_uniform(NUM_COLS);
  int y = arc4random_uniform(NUM_ROWS);
  return (Position){.x = x, .y = y};
}

Apple *new_apple_bunch(void) {
  Apple *apples = malloc(NUM_APPLES * sizeof(Apple));

  for (int i = 0; i < NUM_APPLES; i++) {
    apples[i] = random_positon();
  }

  return apples;
}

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
  int i = 0;
  while (head != NULL) {
    SnakeNode *next = head->next;
    free_snake_node(head);
    head = next;
  }
  free(snake);
  snake = NULL;
}

Position snake_head_position(Snake *snake) { return snake->head->position; }

void snake_advance(Snake *snake, Position pos) {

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

int snake_cover_square(Snake *snake, Position pos) {

  SnakeNode *curr = snake->head;

  while (curr != NULL) {
    if (curr->position.x == pos.x && curr->position.y == pos.y) {
      return 1;
    }
    curr = curr->next;
  }
  return 0;
}

typedef enum snake_state { ALIVE, DEAD } SnakeState;

typedef struct game_context {
  int score;
  SnakeState state;
} GameContext;

void draw_background(void);
void draw_snake_node(SnakeNode *node);
void draw_snake(Snake *snake);
void draw_apple(Apple apple);
void draw_apples(Apple *bunch);
void update_title_bar(GameContext *context);

void generate_new_apple(Apple *bunch, Snake *snake, int apple_index) {
  Position new = random_positon();
  while (snake_cover_square(snake, new)) {
    new = random_positon();
  }
  bunch[apple_index] = new;
}

int get_apple(Apple *bunch, Position pos) {
  for (int i = 0; i < NUM_APPLES; i++) {
    Apple a = bunch[i];
    if (a.x == pos.x && a.y == pos.y) {
      return i;
    }
  }
  return -1;
}

int main(void) {

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake");

  SetTargetFPS(60);

  Snake *snake = new_snake();
  float tick_timer = 0.0f;

  MoveBuffer *buf = new_move_buffer();
  Direction direction = RIGHT;

  GameContext context = {.state = ALIVE, .score = 0};

  Apple *bunch = new_apple_bunch();

  while (!WindowShouldClose()) // Detect window close button or ESC key
  {

    // Update
    //----------------------------------------------------------------------------------
    // TODO: Update your variables here
    //----------------------------------------------------------------------------------
    //
    switch (context.state) {
    case ALIVE: {

      float dt = GetFrameTime();

      Direction last = buf->count == 0
                           ? direction
                           : buf->moves[(buf->tail - 1 + MOVE_BUFFER_SIZE) %
                                        MOVE_BUFFER_SIZE];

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

        // Check bounds and if snake ate themselves
        if (pos.x < 0 || pos.x >= NUM_COLS || pos.y < 0 || pos.y >= NUM_ROWS ||
            snake_cover_square(snake, pos)) {
          context.state = DEAD;
          continue;
        }

        // Check if there is an apple at the new position
        int apple_index = get_apple(bunch, pos);
        if (apple_index != -1) {
          snake_grow(snake, pos);
          generate_new_apple(bunch, snake, apple_index);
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
      draw_apples(bunch);
      draw_snake(snake);
      update_title_bar(&context);

      EndDrawing();
      //----------------------------------------------------------------------------------

      break;
    }
    case DEAD: {

      if (IsKeyPressed(KEY_R)) {
        // TODO: Restart the game here...
        free_snake(snake);
        snake = new_snake();
        free(buf);
        buf = new_move_buffer();
        free(bunch);
        bunch = new_apple_bunch();
        context.score = 0;
        context.state = ALIVE;
        direction = RIGHT;
      }

      BeginDrawing();

      const char *dead_text = "DEAD";
      const char *replay_text = "Press [R] to replay";
      int dead_width = MeasureText(dead_text, 64);
      int replay_width = MeasureText(replay_text, 32);

      int dead_y = (SCREEN_HEIGHT - (64 + 32)) / 2;
      DrawText("DEAD", (SCREEN_WIDTH - dead_width) / 2, dead_y, 64, BLACK);
      DrawText("Press [R] to replay", (SCREEN_WIDTH - replay_width) / 2,
               dead_y + 64, 32, GRAY);
      EndDrawing();
      break;
    }
    }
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

void draw_apple(Apple apple) {

  Rectangle r = {
      apple.x * CELL_SIZE + ((CELL_SIZE - APPLE_SIZE) / 2),
      apple.y * CELL_SIZE + ((CELL_SIZE - APPLE_SIZE) / 2),
      APPLE_SIZE,
      APPLE_SIZE,
  };

  DrawRectangleRec(r, APPLE_COLOR);
}
void draw_apples(Apple *bunch) {

  for (int i = 0; i < NUM_APPLES; i++) {
    draw_apple(bunch[i]);
  }
}
