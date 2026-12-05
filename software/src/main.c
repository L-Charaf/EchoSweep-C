/**
 * EchoSweep-C Radar System - Desktop Radar GUI (C99 + Raylib)
 * -----------------------------------------------------------
 * Renders a real-time 180-degree ultrasonic radar scope using Raylib.
 * Reads live telemetry from `radar_data.txt` (written by `serial_bridge.py`)
 * to avoid <windows.h> vs "raylib.h" compilation conflicts on Windows.
 *
 * Automatic Fallback:
 * If `radar_data.txt` is missing or empty, the application automatically runs
 * in Simulation Mode with synthetic targets so instructors and evaluators can
 * test every visual and audio alert without physical hardware attached.
 *
 * Controls:
 *   [M] Toggle Forced Simulation Mode / Auto File Mode
 *   [S] Mute / Unmute Proximity Alarm Sound
 *   [C] Clear Stored Radar Blips
 */

#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Window & Radar Geometry Constants
#define SCREEN_WIDTH        1200
#define SCREEN_HEIGHT       720
#define MIN_ANGLE           15
#define MAX_ANGLE           165
#define MAX_RANGE_CM        40.0f
#define ALARM_DISTANCE_CM   20
#define TRAIL_LENGTH        22
#define FILE_STALE_SEC      2.5
#define BEEP_COOLDOWN_SEC   0.35f

typedef struct {
    int angle;
    int distance;
    bool valid;
} RadarPacket;

typedef struct {
    float simAngle;
    int simDirection;
    float targetPhase;
} SimState;

/* -------------------------------------------------------------------------- */
/* Portable Math & Drawing Helpers                                            */
/* -------------------------------------------------------------------------- */

static float DegToRad(float deg) {
    return deg * ((float)M_PI / 180.0f);
}

/**
 * Converts radar polar coordinates (0..180 deg, distance in cm) to screen XY.
 * Angle 0 deg points right (+X), 90 deg points straight up (-Y), 180 deg left (-X).
 */
static Vector2 PolarToScreen(Vector2 origin, float radiusPx, float angleDeg, float distCm) {
    float clampedDist = distCm;
    if (clampedDist < 0.0f) clampedDist = 0.0f;
    if (clampedDist > MAX_RANGE_CM) clampedDist = MAX_RANGE_CM;

    float r = (clampedDist / MAX_RANGE_CM) * radiusPx;
    float rad = DegToRad(angleDeg);

    Vector2 pt;
    pt.x = origin.x + cosf(rad) * r;
    pt.y = origin.y - sinf(rad) * r;
    return pt;
}

/**
 * Draws a crisp semicircular arc using line segments so rendering is identical
 * across all Raylib 4.x / 5.x releases without sector-winding differences.
 */
static void DrawRadarArc(Vector2 origin, float radius, float startDeg, float endDeg, Color color) {
    const int segments = 90;
    float step = (endDeg - startDeg) / (float)segments;
    for (int i = 0; i < segments; i++) {
        float a1 = DegToRad(startDeg + step * (float)i);
        float a2 = DegToRad(startDeg + step * (float)(i + 1));
        Vector2 p1 = { origin.x + cosf(a1) * radius, origin.y - sinf(a1) * radius };
        Vector2 p2 = { origin.x + cosf(a2) * radius, origin.y - sinf(a2) * radius };
        DrawLineEx(p1, p2, 1.5f, color);
    }
}

/* -------------------------------------------------------------------------- */
/* Telemetry File Reader & Simulation Generator                               */
/* -------------------------------------------------------------------------- */

static const char *DATA_FILE_CANDIDATES[] = {
    "radar_data.txt",
    "../radar_data.txt",
    "../../radar_data.txt",
    "bridge/radar_data.txt"
};

static const char *BEEP_FILE_CANDIDATES[] = {
    "assets/beep.wav",
    "../assets/beep.wav",
    "../../assets/beep.wav"
};

/**
 * Attempts to read and parse "angle,distance." from `radar_data.txt`.
 * Returns a packet with `valid = false` if missing, empty, or malformed.
 */
