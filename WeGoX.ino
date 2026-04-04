#include <Wire.h>

#include <LiquidCrystal_I2C.h>

#include <NewPing.h>

#include <Servo.h>


// ── LCD SETUP ──────────────────────────────────────────
// Address 0x27 is most common. If display is blank, try 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ── MODES ──────────────────────────────────────────────
#define OBSTACLE_AVOIDING_MODE                    1
#define LINE_FOLLOWER_MODE                        2
#define LINE_FOLLOWER_WITH_OBSTACLE_AVOIDING_MODE 3
#define OBJECT_FOLLOWING_MODE                     4
#define TOTAL_MODES                               4

// ── BUTTON PINS (only 2 now — A4/A5 freed for I2C) ────
#define BUTTON_NEXT  2   // was Button 1
#define BUTTON_PREV  4   // was Button 2

// ── SENSOR / SERVO PINS ────────────────────────────────
#define SERVO_PIN               3
#define ULTRASONIC_SENSOR_TRIG  11
#define ULTRASONIC_SENSOR_ECHO  12

#define BOTTOM_IR_SENSOR_RIGHT  A0
#define BOTTOM_IR_SENSOR_LEFT   A1
#define TOP_IR_SENSOR_RIGHT     A3
#define TOP_IR_SENSOR_LEFT      A2

// ── MOTOR PINS ─────────────────────────────────────────
#define ENABLE_RIGHT_MOTOR  5
#define RIGHT_MOTOR_PIN1    7
#define RIGHT_MOTOR_PIN2    8
#define ENABLE_LEFT_MOTOR   6
#define LEFT_MOTOR_PIN1     9
#define LEFT_MOTOR_PIN2     10

// ── SPEED CONSTANTS ────────────────────────────────────
#define SPEED_FORWARD        150
#define SPEED_TURN           220  // ← FIXED: increased from 200 for more decisive turns
#define SPEED_BACK           180
#define SPEED_FOLLOW_SLOW     50
#define SPEED_FOLLOW_FAST    250
#define SPEED_FOLLOW_FWD     150
#define SPEED_REACQUIRE       80

// ── DISTANCE THRESHOLDS ────────────────────────────────
#define OBSTACLE_AVOID_DIST   30
#define LINE_OBSTACLE_DIST    20
#define FOLLOW_MIN_DIST       10
#define FOLLOW_MAX_DIST       30

// ── FIX 1: Mode-select gate ────────────────────────────
// Car will not move until a button is pressed to confirm mode
bool modeSelected = false;  // ← FIXED: starts as false, motors locked until button pressed

// ── MODE 1 STATE MACHINE ───────────────────────────────
enum ObstAvoidState
{
  OAS_FORWARD,
  OAS_STOP_BEFORE_SCAN,
  OAS_BACKING_UP,
  OAS_STOP_BEFORE_SWEEP,
  OAS_SCAN_LEFT,
  OAS_SCAN_RIGHT,
  OAS_TURNING,
  OAS_RESUME
};

ObstAvoidState oasState    = OAS_FORWARD;
unsigned long  oasTimer    = 0;
int            oasDistLeft  = 0;
int            oasDistRight = 0;

// ── MODE 3 STATE MACHINE ───────────────────────────────
enum LineAvoidState
{
  LAS_FOLLOW_LINE,
  LAS_BACKING_UP,
  LAS_BYPASSING,
  LAS_REACQUIRE_LINE
};

LineAvoidState lasState   = LAS_FOLLOW_LINE;
unsigned long  lasTimer   = 0;
unsigned long  lasTimeout = 0;

// ── GLOBAL STATE ───────────────────────────────────────
int  currentMode  = OBSTACLE_AVOIDING_MODE;
bool lastStateNext = HIGH;
bool lastStatePrev = HIGH;

NewPing mySensor(ULTRASONIC_SENSOR_TRIG, ULTRASONIC_SENSOR_ECHO, 400);
Servo   myServo;

// ── FORWARD DECLARATIONS ───────────────────────────────
void updateLCD();
void resetStateMachines();
void rotateMotor(int rightSpeed, int leftSpeed);

