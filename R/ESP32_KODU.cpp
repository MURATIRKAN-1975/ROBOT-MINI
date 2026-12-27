// 4-pin L298N control (ENA and ENB jumpers installed on module)
// Confirm these GPIOs are free on your specific ESP32-S3 camera/PSRAM board.
const int IN1 = 5;   // Left motor group direction A
const int IN2 = 6;   // Left motor group direction B
const int IN3 = 7;   // Right motor group direction A
const int IN4 = 15;  // Right motor group direction B

enum MotorDir {
  DIR_COAST = 0,
  DIR_FWD,
  DIR_REV
};

void setSide(int pinA, int pinB, MotorDir dir) {
  switch (dir) {
    case DIR_FWD:
      digitalWrite(pinA, HIGH);
      digitalWrite(pinB, LOW);
      break;
    case DIR_REV:
      digitalWrite(pinA, LOW);
      digitalWrite(pinB, HIGH);
      break;
    case DIR_COAST:
    default:
      digitalWrite(pinA, LOW);
      digitalWrite(pinB, LOW);
      break;
  }
}

void setDrive(MotorDir leftDir, MotorDir rightDir) {
  setSide(IN1, IN2, leftDir);
  setSide(IN3, IN4, rightDir);
}

void driveForMs(MotorDir leftDir, MotorDir rightDir, unsigned long durationMs, unsigned long coastMs = 150) {
  setDrive(leftDir, rightDir);
  delay(durationMs);
  setDrive(DIR_COAST, DIR_COAST);
  if (coastMs > 0) {
    delay(coastMs);
  }
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Start in coast state before any motion
  setDrive(DIR_COAST, DIR_COAST);
  delay(500);
}

void loop() {
  driveForMs(DIR_FWD, DIR_FWD, 900);     // Forward burst
  driveForMs(DIR_FWD, DIR_REV, 450);     // Pivot right
  driveForMs(DIR_REV, DIR_REV, 700);     // Reverse burst
  driveForMs(DIR_COAST, DIR_COAST, 2000);
}