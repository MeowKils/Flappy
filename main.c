#include <stdio.h>
#include  <stdlib.h>
#include "raylib.h"
#include <math.h>
#include <stdbool.h>

#define PIPE_SPACING 300
#define PIPE_SPEED 250
#define PIPE_WIDTH 100
#define PIPE_MIN_GAP 67

float safe_asin(float x) {
    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < -1.0f) {
        x = -1.0f;
    }
    return asin(x);
}

typedef struct Player {
    Texture2D texture;
    Rectangle source_rec;
    Rectangle destination_rec;
    Vector2 origin;
    float rotation;
    float v_speed;
    float max_fall_speed;
    float jump_acc;
    float fall_acc;
}Player;

typedef struct {
    float x;
    float gap_center_y;
    float gap_size;
    char scored;
}Pipes;

typedef enum {
    READY,
    ACTIVE,
    GAME_OVER,
    PAUSED
}GameState ;

typedef struct {
    Player bird;
    GameState game_state;
    Pipes *pipes;
    float curr_pipe_gap_size;
    int curr_score;
    int best_score;
    Sound flap_sound;
    Sound hit_sound;
}GameInstance;

bool spawn_pipes(GameInstance *game) {
    game->pipes = calloc(4, sizeof(*game->pipes));
    if (game->pipes == NULL) return false;
    Pipes *pipes = game->pipes;

    for (int i = 0; i < 4; i++) {
        pipes[i].x = GetScreenWidth() + i * PIPE_SPACING;
        pipes[i].scored = 0;
        pipes[i].gap_size = game->curr_pipe_gap_size;
        pipes[i].gap_center_y = GetRandomValue(pipes[i].gap_size/2 + 20,GetScreenHeight() - pipes[i].gap_size/2 - 20);
    }
    return true;
}

int get_best_score() {
    FILE *save = fopen("save.txt", "r");
    if (save == NULL) return 0;
    int score;
    if (fscanf(save, "%d", &score) != 1 || score < 0) score = 0;
    fclose(save);
    return score;
}

void save_best_score(int best_score) {
    FILE *save = fopen("save.txt", "w");
    if (save == NULL) return;
    fprintf(save, "%d", best_score);
    fclose(save);
}

GameInstance *game_create() {
    GameInstance *game = calloc(1, sizeof *game);
    if (game == NULL) return NULL;
    game->game_state = READY;

    Player *bird = &game->bird;
    bird->texture = LoadTexture("assets/sprites/bird.png");
    bird->source_rec = (Rectangle) {0, 0, bird->texture.width, bird->texture.height};
    bird->destination_rec = (Rectangle) {200,225, bird->texture.width/10.0f, bird->texture.height/10.0f};
    bird->origin = (Vector2) {bird->texture.width/20, bird->texture.height/20};
    bird->rotation = 0.0f;
    bird->fall_acc = 1200;
    bird->max_fall_speed = 500;
    bird->jump_acc = -400;
    bird->v_speed = bird->jump_acc;

    game->curr_pipe_gap_size = 200;
    game->curr_score = 0;
    game->best_score = get_best_score();

    game->flap_sound = LoadSound("resources/flap.wav");
    game->hit_sound = LoadSound("resources/hit.wav");

    if (spawn_pipes(game) == false) {
        UnloadTexture(game->bird.texture);
        free(game);
        return NULL;
    }
    return game;
}

bool game_reset(GameInstance *game) {
    Player *player = &game->bird;

    player->destination_rec = (Rectangle) {200,225, player->texture.width/10.0f, player->texture.height/10.0f};
    player->v_speed = player->jump_acc;

    game->curr_pipe_gap_size = 200;
    game->curr_score = 0;

    free(game->pipes);
    if (spawn_pipes(game) == false) return false;
    game->game_state = ACTIVE;
    return true;
}

void game_destroy(GameInstance *game) {
    UnloadTexture(game->bird.texture);
    UnloadSound(game->flap_sound);
    UnloadSound(game->hit_sound);
    free(game->pipes);
    free(game);
}

bool handle_input(GameInstance *game) {
    Player *player = &game->bird;

    switch (game->game_state) {
        case READY:
            if (IsKeyPressed(KEY_SPACE)) {
                game->game_state = ACTIVE;
                player->v_speed = player->jump_acc;
            }
            break;
        case ACTIVE:
            if (IsKeyPressed(KEY_ESCAPE)) game->game_state = PAUSED;
            else if (IsKeyPressed(KEY_SPACE)) {
                player->v_speed = player->jump_acc;
                PlaySound(game->flap_sound);
            }
            break;
        case PAUSED:
            if (IsKeyPressed(KEY_ESCAPE)) game->game_state = ACTIVE;
            else if (IsKeyPressed(KEY_Q)) return false;
            break;
        case GAME_OVER:
            if (IsKeyPressed(KEY_SPACE)) return game_reset(game);
            break;
    }
    return true;
}