// ── LCD DISPLAY ────────────────────────────────────────
void updateLCD()
{
  // Add a small delay after clear — HD44780 needs ~2ms
  lcd.clear();
  delay(2);

  lcd.setCursor(0, 0);

  switch (currentMode)
  {
    case OBSTACLE_AVOIDING_MODE:
      lcd.print("Mode 1: Avoid   ");  // Pad to exactly 16 chars
      lcd.setCursor(0, 1);
      lcd.print(modeSelected ? "Obstacle avoid  " : "Press NEXT/PREV ");
      break;

    case LINE_FOLLOWER_MODE:
      lcd.print("Mode 2: Line    ");  // Pad to exactly 16 chars
      lcd.setCursor(0, 1);
      lcd.print(modeSelected ? "Line follower   " : "Press NEXT/PREV ");
      break;

    case LINE_FOLLOWER_WITH_OBSTACLE_AVOIDING_MODE:
      lcd.print("Mode 3: Line+OA ");  // Pad to exactly 16 chars
      lcd.setCursor(0, 1);
      lcd.print(modeSelected ? "Line + Obstacle " : "Press NEXT/PREV ");
      break;

    case OBJECT_FOLLOWING_MODE:
      lcd.print("Mode 4: Follow  ");  // Pad to exactly 16 chars
      lcd.setCursor(0, 1);
      lcd.print(modeSelected ? "Object follow   " : "Press NEXT/PREV ");
      break;
  }
}
// ── HELPER: safe distance ──────────────────────────────
int safeDistance()
{
  int d = mySensor.ping_cm();
  return (d == 0) ? 400 : d;
}

// ── HELPER: reset all state machines ──────────────────
void resetStateMachines()
{
  lasState   = LAS_FOLLOW_LINE;
  lasTimer   = 0;
  lasTimeout = 0;
  oasState   = OAS_FORWARD;
  oasTimer   = 0;
  myServo.write(90);
  rotateMotor(0, 0);
}

// ═══════════════════════════════════════════════════════
void setup()
{
  Serial.begin(9600);

lcd.init();
lcd.backlight();

// 🔹 Optional fade-in
lcd.noBacklight();
delay(200);
lcd.backlight();

// Text
String text = "WeGoX";

// 🔹 Center position (for 16x2 LCD)
int col = (16 - text.length()) / 2;

// 🔹 Bold effect animation (type + thickness)
lcd.setCursor(col, 0);

for (int i = 0; i < text.length(); i++) {
  // Print main char
  lcd.setCursor(col + i, 0);
  lcd.print(text[i]);

  // Print slight offset for "bold" effect
  lcd.setCursor(col + i, 1);
  lcd.print(text[i]);

  delay(150);
}

// 🔹 Small pause
delay(500);

// 🔹 Clear bottom row for UI
lcd.setCursor(0, 1);
lcd.print("                "); // clear row

// 🔹 Final screen
lcd.setCursor(col, 0);
lcd.print("WeGoX");

lcd.setCursor(0, 1);
lcd.print("Press NEXT/PREV");

delay(1200);

updateLCD();
  // Motor pins
  pinMode(ENABLE_RIGHT_MOTOR, OUTPUT);
  pinMode(RIGHT_MOTOR_PIN1,   OUTPUT);
  pinMode(RIGHT_MOTOR_PIN2,   OUTPUT);
  pinMode(ENABLE_LEFT_MOTOR,  OUTPUT);
  pinMode(LEFT_MOTOR_PIN1,    OUTPUT);
  pinMode(LEFT_MOTOR_PIN2,    OUTPUT);

  // Button pins
  pinMode(BUTTON_NEXT, INPUT_PULLUP);
  pinMode(BUTTON_PREV, INPUT_PULLUP);

  // IR sensor pins
  pinMode(BOTTOM_IR_SENSOR_RIGHT, INPUT);
  pinMode(BOTTOM_IR_SENSOR_LEFT,  INPUT);
  pinMode(TOP_IR_SENSOR_RIGHT,    INPUT);
  pinMode(TOP_IR_SENSOR_LEFT,     INPUT);

  myServo.attach(SERVO_PIN);
  myServo.write(90);
  rotateMotor(0, 0);
}

// ═══════════════════════════════════════════════════════
void loop()
{
  bool cNext = digitalRead(BUTTON_NEXT);
  bool cPrev = digitalRead(BUTTON_PREV);

  // ── FIX 1: NEXT button ─────────────────────────────
  if (lastStateNext == HIGH && cNext == LOW)
  {
    if (!modeSelected)
    {
      // First press: confirm/start current mode without changing it
      modeSelected = true;
    }
    else
    {
      // Already running: cycle to next mode, require re-confirm
      currentMode++;
      if (currentMode > TOTAL_MODES)
        currentMode = 1;
      modeSelected = false;
      resetStateMachines();
    }
    updateLCD();
  }

  // ── FIX 1: PREV button ─────────────────────────────
  if (lastStatePrev == HIGH && cPrev == LOW)
  {
    if (!modeSelected)
    {
      // Preview previous mode (still not started)
      currentMode--;
      if (currentMode < 1)
        currentMode = TOTAL_MODES;
      resetStateMachines();
    }
    else
    {
      // Already running: cycle back, require re-confirm
      currentMode--;
      if (currentMode < 1)
        currentMode = TOTAL_MODES;
      modeSelected = false;
      resetStateMachines();
    }
    updateLCD();
  }

  lastStateNext = cNext;
  lastStatePrev = cPrev;

  // ── FIX 1: Block all motion until mode is confirmed ─
  if (!modeSelected)
  {
    rotateMotor(0, 0);
    return;
  }

  // Mode dispatch
  switch (currentMode)
  {
    case OBSTACLE_AVOIDING_MODE:
      obstacleAvoidingControl();
      break;
    case LINE_FOLLOWER_MODE:
      lineFollowerControl();
      break;
    case LINE_FOLLOWER_WITH_OBSTACLE_AVOIDING_MODE:
      lineFollowerWithObstacleAvoidingControl();
      break;
    case OBJECT_FOLLOWING_MODE:
      objectFollowingControl();
      break;
  }

  if (currentMode == OBSTACLE_AVOIDING_MODE ||
      currentMode == OBJECT_FOLLOWING_MODE)
  {
    delay(20);
  }
}

