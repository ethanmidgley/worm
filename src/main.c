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
#define WORM_COLOR (Color){5, 51, 153, 255}
#define APPLE_COLOR (Color){224, 58, 40, 255}
#define APPLE_SIZE 20
#define NUM_APPLES 3

#define MOVE_BUFFER_SIZE 3

typedef struct position {
  int x;
  int y;
} Position;

Position random_positon(void);

typedef enum direction { RIGHT, DOWN, LEFT, UP } Direction;

typedef struct move_buffer {
  Direction moves[MOVE_BUFFER_SIZE];
  int count;
  int head; // points to the next item to pop
  int tail; // points at the next insertation space
} MoveBuffer;

MoveBuffer *new_move_buffer(void);
void move_buffer_push(MoveBuffer *buf, Direction direction);
Direction move_buffer_pop(MoveBuffer *buf);

typedef struct worm_node {
  Position position;
  struct worm_node *prev;
  struct worm_node *next;
} WormNode;

typedef struct worm {
  // Direction direction;
  // The head is the head of the worm, then the head->next iterates from head
  // to tail
  WormNode *head;
  // The tail is the tail of the worm, then the head->prev iterates from tail
  // to head
  WormNode *tail;
} Worm;

typedef enum worm_state { ALIVE, DEAD } WormState;

WormNode *new_worm_node(Position position);
void free_worm_node(WormNode *node);
void worm_add_to_head(Worm *worm, WormNode *node);
Worm *new_worm(void);
void free_worm(Worm *worm);
void worm_grow(Worm *worm, Position pos);
void worm_grow(Worm *worm, Position pos);
int worm_cover_square(Worm *worm, Position pos);
Position worm_head_position(Worm *worm);
void worm_advance(Worm *worm, Position pos);

typedef Position Apple;
Apple *new_apple_bunch(void);
void generate_new_apple(Apple *bunch, Worm *worm, int apple_index);
int get_apple(Apple *bunch, Position pos);

typedef struct game_context {
  int score;
  WormState state;
} GameContext;

void draw_background(void);
void draw_worm_node(WormNode *node);
void draw_worm(Worm *worm);
void draw_apple(Apple apple);
void draw_apples(Apple *bunch);
void update_title_bar(GameContext *context);

int main(void) {

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Worm");

  SetTargetFPS(60);

  Worm *worm = new_worm();
  float tick_timer = 0.0f;

  MoveBuffer *buf = new_move_buffer();
  Direction direction = RIGHT;

  GameContext context = {.state = ALIVE, .score = 0};

  Apple *bunch = new_apple_bunch();

  while (!WindowShouldClose()) // Detect window close button or ESC key
  {

    switch (context.state) {
    case ALIVE: {

      float dt = GetFrameTime();

      Direction last = buf->count == 0
                           ? direction
                           : buf->moves[(buf->tail - 1 + MOVE_BUFFER_SIZE) %
                                        MOVE_BUFFER_SIZE];

      if ((IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) && last != RIGHT) {
        move_buffer_push(buf, LEFT);
      } else if ((IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) &&
                 last != LEFT) {
        move_buffer_push(buf, RIGHT);
      } else if ((IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) &&
                 last != DOWN) {
        move_buffer_push(buf, UP);
      } else if ((IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) &&
                 last != UP) {
        move_buffer_push(buf, DOWN);
      }

      tick_timer += dt;
      if (tick_timer >= TICK_RATE) {

        tick_timer -= TICK_RATE;
        if (buf->count > 0) {
          direction = move_buffer_pop(buf);
        }

        Position pos = worm_head_position(worm);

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

        // Check bounds and if worm ate themselves
        if (pos.x < 0 || pos.x >= NUM_COLS || pos.y < 0 || pos.y >= NUM_ROWS ||
            worm_cover_square(worm, pos)) {
          context.state = DEAD;
          continue;
        }

        // Check if there is an apple at the new position
        int apple_index = get_apple(bunch, pos);
        if (apple_index != -1) {
          worm_grow(worm, pos);
          generate_new_apple(bunch, worm, apple_index);
          context.score++;
        } else {
          worm_advance(worm, pos);
        }
      }

      //-----
      // Draw
      //-----
      BeginDrawing();

      ClearBackground(DARKGREEN);
      draw_background();
      draw_apples(bunch);
      draw_worm(worm);
      update_title_bar(&context);

      EndDrawing();

      break;
    }
    case DEAD: {

      if (IsKeyPressed(KEY_R)) {
        free_worm(worm);
        worm = new_worm();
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

  CloseWindow();

  return 0;
}

Position random_positon(void) {
  int x = arc4random_uniform(NUM_COLS);
  int y = arc4random_uniform(NUM_ROWS);
  return (Position){.x = x, .y = y};
}

MoveBuffer *new_move_buffer(void) {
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

WormNode *new_worm_node(Position position) {
  WormNode *node = malloc(sizeof(WormNode));
  node->position = position;
  return node;
}

void free_worm_node(WormNode *node) {
  free(node);
  node = NULL;
}

void worm_add_to_head(Worm *worm, WormNode *node) {
  node->next = worm->head;
  if (worm->head != NULL) {
    worm->head->prev = node;
  }
  if (worm->tail == NULL) {
    worm->tail = node;
  }
  worm->head = node;
}

Worm *new_worm(void) {
  Worm *worm = malloc(sizeof(Worm));
  Position pos = {.x = 0, .y = 0};
  WormNode *head = new_worm_node(pos);
  worm_add_to_head(worm, head);
  return worm;
}

void free_worm(Worm *worm) {
  WormNode *head = worm->head;
  int i = 0;
  while (head != NULL) {
    WormNode *next = head->next;
    free_worm_node(head);
    head = next;
  }
  free(worm);
  worm = NULL;
}

Position worm_head_position(Worm *worm) { return worm->head->position; }

void worm_advance(Worm *worm, Position pos) {

  WormNode *curr = worm->tail;

  while (curr->prev != NULL) {
    curr->position = curr->prev->position;
    curr = curr->prev;
  }
  curr->position = pos;
}

void worm_grow(Worm *worm, Position pos) {
  WormNode *node = new_worm_node(pos);
  worm_add_to_head(worm, node);
}
int worm_cover_square(Worm *worm, Position pos) {

  WormNode *curr = worm->head;

  while (curr != NULL) {
    if (curr->position.x == pos.x && curr->position.y == pos.y) {
      return 1;
    }
    curr = curr->next;
  }
  return 0;
}

Apple *new_apple_bunch(void) {
  Apple *apples = malloc(NUM_APPLES * sizeof(Apple));

  for (int i = 0; i < NUM_APPLES; i++) {
    apples[i] = random_positon();
  }

  return apples;
}

void generate_new_apple(Apple *bunch, Worm *worm, int apple_index) {
  Position new = random_positon();
  while (worm_cover_square(worm, new)) {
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

void draw_worm_node(WormNode *node) {
  Rectangle r = {
      node->position.x * CELL_SIZE,
      node->position.y * CELL_SIZE,
      CELL_SIZE,
      CELL_SIZE,
  };

  DrawRectangleRec(r, WORM_COLOR);
}

void draw_worm(Worm *worm) {
  WormNode *curr = worm->head;
  while (curr != NULL) {
    draw_worm_node(curr);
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
