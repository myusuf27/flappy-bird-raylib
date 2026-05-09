#include <stdio.h>
#include <raylib.h>
#include <string.h>
#include <time.h>

#define MAX_ANIME 3
#define MAX_PIPE 2

#define MAX_UPWARD_ANGLE  -20.0f
#define MAX_DOWNWARD_ANGLE  90.0f
#define ROTATION_SPEED  3.0f
#define SCROLL_SPEED 100

const int windowWidth = 288;
const int windowHeight = 512;

typedef enum GameState { STAR, PLAYING, GAME_OVER } GameState;
typedef enum FAnime { MID, DOWN, UP } FAnime;

typedef struct Bg { Texture2D tex; Vector2 position; } Bg;
typedef struct Base { Texture2D tex; Vector2 position; } Base;

typedef struct Flappy {
    Texture2D tex[MAX_ANIME];
    Rectangle sourceRec;
    Rectangle destRec;
    Vector2 origin;
    float rotation;
    float velocity; // Mengganti nama 'down' menjadi 'velocity' agar lebih jelas
    float gravity;
    float jump;
    FAnime fanime;
    float timerAnime;
} Flappy;

typedef struct Pipe {
    Texture2D tex;
    Vector2 position;
    float moveSpeed;
} Pipe;

// Global Variables
Bg bg[2];
Base base[2];
Flappy flappy = {0};
Pipe pipes[MAX_PIPE] = {0};
float pipeGap = 100.0f; 
GameState gameState = STAR;

// Fungsi untuk menghapus tekstur agar tidak memory leak
void UnloadGameTextures() {
    UnloadTexture(bg[0].tex);
    UnloadTexture(base[0].tex);
    for (int i = 0; i < MAX_ANIME; i++) UnloadTexture(flappy.tex[i]);
    for (int i = 0; i < MAX_PIPE; i++) UnloadTexture(pipes[i].tex);
}

void InitGame(bool firstInit) {
    if (!firstInit) UnloadGameTextures();

    gameState = STAR;

    // Load Background & Base
    Texture2D bgTex = LoadTexture("./graphic/Game Objects/background-day.png");
    bg[0] = (Bg){ bgTex, (Vector2){0, 0} };
    bg[1] = (Bg){ bgTex, (Vector2){bgTex.width, 0} };

    Texture2D baseTex = LoadTexture("./graphic/Game Objects/base.png");
    base[0] = (Base){ baseTex, (Vector2){0, (float)windowHeight - 64} };
    base[1] = (Base){ baseTex, (Vector2){baseTex.width, (float)windowHeight - 64} };

    // Load Flappy
    flappy.tex[0] = LoadTexture("./graphic/Game Objects/yellowbird-midflap.png");
    flappy.tex[1] = LoadTexture("./graphic/Game Objects/yellowbird-downflap.png");
    flappy.tex[2] = LoadTexture("./graphic/Game Objects/yellowbird-upflap.png");
    
    flappy.sourceRec = (Rectangle){ 0, 0, (float)flappy.tex[0].width, (float)flappy.tex[0].height };
    flappy.destRec = (Rectangle){ 50, (float)windowHeight / 2, (float)flappy.tex[0].width, (float)flappy.tex[0].height };
    flappy.origin = (Vector2){ (float)flappy.destRec.width / 2, (float)flappy.destRec.height / 2 };
    
    flappy.rotation = 0.0f;
    flappy.velocity = 0.0f;
    flappy.gravity = 800.0f; // Disesuaikan agar lebih responsif
    flappy.jump = -250.0f;   // Nilai negatif karena koordinat Y ke bawah
    flappy.fanime = MID;

    // Load Pipes
    pipes[0].tex = LoadTexture("./graphic/Game Objects/pipe-green-1.png"); // Pastikan file ini ada (pipa atas)
    pipes[1].tex = LoadTexture("./graphic/Game Objects/pipe-green-2.png"); // Pipa bawah
    
    float randY = (float)GetRandomValue(-250, -50);
    pipes[0].position = (Vector2){ (float)windowWidth + 50, randY };
    pipes[1].position = (Vector2){ (float)windowWidth + 50, randY + pipes[0].tex.height + pipeGap };
    
    for (int i = 0; i < MAX_PIPE; i++) pipes[i].moveSpeed = 150;
}

