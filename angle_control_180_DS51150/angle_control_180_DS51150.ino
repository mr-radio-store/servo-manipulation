#include <MCUFRIEND_kbv.h>
#include <TouchScreen.h>
#include <Adafruit_GFX.h>
#include <Servo.h>

MCUFRIEND_kbv tft;

// --- Hardware Configuration ---
#define YP A1
#define XM A2
#define YM 7
#define XP 6
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

#define SERVO_PIN 45
Servo myServo;

const int MIN_PULSE = 550;
const int MAX_PULSE = 2550;

// --- UI Theme ---
#define BLACK      0x0000
#define WHITE      0xFFFF
#define GRAY       0x8410
#define DARK_GREEN 0x0200 

// --- State Variables ---
int currentPos = 0;       // Current resting position (0 or 180)
int targetActive = -1;    // -1 = Idle (all grey), 0 = Sofa active, 180 = Table active
bool isMoving = false;
const int sweepDelay = 66; 

// ================= UI FUNCTIONS =================

void drawButtons() {
    int screenW = 320;
    int screenH = 240;
    int halfW = screenW / 2;
    int textY = (screenH / 2) - 10;

    tft.setTextSize(3);
    tft.setTextColor(BLACK);

    // --- LEFT BUTTON (Sofa) ---
    // Only turns Green if it is currently moving to 0 degrees
    uint16_t leftColor = (targetActive == 0) ? DARK_GREEN : GRAY;
    tft.fillRect(0, 0, halfW, screenH, leftColor);
    tft.drawRect(0, 0, halfW, screenH, WHITE);
    tft.setCursor(45, textY); 
    tft.print("Sofa");

    // --- RIGHT BUTTON (Table) ---
    // Only turns Green if it is currently moving to 180 degrees
    uint16_t rightColor = (targetActive == 180) ? DARK_GREEN : GRAY;
    tft.fillRect(halfW, 0, halfW, screenH, rightColor);
    tft.drawRect(halfW, 0, halfW, screenH, WHITE);
    tft.setCursor(halfW + 35, textY);
    tft.print("Table");
}

// ================= SERVO LOGIC =================

void moveServo(int target) {
    if (target == currentPos) return;
    
    isMoving = true;
    targetActive = target; // Set the active target for the green color
    drawButtons();         // Update UI immediately to show green during rotation

    myServo.attach(SERVO_PIN, MIN_PULSE, MAX_PULSE);

    if (target > currentPos) {
        for (int pos = currentPos; pos <= target; pos++) {
            myServo.write(pos);
            delay(sweepDelay); 
        }
    } else {
        for (int pos = currentPos; pos >= target; pos--) {
            myServo.write(pos);
            delay(sweepDelay);
        }
    }

    currentPos = target; 
    myServo.write(target);
    delay(150);
    myServo.detach(); 

    targetActive = -1;     // Reset target to idle state
    isMoving = false;
    drawButtons();         // Change all back to Grey
}

// ================= MAIN PROGRAM =================

void setup() {
    uint16_t ID = tft.readID();
    tft.begin(ID);
    tft.setRotation(1); 
    tft.fillScreen(BLACK);
    drawButtons(); // Starts both Grey
}

void loop() {
    TSPoint p = ts.getPoint();

    pinMode(XM, OUTPUT);
    pinMode(YP, OUTPUT);
    pinMode(XP, OUTPUT);
    pinMode(YM, OUTPUT);

    if (p.z > 200 && p.z < 1000 && !isMoving) {
        int x = map(p.y, 920, 120, 0, 320);

        if (x > 160 && currentPos != 180) {
            moveServo(180);
        } 
        else if (x <= 160 && currentPos != 0) {
            moveServo(0);
        }
    }
}