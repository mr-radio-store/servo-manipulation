#include <MCUFRIEND_kbv.h>
#include <TouchScreen.h>
#include <Adafruit_GFX.h>
#include <Servo.h>

// ====== TFT + Touch Configuration ======
MCUFRIEND_kbv tft;

// Standard Pins for 2.4" Shield
#define YP A1
#define XM A2
#define YM 7
#define XP 6

TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

// Based on your raw Serial data
#define TS_MINX 150
#define TS_MAXX 900
#define TS_MINY 120
#define TS_MAXY 920

#define MINPRESSURE 200
#define MAXPRESSURE 1000

// ====== Servo Configuration ======
#define SERVO_PIN 52
Servo myServo;
int currentAngle = 90;

// ====== UI Layout (Landscape: 320x240) ======
#define BTN_W 120
#define BTN_H 80

int forwardX = 180; // Right Side
int forwardY = 80;

int backwardX = 20;  // Left Side
int backwardY = 80;

void drawUI() {
  tft.fillScreen(0x0000); // Black

  // FORWARD Button (Green)
  tft.fillRect(forwardX, forwardY, BTN_W, BTN_H, 0x07E0);
  tft.drawRect(forwardX, forwardY, BTN_W, BTN_H, 0xFFFF); // White Border
  tft.setTextColor(0xFFFF);
  tft.setTextSize(2);
  tft.setCursor(forwardX + 20, forwardY + 30);
  tft.print("FORWARD");

  // BACK Button (Red)
  tft.fillRect(backwardX, backwardY, BTN_W, BTN_H, 0xF800);
  tft.drawRect(backwardX, backwardY, BTN_W, BTN_H, 0xFFFF);
  tft.setCursor(backwardX + 35, backwardY + 30);
  tft.print("BACK");
  
  tft.setCursor(10, 10);
  tft.print("Servo Touch Control");
}

void moveServo(int target) {
  if (currentAngle == target) return;
  
  myServo.attach(SERVO_PIN);
  
  // Smooth movement loop
  if (currentAngle < target) {
    for (int pos = currentAngle; pos <= target; pos++) {
      myServo.write(pos);
      delay(15); 
    }
  } else {
    for (int pos = currentAngle; pos >= target; pos--) {
      myServo.write(pos);
      delay(15);
    }
  }
  
  currentAngle = target;
  delay(200);
  myServo.detach(); // Stop jitter/heat
}

void setup() {
  Serial.begin(9600);
  uint16_t ID = tft.readID();
  tft.begin(ID);
  tft.setRotation(1); // Landscape
  
  drawUI();
  
  myServo.attach(SERVO_PIN);
  myServo.write(currentAngle);
  delay(500);
  myServo.detach();
}

void loop() {
  TSPoint p = ts.getPoint();

  // IMPORTANT: Restore pins for the Mega/Shield shared bus
  pinMode(XM, OUTPUT);
  pinMode(YP, OUTPUT);

  if (p.z > MINPRESSURE && p.z < MAXPRESSURE) {
    
    /* * COORDINATE FIX:
     * In Rotation 1 (Landscape), we map:
     * Screen X (0-320) comes from Raw Y
     * Screen Y (0-240) comes from Raw X
     */
    int x = map(p.y, TS_MAXY, TS_MINY, 0, 320); 
    int y = map(p.x, TS_MINX, TS_MAXX, 0, 240);

    // Diagnostic: Draw a small yellow dot to confirm "exact side"
    tft.fillCircle(x, y, 3, 0xFFE0); 

    // --- FORWARD CHECK ---
    if (x > forwardX && x < (forwardX + BTN_W) && y > forwardY && y < (forwardY + BTN_H)) {
      Serial.println("Action: FORWARD");
      moveServo(180);
    }

    // --- BACK CHECK ---
    if (x > backwardX && x < (backwardX + BTN_W) && y > backwardY && y < (backwardY + BTN_H)) {
      Serial.println("Action: BACK");
      moveServo(0);
    }
    
    delay(100); // Small debounce
  }
}