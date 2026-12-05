#include "raylib.h"
#include <stdio.h>
#include <math.h>

#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 700
#define MAX_DISTANCE 40 
#define DANGER_DISTANCE 20

int currentAngle = 15;
int currentDistance = 999;
int isConnected = 0; 

Sound beepSound;
int isBeeping = 0;

typedef struct {
    int angle;
    int distance;
    float alpha; 
} RadarBlip;

RadarBlip blips[180];

void ReadFromFile() {
    FILE *file = fopen("radar_data.txt", "r");
    if (file != NULL) {
        isConnected = 1;
        int a, d;
        if (fscanf(file, "%d,%d.", &a, &d) == 2) {
            currentAngle = a;
            currentDistance = d;
        }
        fclose(file);
    } else {
        isConnected = 0;
    }
}

void UpdateData() {
    ReadFromFile();

    if (!isConnected) {
        static int dir = 1;
        currentAngle += dir;
        if (currentAngle >= 165 || currentAngle <= 15) dir = -dir;
        currentDistance = 999; 
    }

    if (currentDistance > 0 && currentDistance < MAX_DISTANCE) {
        blips[currentAngle].angle = currentAngle;
        blips[currentAngle].distance = currentDistance;
        blips[currentAngle].alpha = 1.0f;
    }

    for (int i = 0; i < 180; i++) {
        if (blips[i].alpha > 0.0f) {
            blips[i].alpha -= 0.02f;
            if (blips[i].alpha < 0.0f) blips[i].alpha = 0.0f;
        }
    }

    if (currentDistance < DANGER_DISTANCE && !isBeeping) {
        PlaySound(beepSound);
        isBeeping = 1;
    } else if (currentDistance >= DANGER_DISTANCE) {
        isBeeping = 0;
    }
}

void DrawRadarBackground() {
    Vector2 center = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT - 60.0f };
    float radius = 500.0f;

    for (int i = 1; i <= 4; i++) {
        DrawCircleLines((int)center.x, (int)center.y, (radius / 4.0f) * i, GREEN);
    }

    for (int a = 15; a <= 165; a += 30) {
        float rad = a * (PI / 180.0f);
        Vector2 end = { center.x + cosf(rad) * radius, center.y - sinf(rad) * radius };
        DrawLineV(center, end, GREEN);
    }
}

void DrawSweepLine() {
    Vector2 center = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT - 60.0f };
    float radius = 500.0f;
    float rad = currentAngle * (PI / 180.0f);

    Vector2 end = { center.x + cosf(rad) * radius, center.y - sinf(rad) * radius };
    DrawLineEx(center, end, 3.0f, LIME);
}

void DrawBlips() {
    Vector2 center = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT - 60.0f };
    float maxRadius = 500.0f;

    for (int i = 0; i < 180; i++) {
        if (blips[i].alpha > 0.0f && blips[i].distance < MAX_DISTANCE) {
            float rad = blips[i].angle * (PI / 180.0f);
            float distPx = (blips[i].distance / (float)MAX_DISTANCE) * maxRadius;

            Vector2 pos = { center.x + cosf(rad) * distPx, center.y - sinf(rad) * distPx };
            
            if (blips[i].distance < DANGER_DISTANCE) {
                DrawCircleV(pos, 8.0f, Fade(RED, blips[i].alpha));
            } else {
                DrawCircleV(pos, 6.0f, Fade(ORANGE, blips[i].alpha));
            }
        }
    }
}

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "EchoSweep-C | 1st Year Project");
    InitAudioDevice();
    SetTargetFPS(60);

    beepSound = LoadSound("assets/beep.wav");

    for (int i = 0; i < 180; i++) blips[i].alpha = 0.0f;

    while (!WindowShouldClose()) {
        UpdateData();

        BeginDrawing();
        
        if (currentDistance < DANGER_DISTANCE) {
            ClearBackground((Color){ 30, 5, 5, 255 }); 
        } else {
            ClearBackground((Color){ 10, 15, 10, 255 });
        }

        DrawRadarBackground();
        DrawBlips();
        DrawSweepLine();

        DrawText("ECHOSWEEP-C RADAR", 20, 20, 24, LIME);
        DrawText(TextFormat("ANGLE: %d deg", currentAngle), 20, 60, 20, WHITE);
        
        if (isConnected) {
            DrawText("STATUS: CONNECTED TO ARDUINO", 20, SCREEN_HEIGHT - 40, 20, GREEN);
        } else {
            DrawText("STATUS: WAITING FOR DATA...", 20, SCREEN_HEIGHT - 40, 20, ORANGE);
        }

        if (currentDistance < DANGER_DISTANCE) {
            DrawText("!!! WARNING: OBJECT TOO CLOSE !!!", 20, 150, 30, RED);
            DrawText(TextFormat("DISTANCE: %d cm", currentDistance), 20, 90, 20, RED);
        } else if (currentDistance < MAX_DISTANCE) {
            DrawText(TextFormat("DISTANCE: %d cm", currentDistance), 20, 90, 20, ORANGE);
        } else {
            DrawText("DISTANCE: CLEAR", 20, 90, 20, GRAY);
        }

        EndDrawing();
    }

    UnloadSound(beepSound);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}