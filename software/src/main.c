#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <windows.h>

#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 700
#define MAX_DISTANCE 40 
#define DANGER_DISTANCE 20

int currentAngle = 15;
int currentDistance = 999;
int isConnected = 0; 

HANDLE hSerial;

typedef struct {
    int angle;
    int distance;
    float alpha; 
} RadarBlip;

RadarBlip blips[180];

void ConnectToArduino() {
    for (int i = 1; i <= 20; i++) {
        char portName[20];
        sprintf(portName, "\\\\.\\COM%d", i);
        
        hSerial = CreateFile(portName, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        
        if (hSerial != INVALID_HANDLE_VALUE) {
            DCB dcb = { 0 };
            dcb.DCBlength = sizeof(dcb);
            GetCommState(hSerial, &dcb);
            dcb.BaudRate = CBR_115200; 
            dcb.ByteSize = 8;
            dcb.StopBits = ONESTOPBIT;
            dcb.Parity = NOPARITY;
            SetCommState(hSerial, &dcb);
            
            isConnected = 1;
            return;
        }
    }
    isConnected = 0; 
}

void ReadSerialData() {
    if (!isConnected) return;
    
    char buffer[64];
    DWORD bytesRead;
    
    if (ReadFile(hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        sscanf(buffer, "%d,%d.", &currentAngle, &currentDistance);
    }
}

void UpdateData() {
    if (isConnected) {
        ReadSerialData();
    } else {
        static int dir = 1;
        currentAngle += dir;
        if (currentAngle >= 165 || currentAngle <= 15) dir = -dir;
        
        if (currentAngle >= 85 && currentAngle <= 95) currentDistance = 15;
        else currentDistance = 999;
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
    SetTargetFPS(60);

    ConnectToArduino();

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
            DrawText("STATUS: CONNECTED", 20, SCREEN_HEIGHT - 40, 20, GREEN);
        } else {
            DrawText("STATUS: SIMULATION", 20, SCREEN_HEIGHT - 40, 20, ORANGE);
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

    if (isConnected) CloseHandle(hSerial);
    CloseWindow();
    return 0;
}