static RadarPacket ReadRadarDataFile(const char **resolvedPathOut) {
    RadarPacket packet = { 90, 999, false };
    const int count = (int)(sizeof(DATA_FILE_CANDIDATES) / sizeof(DATA_FILE_CANDIDATES[0]));

    for (int i = 0; i < count; i++) {
        const char *path = DATA_FILE_CANDIDATES[i];
        FILE *fp = fopen(path, "r");
        if (!fp) {
            continue;
        }

        char line[128] = {0};
        if (fgets(line, sizeof(line), fp) != NULL) {
            int parsedAngle = 0;
            int parsedDist = 0;
            if (sscanf(line, " %d , %d", &parsedAngle, &parsedDist) == 2) {
                if (parsedAngle >= 0 && parsedAngle <= 180 && parsedDist >= 0) {
                    packet.angle = parsedAngle;
                    packet.distance = parsedDist;
                    packet.valid = true;
                    if (resolvedPathOut) {
                        *resolvedPathOut = path;
                    }
                    fclose(fp);
                    return packet;
                }
            }
        }
        fclose(fp);
    }

    return packet;
}

/**
 * Loads `assets/beep.wav` from whichever relative directory the binary was launched.
 */
static Sound LoadAlarmSound(bool *loadedOut) {
    Sound snd = {0};
    *loadedOut = false;

    const int count = (int)(sizeof(BEEP_FILE_CANDIDATES) / sizeof(BEEP_FILE_CANDIDATES[0]));
    for (int i = 0; i < count; i++) {
        if (FileExists(BEEP_FILE_CANDIDATES[i])) {
            snd = LoadSound(BEEP_FILE_CANDIDATES[i]);
            if (snd.frameCount > 0) {
                *loadedOut = true;
                return snd;
            }
        }
    }
    return snd;
}

/**
 * Generates realistic synthetic radar sweeps when hardware / radar_data.txt is absent.
 * Includes a stationary target (~28 cm) and an oscillating close-range target (<20 cm)
 * to demonstrate both red object blips and the proximity alarm beep.
 */
static RadarPacket StepSimulation(SimState *sim, float dt) {
    const float sweepSpeedDegPerSec = 58.0f;
    sim->simAngle += (float)sim->simDirection * sweepSpeedDegPerSec * dt;
    sim->targetPhase += dt;

    if (sim->simAngle >= (float)MAX_ANGLE) {
        sim->simAngle = (float)MAX_ANGLE;
        sim->simDirection = -1;
    } else if (sim->simAngle <= (float)MIN_ANGLE) {
        sim->simAngle = (float)MIN_ANGLE;
        sim->simDirection = 1;
    }

    int angle = (int)roundf(sim->simAngle);
    int distance = 145; // Default clear background echo (>40cm)

    // Virtual Target 1: Stationary obstacle at 55..63 deg, ~27 cm (Red blip)
    if (angle >= 55 && angle <= 63) {
        distance = 27 + (abs(angle - 59) / 2);
    }

    // Virtual Target 2: Moving intruder around 112..128 deg, 13..31 cm (Triggers <20cm alarm)
    float movingCenter = 120.0f + sinf(sim->targetPhase * 0.45f) * 14.0f;
    float movingDist   = 21.0f + sinf(sim->targetPhase * 0.90f) * 8.0f;
    if (fabsf((float)angle - movingCenter) <= 4.5f) {
        distance = (int)roundf(movingDist);
    }

    RadarPacket pkt = { angle, distance, true };
    return pkt;
}