// ═══════════════════════════════════════════════════════
// MODE 1 — Obstacle Avoiding
// ═══════════════════════════════════════════════════════
void obstacleAvoidingControl()
{
  unsigned long now = millis();

  switch (oasState)
  {
    case OAS_FORWARD:
      rotateMotor(SPEED_FORWARD, SPEED_FORWARD);
      if (safeDistance() < OBSTACLE_AVOID_DIST)
      {
        rotateMotor(0, 0);
        oasTimer = now;
        oasState = OAS_STOP_BEFORE_SCAN;
      }
      break;

    case OAS_STOP_BEFORE_SCAN:
      if (now - oasTimer >= 300)
      {
        rotateMotor(-SPEED_BACK, -SPEED_BACK);
        oasTimer = now;
        oasState = OAS_BACKING_UP;
      }
      break;

    case OAS_BACKING_UP:
      // ← FIXED: increased from 200ms to 500ms — car now clears the obstacle properly
      if (now - oasTimer >= 500)
      {
        rotateMotor(0, 0);
        oasTimer = now;
        oasState = OAS_STOP_BEFORE_SWEEP;
      }
      break;

    case OAS_STOP_BEFORE_SWEEP:
      if (now - oasTimer >= 300)
      {
        myServo.write(180);
        oasTimer = now;
        oasState = OAS_SCAN_LEFT;
      }
      break;

    case OAS_SCAN_LEFT:
      // ← FIXED: was 400ms, increased to 500ms so servo fully settles before reading
      if (now - oasTimer >= 500)
      {
        oasDistLeft = safeDistance();
        myServo.write(0);
        oasTimer = now;
        oasState = OAS_SCAN_RIGHT;
      }
      break;

    case OAS_SCAN_RIGHT:
      // ← FIXED: was 400ms, increased to 500ms so servo fully settles before reading
      if (now - oasTimer >= 500)
      {
        oasDistRight = safeDistance();
        myServo.write(90);
        oasTimer = now;

        // ← FIXED: If BOTH sides are blocked (corner), back up more instead of spinning uselessly
        if (oasDistLeft < 15 && oasDistRight < 15)
        {
          rotateMotor(-SPEED_BACK, -SPEED_BACK);
          oasState = OAS_BACKING_UP;
        }
        else
        {
          if (oasDistLeft >= oasDistRight)
            rotateMotor(SPEED_TURN, -SPEED_TURN);   // turn left
          else
            rotateMotor(-SPEED_TURN, SPEED_TURN);   // turn right
          oasState = OAS_TURNING;
        }
      }
      break;

    case OAS_TURNING:
      // ← FIXED: increased from 400ms to 700ms for a full enough turn to escape corners
      if (now - oasTimer >= 700)
      {
        rotateMotor(0, 0);
        oasTimer = now;
        oasState = OAS_RESUME;
      }
      break;

    case OAS_RESUME:
      if (now - oasTimer >= 300)
      {
        // ← FIXED: re-check distance AFTER turning — if still blocked, scan again
        if (safeDistance() < OBSTACLE_AVOID_DIST)
        {
          oasTimer = now;
          oasState = OAS_STOP_BEFORE_SCAN;
        }
        else
        {
          oasState = OAS_FORWARD;
        }
      }
      break;
  }
}

// ═══════════════════════════════════════════════════════
// MODE 2 — Line Follower
// ═══════════════════════════════════════════════════════
void lineFollowerControl()
{
  int rightIR = digitalRead(BOTTOM_IR_SENSOR_RIGHT);
  int leftIR  = digitalRead(BOTTOM_IR_SENSOR_LEFT);

  if      (rightIR == LOW  && leftIR == LOW)  rotateMotor(SPEED_FORWARD, SPEED_FORWARD);
  else if (rightIR == HIGH && leftIR == LOW)  rotateMotor(-SPEED_TURN, SPEED_TURN);
  else if (rightIR == LOW  && leftIR == HIGH) rotateMotor(SPEED_TURN, -SPEED_TURN);
  else                                         rotateMotor(0, 0);
}

