#include <stdio.h>
#include  <stdlib.h>
#include "raylib.h"
#include <math.h>

typedef struct player {
    Texture2D texture;
    Rectangle source_rec;
    Rectangle destination_rec;
    Vector2 origin;
    float rotation;
    float v_speed;
    float max_fall_speed;
    float jump_acc;
    float fall_acc;
}player;

double safe_asin(float x) {
    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < -1.0f) {
        x = -1.0f;
    }
    return asin(x);
}

void update(float dt, player* player) {
    if (IsKeyPressed(KEY_SPACE))
    {
        player->v_speed = player->jump_acc;
    }
    player->destination_rec.y += player->v_speed * dt;

    player->rotation = safe_asin(player->v_speed/player->max_fall_speed * 0.8) * RAD2DEG;


    if (player->v_speed < player->max_fall_speed) {
        player->v_speed += player->fall_acc * dt;
    }

}

int main(void) {
    InitWindow(800, 450, "test");
    SetTargetFPS(60);


    player *bird = malloc(sizeof(player));
    bird->texture = LoadTexture("assets/sprites/bird.png");
    bird->source_rec = (Rectangle) {0, 0, bird->texture.width, bird->texture.height};
    bird->destination_rec = (Rectangle) {200,225, bird->texture.width/10.0f, bird->texture.height/10.0f};
    bird->origin = (Vector2) {bird->texture.width/20, bird->texture.height/20};
    bird->rotation = 0.0f;
    bird->v_speed = 0.0f;
    bird->fall_acc = 1200;
    bird->max_fall_speed = 400;
    bird->jump_acc = -400;


    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        update(dt, bird);
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawTexturePro(bird->texture, bird->source_rec, bird->destination_rec, bird->origin, bird->rotation, WHITE);
        EndDrawing();
    }
    free(bird);
    return 0;
}