void update(float dt, GameInstance *game) {
    Player *player = &game->bird;

    float player_top = player->destination_rec.y - player->origin.y;
    float player_bottom = player->destination_rec.y + player->origin.y;

    if (game->game_state == ACTIVE) {

        Rectangle player_hitbox = player->destination_rec;
        player_hitbox.x -= player->origin.x;
        player_hitbox.y -= player->origin.y;
        float pad_x = 10;
        float pad_y = 5;
        player_hitbox.x += pad_x;
        player_hitbox.y += pad_y;
        player_hitbox.width -= 2 * pad_x;
        player_hitbox.height -= 2 * pad_y;


        for (int i = 0; i < 4; i++) {
            if (game->pipes[i].x > -PIPE_WIDTH) {
                game->pipes[i].x -= PIPE_SPEED*dt;
                Rectangle upper_pipe_hitbox = (Rectangle){game->pipes[i].x, 0, PIPE_WIDTH, game->pipes[i].gap_center_y - game->pipes[i].gap_size/2};
                Rectangle lower_pipe_hitbox = (Rectangle){game->pipes[i].x, game->pipes[i].gap_center_y + game->pipes[i].gap_size/2, PIPE_WIDTH, GetScreenHeight()};
                if (CheckCollisionRecs(player_hitbox, upper_pipe_hitbox) || CheckCollisionRecs(player_hitbox, lower_pipe_hitbox)) {
                    game->game_state = GAME_OVER;
                    player->v_speed = player->jump_acc;
                    PlaySound(game->hit_sound);
                }

                if (game ->pipes[i].scored == 0 && game->pipes[i].x + PIPE_WIDTH < player_hitbox.x) {
                    game->pipes[i].scored = 1;
                    game->curr_score++;
                    if (game->curr_pipe_gap_size > PIPE_MIN_GAP && game->curr_score % 5 == 0) {
                        game->curr_pipe_gap_size -= 10;
                    }
                }
            } else {
                game->pipes[i].x += 4 * PIPE_SPACING;
                game->pipes[i].scored = 0;
                game->pipes[i].gap_size = game->curr_pipe_gap_size;
                game->pipes[i].gap_center_y = GetRandomValue(game->pipes[i].gap_size/2 + 20,GetScreenHeight() - game->pipes[i].gap_size/2 - 20);
            }
        }

        if (player_top < 0 || player_bottom > GetScreenHeight()) {
            game->game_state = GAME_OVER;
            PlaySound(game->hit_sound);
        }

        if (game->game_state == GAME_OVER && game->curr_score > game->best_score) {
            game->best_score = game->curr_score;
            save_best_score(game->best_score);
        }
    }

    if (game->game_state != PAUSED && game->game_state != READY && player_top < GetScreenHeight()) {
        player->destination_rec.y += player->v_speed * dt;

        player->rotation = safe_asin(player->v_speed/player->max_fall_speed * 0.8) * RAD2DEG;

        player->v_speed += player->fall_acc * dt;
        if (player->v_speed > player->max_fall_speed) {
            player->v_speed = player->max_fall_speed;
        }
    }

}

void game_draw(GameInstance *game) {
    Player *player = &game->bird;
    ClearBackground(SKYBLUE);

    for (int i = 0; i < 4; i++) {
        if (game->pipes[i].x < GetScreenWidth()) {
            DrawRectangle(game->pipes[i].x, 0, PIPE_WIDTH, game->pipes[i].gap_center_y - game->pipes[i].gap_size/2, GREEN);
            DrawRectangle(game->pipes[i].x, game->pipes[i].gap_center_y + game->pipes[i].gap_size/2, PIPE_WIDTH, GetScreenHeight(), GREEN);
        }
    }

    DrawText(TextFormat("Score: %d", game->curr_score), 10, 10, 30, BLACK);

    DrawTexturePro(player->texture, player->source_rec, player->destination_rec, player->origin, player->rotation, WHITE);

    if (game->game_state == GAME_OVER) {
        int text_width = MeasureText("GAME OVER", 40);
        DrawText("GAME OVER", (GetScreenWidth() - text_width) / 2, (GetScreenHeight() - 40) / 2, 40, BLACK);
        text_width = MeasureText("press SPACE to restart", 20);
        DrawText("press SPACE to restart", (GetScreenWidth() - text_width) / 2, (GetScreenHeight() - 40), 20, BLACK);
    }

    if (game->game_state == READY) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f));
        int text_width = MeasureText("Flappy", 40);
        DrawText("Flappy", (GetScreenWidth() - text_width) / 2, (GetScreenHeight() - 40) / 2, 40, GOLD);
        text_width = MeasureText("press SPACE to start", 20);
        DrawText("press SPACE to start", (GetScreenWidth() - text_width) / 2, (GetScreenHeight() - 40), 20, WHITE);
    }

    if (game->game_state == PAUSED) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f));

        int text_width = MeasureText("PAUSED", 40);
        DrawText("PAUSED", (GetScreenWidth() - text_width) / 2, (GetScreenHeight() - 40), 40, WHITE);

        text_width = MeasureText(TextFormat("Best score: %d", game->best_score), 40);
        DrawText(TextFormat("Best score: %d", game->best_score), (GetScreenWidth() - text_width) / 2, 20, 40, WHITE);

        text_width = MeasureText("Resume - Esc", 30);
        DrawText("Resume - Esc", (GetScreenWidth() - text_width) / 2, (GetScreenHeight()*0.4), 30, LIME);

        text_width = MeasureText("Quit - Q", 30);
        DrawText("Quit - Q", (GetScreenWidth() - text_width) / 2, (GetScreenHeight()*0.5), 30, MAROON);
    }
}

int main(void) {
    InitWindow(800, 450, "test");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    InitAudioDevice();

    GameInstance *game = game_create();
    if (game == NULL) {
        CloseWindow();
        return 1;
    }

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (handle_input(game) == false) {
            break;
        }
        update(dt, game);
        BeginDrawing();
        game_draw(game);
        EndDrawing();
    }

    if (game->curr_score > game->best_score) {
        game->best_score = game->curr_score;
    }
    save_best_score(game->best_score);

    game_destroy(game);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