// ═══════════════════════════════════════════════════════
// MODE 3 — Line Follower + Obstacle Avoidance
// ═══════════════════════════════════════════════════════
void lineFollowerWithObstacleAvoidingControl()
{
  unsigned long now     = millis();
  int           rightIR = digitalRead(BOTTOM_IR_SENSOR_RIGHT);
  int           leftIR  = digitalRead(BOTTOM_IR_SENSOR_LEFT);

  switch (lasState)
  {
    case LAS_FOLLOW_LINE:
      if (rightIR == LOW && leftIR == LOW)
      {
        if (safeDistance() < LINE_OBSTACLE_DIST)
        {
          rotateMotor(-SPEED_BACK, -SPEED_BACK);
          lasTimer = now;
          lasState = LAS_BACKING_UP;
        }
        else
          rotateMotor(SPEED_FORWARD, SPEED_FORWARD);
      }
      else if (rightIR == HIGH && leftIR == LOW)
        rotateMotor(-SPEED_TURN, SPEED_TURN);
      else if (rightIR == LOW && leftIR == HIGH)
        rotateMotor(SPEED_TURN, -SPEED_TURN);
      else
        rotateMotor(0, 0);
      break;

    case LAS_BACKING_UP:
      if (now - lasTimer >= 300)
      {
        rotateMotor(SPEED_TURN, -SPEED_TURN);
        lasTimer = now;
        lasState = LAS_BYPASSING;
      }
      break;

    case LAS_BYPASSING:
    {
      const unsigned long BYPASS_DURATION = 600;
      if (now - lasTimer >= BYPASS_DURATION)
      {
        rotateMotor(SPEED_REACQUIRE, -SPEED_REACQUIRE);
        lasTimer   = now;
        lasTimeout = now;
        lasState   = LAS_REACQUIRE_LINE;
      }
      else
      {
        if (now - lasTimer < 200)
          rotateMotor(SPEED_TURN, -SPEED_TURN);
        else
          rotateMotor(SPEED_FORWARD, SPEED_FORWARD);
      }
      break;
    }

    case LAS_REACQUIRE_LINE:
    {
      const unsigned long REACQUIRE_TIMEOUT = 2500;
      bool lineFound = (rightIR == LOW || leftIR == LOW);
      bool timedOut  = (now - lasTimeout >= REACQUIRE_TIMEOUT);

      if (lineFound || timedOut)
        lasState = LAS_FOLLOW_LINE;
      else
        rotateMotor(SPEED_REACQUIRE, -SPEED_REACQUIRE);
      break;
    }
  }
}

// ═══════════════════════════════════════════════════════
// MODE 4 — Object Following
// ═══════════════════════════════════════════════════════
void objectFollowingControl()
{
  int distance = safeDistance();
  int rightIR  = digitalRead(TOP_IR_SENSOR_RIGHT);
  int leftIR   = digitalRead(TOP_IR_SENSOR_LEFT);

  if      (rightIR == LOW  && leftIR == HIGH)
    rotateMotor(SPEED_FOLLOW_SLOW, SPEED_FOLLOW_FAST);
  else if (rightIR == HIGH && leftIR == LOW)
    rotateMotor(SPEED_FOLLOW_FAST, SPEED_FOLLOW_SLOW);
  else if (distance >= FOLLOW_MIN_DIST && distance <= FOLLOW_MAX_DIST)
    rotateMotor(SPEED_FOLLOW_FWD, SPEED_FOLLOW_FWD);
  else
    rotateMotor(0, 0);
}

// ═══════════════════════════════════════════════════════
// MOTOR CONTROL
// ═══════════════════════════════════════════════════════
void rotateMotor(int rightSpeed, int leftSpeed)
{
  digitalWrite(RIGHT_MOTOR_PIN1, rightSpeed >= 0 ? HIGH : LOW);
  digitalWrite(RIGHT_MOTOR_PIN2, rightSpeed >= 0 ? LOW  : HIGH);
  digitalWrite(LEFT_MOTOR_PIN1,  leftSpeed  >= 0 ? HIGH : LOW);
  digitalWrite(LEFT_MOTOR_PIN2,  leftSpeed  >= 0 ? LOW  : HIGH);
  analogWrite(ENABLE_RIGHT_MOTOR, abs(rightSpeed));
  analogWrite(ENABLE_LEFT_MOTOR,  abs(leftSpeed));
}
