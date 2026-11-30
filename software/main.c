/*
 * EchoSweep-C - Ultrasonic Radar Interface
 * Copyright (c) 2026 LEBBAL CHARAF-EDDINE (HNS-RE2SD, Batna)
 * Licensed under the MIT License
 */

#include "raylib.h"
#include <math.h>
#include <stdio.h>

#define W 1160
#define H 640
#define SIM 1 // 1 = Simulation mode, 0 = Live Arduino USB

#if !SIM
#include <windows.h>
#endif

typedef struct {
    float dist;
    float alpha;
} Blip;

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(W, H, "EchoSweep-C | LEBBAL CHARAF-EDDINE");
    SetTargetFPS(60);

    // Virtual resolution scaling so fullscreen/maximize stays sharp and proportional
    RenderTexture2D target = LoadRenderTexture(W, H);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);

    Vector2 c = { 445.0f, H - 65.0f };
    float maxR = 405.0f;

    int ang = 15, dist = 999, dir = 1;
    int paused = 0, connected = 0;
    char portName[16] = "SIMULATED";

    Blip blips[181];
    float trail[181];
    for (int i = 0; i <= 180; i++) {
        blips[i].dist = -1.0f;
        blips[i].alpha = 0.0f;
        trail[i] = 0.0f;
    }

