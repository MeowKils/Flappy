#include <stdio.h>
#include  <stdlib.h>
#include "raylib.h"

typedef struct player {
    Texture2D texture;
    Rectangle source_rec;
    Rectangle destination_rec;
    Vector2 origin;
    float rotation;
    float v_acc;
}player;

void update(float dt, player* player) {
    if (IsKeyPressed(KEY_UP))
    {
        player->v_acc = -400;
        player->rotation = -45;
    }
    player->destination_rec.y += player->v_acc * dt;

    if (player->v_acc < 400) {
        player->v_acc += 1;
    }

    if (player->rotation < 45) {
        player->rotation += 0.1f;
    }
}

int main(void) {
    InitWindow(800, 450, "test");

    //player bird;

    player *bird = malloc(sizeof(player));
    bird->texture = LoadTexture("assets/sprites/bird.png");

    bird->source_rec = (Rectangle) {0, 0, bird->texture.width, bird->texture.height};
    bird->destination_rec = (Rectangle) {200,225, bird->texture.width/10.0f, bird->texture.height/10.0f};
    bird->origin = (Vector2) {bird->texture.width/20, bird->texture.height/20};
    bird->rotation = 0.0f;
    bird->v_acc = 0.0f;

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