/* -------------------------------------------------------------------------- */
/* Main Application Loop                                                      */
/* -------------------------------------------------------------------------- */

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "EchoSweep-C | Ultrasonic Radar Console");
    SetTargetFPS(60);

    InitAudioDevice();
    bool hasBeepSound = false;
    Sound beepSound = LoadAlarmSound(&hasBeepSound);

    // Per-degree persistence buffers for sweep trail and object blips
    float blipAlpha[181] = {0};
    int   blipDist[181]  = {0};
    int   trailAngles[TRAIL_LENGTH];
    for (int i = 0; i < TRAIL_LENGTH; i++) {
        trailAngles[i] = 90;
    }

    SimState sim = { (float)MIN_ANGLE, 1, 0.0f };
    bool forceSimMode = false;
    bool audioMuted   = false;
    bool usingSimMode = true;

    int currentAngle    = 90;
    int currentDistance = 999;
    float beepCooldown  = 0.0f;
    double lastLiveTimestamp = -10.0;
    const char *activeFilePath = "radar_data.txt";

    // Color Palette (Deep Obsidian + Calibrated Phosphor Green + Red Threat Blips)
    const Color bgColor        = (Color){ 6, 10, 15, 255 };
    const Color hudPanelColor  = (Color){ 13, 19, 29, 255 };
    const Color gridGreen      = (Color){ 16, 185, 129, 110 };
    const Color gridDimGreen   = (Color){ 16, 185, 129, 45 };
    const Color beamGreen      = (Color){ 52, 211, 153, 255 };
    const Color threatRed      = (Color){ 239, 68, 68, 255 };
    const Color textPrimary    = (Color){ 226, 232, 240, 255 };
    const Color textMuted      = (Color){ 148, 163, 184, 255 };
    const Color borderSlate    = (Color){ 30, 41, 59, 255 };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (beepCooldown > 0.0f) {
            beepCooldown -= dt;
        }

        // Keyboard Controls
        if (IsKeyPressed(KEY_M)) {
            forceSimMode = !forceSimMode;
        }
        if (IsKeyPressed(KEY_S)) {
            audioMuted = !audioMuted;
        }
        if (IsKeyPressed(KEY_C)) {
            for (int a = 0; a <= 180; a++) {
                blipAlpha[a] = 0.0f;
                blipDist[a] = 0;
            }
        }

        // Acquire Telemetry (Live File or Automatic Simulation Fallback)
        RadarPacket filePacket = ReadRadarDataFile(&activeFilePath);
        double now = GetTime();

        if (!forceSimMode && filePacket.valid) {
            lastLiveTimestamp = now;
            usingSimMode = false;
            currentAngle = filePacket.angle;
            currentDistance = filePacket.distance;
        } else if (!forceSimMode && (now - lastLiveTimestamp) < FILE_STALE_SEC && lastLiveTimestamp > 0.0) {
            // Brief grace window prevents flicker if Python is swapping radar_data.txt
            usingSimMode = false;
        } else {
            usingSimMode = true;
            RadarPacket simPacket = StepSimulation(&sim, dt);
            currentAngle = simPacket.angle;
            currentDistance = simPacket.distance;
        }

        // Clamp angle safety
        if (currentAngle < 0) currentAngle = 0;
        if (currentAngle > 180) currentAngle = 180;

        // Shift sweep trail history
        if (trailAngles[0] != currentAngle) {
            for (int i = TRAIL_LENGTH - 1; i > 0; i--) {
                trailAngles[i] = trailAngles[i - 1];
            }
            trailAngles[0] = currentAngle;
        }

        // Decay existing blips smoothly
        for (int a = 0; a <= 180; a++) {
            if (blipAlpha[a] > 0.0f) {
                blipAlpha[a] -= dt * 0.28f;
                if (blipAlpha[a] < 0.0f) blipAlpha[a] = 0.0f;
            }
        }

        // Register red blip if object is within < 40 cm
        bool objectDetected = (currentDistance > 0 && currentDistance < (int)MAX_RANGE_CM);
        bool alarmActive    = (currentDistance > 0 && currentDistance < ALARM_DISTANCE_CM);

        if (objectDetected) {
            blipDist[currentAngle] = currentDistance;
            blipAlpha[currentAngle] = 1.0f;
        }

        // Trigger Beep alarm when distance < 20 cm
        if (alarmActive && !audioMuted && beepCooldown <= 0.0f) {
            if (hasBeepSound && IsAudioDeviceReady()) {
                PlaySound(beepSound);
            }
            beepCooldown = BEEP_COOLDOWN_SEC;
        }

        /* ------------------------------------------------------------------ */
        /* Render Frame                                                       */
        /* ------------------------------------------------------------------ */
        BeginDrawing();
        ClearBackground(bgColor);

        const Vector2 radarOrigin = { SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT - 125.0f };
        const float radarRadius   = 510.0f;

        // Header Bar
        DrawRectangle(0, 0, SCREEN_WIDTH, 56, hudPanelColor);
        DrawLine(0, 56, SCREEN_WIDTH, 56, borderSlate);
        DrawText("ECHOSWEEP-C ULTRASONIC RADAR", 28, 17, 22, textPrimary);

        const char *modeLabel = usingSimMode
            ? "MODE: SIMULATION (radar_data.txt inactive)"
            : "MODE: LIVE HARDWARE (radar_data.txt)";
        Color modeColor = usingSimMode ? (Color){ 245, 158, 11, 255 } : beamGreen;
        int modeTextWidth = MeasureText(modeLabel, 18);
        DrawText(modeLabel, SCREEN_WIDTH - modeTextWidth - 28, 19, 18, modeColor);

        // Concentric Distance Rings (10cm, 20cm, 30cm, 40cm)
        for (int ring = 1; ring <= 4; ring++) {
            float r = (radarRadius / 4.0f) * (float)ring;
            Color ringColor = (ring == 2) ? (Color){ 239, 68, 68, 95 } : gridGreen;
            DrawRadarArc(radarOrigin, r, 0.0f, 180.0f, ringColor);

            char ringLabel[16];
            snprintf(ringLabel, sizeof(ringLabel), "%dcm", ring * 10);
            DrawText(ringLabel, (int)(radarOrigin.x + r - 34), (int)(radarOrigin.y + 10), 15, textMuted);
            DrawText(ringLabel, (int)(radarOrigin.x - r + 8),  (int)(radarOrigin.y + 10), 15, textMuted);
        }

        // Baseline Horizon & Radial Angle Lines
        DrawLineEx(
            (Vector2){ radarOrigin.x - radarRadius, radarOrigin.y },
            (Vector2){ radarOrigin.x + radarRadius, radarOrigin.y },
            2.0f,
            gridGreen
        );

        const int radialAngles[] = { 15, 30, 60, 90, 120, 150, 165 };
        for (int i = 0; i < 7; i++) {
            int deg = radialAngles[i];
            Vector2 endPt = PolarToScreen(radarOrigin, radarRadius, (float)deg, MAX_RANGE_CM);
            Color lineCol = (deg == MIN_ANGLE || deg == MAX_ANGLE) ? gridGreen : gridDimGreen;
            DrawLineEx(radarOrigin, endPt, 1.2f, lineCol);

            Vector2 labelPt = PolarToScreen(radarOrigin, radarRadius + 24.0f, (float)deg, MAX_RANGE_CM);
            char degText[12];
            snprintf(degText, sizeof(degText), "%d deg", deg);
            int tw = MeasureText(degText, 15);
            DrawText(degText, (int)(labelPt.x - tw * 0.5f), (int)(labelPt.y - 8), 15, textMuted);
        }

        // Phosphor Sweep Trail
        for (int i = TRAIL_LENGTH - 1; i >= 1; i--) {
            float fade = 1.0f - ((float)i / (float)TRAIL_LENGTH);
            Color trailCol = (Color){ 16, 185, 129, (unsigned char)(fade * 115.0f) };
            Vector2 tip = PolarToScreen(radarOrigin, radarRadius, (float)trailAngles[i], MAX_RANGE_CM);
            DrawLineEx(radarOrigin, tip, 3.0f, trailCol);
        }

        // Active Sweep Beam (Green when clear, Red segment beyond object when hit)
        if (objectDetected) {
            Vector2 hitPt = PolarToScreen(radarOrigin, radarRadius, (float)currentAngle, (float)currentDistance);
            Vector2 maxPt = PolarToScreen(radarOrigin, radarRadius, (float)currentAngle, MAX_RANGE_CM);
            DrawLineEx(radarOrigin, hitPt, 3.0f, beamGreen);
            DrawLineEx(hitPt, maxPt, 3.0f, (Color){ 239, 68, 68, 170 });
        } else {
            Vector2 beamEnd = PolarToScreen(radarOrigin, radarRadius, (float)currentAngle, MAX_RANGE_CM);
            DrawLineEx(radarOrigin, beamEnd, 3.0f, beamGreen);
        }

        // Persistent Red Blips for Objects < 40 cm
        for (int a = MIN_ANGLE; a <= MAX_ANGLE; a++) {
            if (blipAlpha[a] > 0.01f && blipDist[a] > 0 && blipDist[a] < (int)MAX_RANGE_CM) {
                Vector2 pt = PolarToScreen(radarOrigin, radarRadius, (float)a, (float)blipDist[a]);
                unsigned char alphaByte = (unsigned char)(blipAlpha[a] * 255.0f);
                Color glow = (Color){ 239, 68, 68, (unsigned char)(alphaByte / 3) };
                Color core = (Color){ 248, 113, 113, alphaByte };
                DrawCircleV(pt, 11.0f, glow);
                DrawCircleV(pt, 5.5f, core);
            }
        }

        // Origin Servo Pivot Hub
        DrawCircleV(radarOrigin, 7.0f, beamGreen);

        // Proximity Alarm Banner (< 20 cm)
        if (alarmActive) {
            DrawRectangle(SCREEN_WIDTH / 2 - 210, 74, 420, 38, (Color){ 127, 29, 29, 230 });
            DrawRectangleLines(SCREEN_WIDTH / 2 - 210, 74, 420, 38, threatRed);
            const char *alertMsg = "PROXIMITY ALARM: OBJECT < 20 CM";
            int alertW = MeasureText(alertMsg, 18);
            DrawText(alertMsg, SCREEN_WIDTH / 2 - alertW / 2, 84, 18, WHITE);
        }

        // Bottom Telemetry HUD Bar
        const int hudY = SCREEN_HEIGHT - 86;
        DrawRectangle(0, hudY, SCREEN_WIDTH, 86, hudPanelColor);
        DrawLine(0, hudY, SCREEN_WIDTH, hudY, borderSlate);

        char angleBuf[32];
        snprintf(angleBuf, sizeof(angleBuf), "%3d deg", currentAngle);
        DrawText("SERVO ANGLE", 32, hudY + 16, 14, textMuted);
        DrawText(angleBuf, 32, hudY + 38, 28, textPrimary);

        char distBuf[32];
        if (currentDistance >= 400) {
            snprintf(distBuf, sizeof(distBuf), "OUT OF RANGE");
        } else {
            snprintf(distBuf, sizeof(distBuf), "%3d cm", currentDistance);
        }
        DrawText("ULTRASONIC RANGE", 240, hudY + 16, 14, textMuted);
        DrawText(distBuf, 240, hudY + 38, 28, alarmActive ? threatRed : (objectDetected ? (Color){ 251, 146, 60, 255 } : beamGreen));

        const char *statusStr = alarmActive
            ? "CRITICAL (<20cm BEEP)"
            : (objectDetected ? "OBJECT DETECTED (<40cm)" : "SECTOR CLEAR");
        Color statusCol = alarmActive ? threatRed : (objectDetected ? (Color){ 248, 113, 113, 255 } : beamGreen);
        DrawText("DETECTION STATUS", 510, hudY + 16, 14, textMuted);
        DrawText(statusStr, 510, hudY + 40, 22, statusCol);

        const char *audioStr = audioMuted ? "ALARM AUDIO: MUTED [S]" : (hasBeepSound ? "ALARM AUDIO: ARMED [S]" : "ALARM AUDIO: NO WAV");
        DrawText("[M] Toggle Sim Mode   [C] Clear Blips", 850, hudY + 18, 15, textMuted);
        DrawText(audioStr, 850, hudY + 44, 15, audioMuted ? (Color){ 245, 158, 11, 255 } : textPrimary);

        EndDrawing();
    }

    if (hasBeepSound) {
        UnloadSound(beepSound);
    }
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