void UpdateGame() {
    float dt = GetFrameTime();

    if (gameState != GAME_OVER) {
        // Scrolling Background & Base
        for (int i = 0; i < 2; i++) {
            bg[i].position.x -= 20 * dt; // Background lebih lambat (parallax)
            if (bg[i].position.x <= -bg[i].tex.width) bg[i].position.x = bg[1-i].position.x + bg[i].tex.width;

            base[i].position.x -= SCROLL_SPEED * dt;
            if (base[i].position.x <= -base[i].tex.width) base[i].position.x = base[1-i].position.x + base[i].tex.width;
        }

        // Animasi Sayap
        flappy.timerAnime += dt;
        if (flappy.timerAnime > 0.1f) {
            flappy.fanime = (flappy.fanime + 1) % 3;
            flappy.timerAnime = 0;
        }
    }

    if (gameState == STAR) {
        if (IsKeyPressed(KEY_SPACE)) gameState = PLAYING;
    } 
    else if (gameState == PLAYING) {
        // Fisika Burung
        flappy.velocity += flappy.gravity * dt;
        flappy.destRec.y += flappy.velocity * dt;

        // Rotasi
        if (flappy.velocity < 0) flappy.rotation = MAX_UPWARD_ANGLE;
        else flappy.rotation += flappy.velocity * 0.1f;
        
        if (flappy.rotation > MAX_DOWNWARD_ANGLE) flappy.rotation = MAX_DOWNWARD_ANGLE;

        if (IsKeyPressed(KEY_SPACE)) {
            flappy.velocity = flappy.jump;
        }

        // Cek Batas Layar
        if (flappy.destRec.y <= 0 || (flappy.destRec.y + flappy.destRec.height >= base[0].position.y)) {
            gameState = GAME_OVER;
        }

        // Gerakan Pipa
        pipes[0].position.x -= pipes[0].moveSpeed * dt;
        pipes[1].position.x = pipes[0].position.x;

        if (pipes[0].position.x + pipes[0].tex.width < 0) {
            float randY = (float)GetRandomValue(-250, -50);
            pipes[0].position.x = (float)windowWidth;
            pipes[0].position.y = randY;
            pipes[1].position.y = randY + pipes[0].tex.height + pipeGap;
        }

        // Tabrakan (Collision)
        for (int i = 0; i < MAX_PIPE; i++) {
            if (CheckCollisionRecs(
                (Rectangle){ pipes[i].position.x, pipes[i].position.y, (float)pipes[i].tex.width, (float)pipes[i].tex.height },
                (Rectangle){ flappy.destRec.x - flappy.origin.x, flappy.destRec.y - flappy.origin.y, flappy.destRec.width, flappy.destRec.height }
            )) {
                gameState = GAME_OVER;
            }
        }
    } 
    else if (gameState == GAME_OVER) {
        if (IsKeyPressed(KEY_ENTER)) InitGame(false);
    }
}

void DrawGame() {
    // Draw Backgrounds
    for (int i = 0; i < 2; i++) DrawTexture(bg[i].tex, (int)bg[i].position.x, (int)bg[i].position.y, WHITE);
    
    // Draw Pipes
    for (int i = 0; i < MAX_PIPE; i++) DrawTexture(pipes[i].tex, (int)pipes[i].position.x, (int)pipes[i].position.y, WHITE);

    // Draw Base
    for (int i = 0; i < 2; i++) DrawTexture(base[i].tex, (int)base[i].position.x, (int)base[i].position.y, WHITE);

    // Draw Flappy
    DrawTexturePro(flappy.tex[flappy.fanime], flappy.sourceRec, flappy.destRec, flappy.origin, flappy.rotation, WHITE);

    if (gameState == STAR) {
        DrawText("PRESS SPACE TO START", windowWidth/2 - MeasureText("PRESS SPACE TO START", 16)/2, windowHeight/2 + 50, 16, BLACK);
    } 
    else if (gameState == GAME_OVER) {
        DrawRectangle(0, 0, windowWidth, windowHeight, Fade(BLACK, 0.4f));
        DrawText("GAME OVER", windowWidth/2 - MeasureText("GAME OVER", 30)/2, windowHeight/2 - 40, 30, RAYWHITE);
        DrawText("PRESS ENTER TO RESTART", windowWidth/2 - MeasureText("PRESS ENTER TO RESTART", 14)/2, windowHeight/2 + 10, 14, LIGHTGRAY);
    }
}

int main() {
    InitWindow(windowWidth, windowHeight, "Flappy Bird - Raylib");
    SetTargetFPS(60);
    InitGame(true);

    while (!WindowShouldClose()) {
        UpdateGame();
        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawGame();
        EndDrawing();
    }

    UnloadGameTextures();
    CloseWindow();
    return 0;
}