#if !SIM
    HANDLE hSerial = INVALID_HANDLE_VALUE;
    for (int p = 1; p <= 20; p++) {
        char path[32];
        sprintf(path, "\\\\.\\COM%d", p);
        hSerial = CreateFile(path, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        if (hSerial != INVALID_HANDLE_VALUE) {
            sprintf(portName, "COM%d", p);
            connected = 1;
            break;
        }
    }
    if (connected) {
        DCB dcb = { 0 };
        dcb.DCBlength = sizeof(dcb);
        GetCommState(hSerial, &dcb);
        dcb.BaudRate = CBR_9600;
        dcb.ByteSize = 8;
        dcb.StopBits = ONESTOPBIT;
        dcb.Parity = NOPARITY;
        SetCommState(hSerial, &dcb);

        COMMTIMEOUTS to = { 5, 0, 5, 0, 0 };
        SetCommTimeouts(hSerial, &to);
    } else {
        sprintf(portName, "NO DEVICE");
    }
    char buf[64];
    int idx = 0;
#else
    connected = 1;
#endif

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        if (IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11)) ToggleFullscreen();
        if (IsKeyPressed(KEY_C)) {
            for (int i = 0; i <= 180; i++) blips[i].alpha = 0.0f;
        }
        if (IsKeyPressed(KEY_S)) TakeScreenshot("radar_capture.png");

        if (!paused) {
#if SIM
            ang += dir;
            if (ang >= 165 || ang <= 15) dir = -dir;

            if (ang >= 55 && ang <= 72) dist = 28;
            else if (ang >= 115 && ang <= 125) dist = 13;
            else if (ang >= 142 && ang <= 148) dist = 35;
            else dist = 999;
#else
            if (connected) {
                char ch;
                DWORD n;
                while (ReadFile(hSerial, &ch, 1, &n, NULL) && n > 0) {
                    if (ch == '\n') {
                        buf[idx] = '\0';
                        sscanf(buf, "%d,%d", &ang, &dist);
                        idx = 0;
                    } else if (idx < 63) {
                        buf[idx++] = ch;
                    }
                }
            }
#endif
            if (ang >= 0 && ang <= 180) {
                trail[ang] = 1.0f;
                if (dist > 0 && dist <= 40) {
                    blips[ang].dist = (float)dist;
                    blips[ang].alpha = 1.0f;
                }
            }
        }

        float closest = 999.0f;
        int closestAng = -1;
        for (int i = 0; i <= 180; i++) {
            if (!paused && trail[i] > 0.0f) {
                trail[i] -= 0.025f;
                if (trail[i] < 0.0f) trail[i] = 0.0f;
            }
            if (!paused && blips[i].alpha > 0.0f) {
                blips[i].alpha -= 0.004f;
                if (blips[i].alpha < 0.0f) blips[i].alpha = 0.0f;
            }
            if (blips[i].alpha > 0.25f && blips[i].dist < closest) {
                closest = blips[i].dist;
                closestAng = i;
            }
        }

        // Render to virtual texture for crisp scaling at any window size
        BeginTextureMode(target);
        ClearBackground((Color){ 6, 12, 9, 255 });

        DrawCircleGradient((int)c.x, (int)c.y, maxR, (Color){ 12, 40, 22, 180 }, (Color){ 6, 12, 9, 255 });

        for (int a = 15; a <= 165; a++) {
            if (trail[a] > 0.01f) {
                float rad = a * (PI / 180.0f);
                Vector2 end = { c.x + cosf(rad) * maxR, c.y - sinf(rad) * maxR };
                DrawLineEx(c, end, 3.0f, (Color){ 30, 230, 90, (unsigned char)(trail[a] * 110) });
            }
        }

        for (int i = 1; i <= 4; i++) {
            float r = (maxR / 4.0f) * i;
            DrawCircleLines((int)c.x, (int)c.y, r, (Color){ 0, 190, 75, 110 });
            DrawText(TextFormat("%dcm", i * 10), (int)(c.x + r - 38), (int)(c.y - 20), 15, (Color){ 0, 210, 85, 200 });
            DrawText(TextFormat("%dcm", i * 10), (int)(c.x - r + 6), (int)(c.y - 20), 15, (Color){ 0, 210, 85, 200 });
        }

        DrawLineEx((Vector2){ c.x - maxR - 10, c.y }, (Vector2){ c.x + maxR + 10, c.y }, 2.0f, (Color){ 0, 190, 75, 140 });
        for (int a = 30; a <= 150; a += 30) {
            float rad = a * (PI / 180.0f);
            Vector2 end = { c.x + cosf(rad) * maxR, c.y - sinf(rad) * maxR };
            DrawLineV(c, end, (Color){ 0, 180, 70, 75 });
            Vector2 lbl = { c.x + cosf(rad) * (maxR + 18), c.y - sinf(rad) * (maxR + 18) };
            DrawText(TextFormat("%d°", a), (int)(lbl.x - 14), (int)(lbl.y - 8), 15, (Color){ 50, 230, 110, 220 });
        }

        float pulse = (sinf((float)GetTime() * 8.0f) + 1.0f) * 0.5f;
        for (int a = 15; a <= 165; a++) {
            if (blips[a].alpha > 0.02f) {
                float rad = a * (PI / 180.0f);
                float dPx = (blips[a].dist / 40.0f) * maxR;
                Vector2 pos = { c.x + cosf(rad) * dPx, c.y - sinf(rad) * dPx };
                unsigned char al = (unsigned char)(blips[a].alpha * 255);

                DrawCircleV(pos, 10.0f, (Color){ 255, 40, 40, (unsigned char)(al * 0.3f) });
                DrawCircleV(pos, 5.5f, (Color){ 255, 60, 60, al });

                if (a == closestAng) {
                    DrawCircleLines((int)pos.x, (int)pos.y, 12.0f + pulse * 6.0f, RED);
                }
            }
        }

        float sRad = ang * (PI / 180.0f);
        DrawLineEx(c, (Vector2){ c.x + cosf(sRad) * maxR, c.y - sinf(sRad) * maxR }, 3.0f, (Color){ 120, 255, 150, 255 });
        DrawCircleV(c, 6.0f, GREEN);

        // Right Telemetry & Copyright Panel
        int px = 910;
        DrawRectangle(px - 15, 15, 250, H - 30, (Color){ 10, 22, 16, 235 });
        DrawRectangleLines(px - 15, 15, 250, H - 30, (Color){ 0, 180, 75, 140 });

        DrawText("ECHOSWEEP-C", px, 30, 22, (Color){ 80, 255, 130, 255 });
        DrawText("ULTRASONIC RADAR", px, 56, 13, (Color){ 0, 180, 80, 220 });
        DrawLine(px, 80, px + 220, 80, (Color){ 0, 180, 75, 100 });

        DrawText("PORT / STATUS:", px, 95, 13, GRAY);
        DrawText(portName, px, 113, 18, connected ? GREEN : RED);

        DrawText("SCAN ANGLE:", px, 150, 13, GRAY);
        DrawText(TextFormat("%03d deg", ang), px, 168, 24, RAYWHITE);

        DrawText("LIVE DISTANCE:", px, 210, 13, GRAY);
        if (dist <= 40) {
            DrawText(TextFormat("%02d cm [ALERT]", dist), px, 228, 22, RED);
        } else {
            DrawText("CLEAR (>40cm)", px, 228, 18, (Color){ 0, 180, 80, 200 });
        }

        DrawText("CLOSEST TARGET:", px, 270, 13, GRAY);
        if (closestAng != -1) {
            DrawText(TextFormat("%.0f cm @ %d deg", closest, closestAng), px, 288, 18, ORANGE);
        } else {
            DrawText("NONE", px, 288, 18, DARKGRAY);
        }

        DrawLine(px, 330, px + 220, 330, (Color){ 0, 180, 75, 100 });
        DrawText("CONTROLS:", px, 345, 13, GRAY);
        DrawText("[SPACE] Pause / Run", px, 365, 14, LIGHTGRAY);
        DrawText("[F]     Fullscreen", px, 385, 14, LIGHTGRAY);
        DrawText("[C]     Clear Blips", px, 405, 14, LIGHTGRAY);
        DrawText("[S]     Screenshot", px, 425, 14, LIGHTGRAY);

        if (paused) {
            DrawRectangle(px, 455, 220, 28, (Color){ 180, 120, 0, 200 });
            DrawText("SCANNER PAUSED", px + 38, 462, 15, BLACK);
        }

        // Author & Copyright Box
        DrawLine(px, H - 95, px + 220, H - 95, (Color){ 0, 180, 75, 100 });
        DrawText("(c) 2026 DEVELOPED BY", px, H - 83, 11, GRAY);
        DrawText("LEBBAL CHARAF-EDDINE", px, H - 67, 14, (Color){ 80, 255, 130, 255 });
        DrawText("CS Student | HNS-RE2SD", px, H - 48, 12, LIGHTGRAY);
        DrawText("Batna, Algeria", px, H - 32, 12, GRAY);

        EndTextureMode();

        BeginDrawing();
        ClearBackground((Color){ 6, 12, 9, 255 });
        float scale = fminf((float)GetScreenWidth() / W, (float)GetScreenHeight() / H);
        Rectangle src = { 0.0f, 0.0f, (float)W, -(float)H };
        Rectangle dst = {
            (GetScreenWidth() - W * scale) * 0.5f,
            (GetScreenHeight() - H * scale) * 0.5f,
            W * scale,
            H * scale
        };
        DrawTexturePro(target.texture, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndDrawing();
    }

    UnloadRenderTexture(target);
#if !SIM
    if (connected) CloseHandle(hSerial);
#endif
    CloseWindow();
    return 0;
}
