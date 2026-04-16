#include <SoftwareSerial.h>

// Bluetooth
SoftwareSerial BT(2, 3); // RX, TX

// TB6612FNG
const int PWMA = 5;
const int AIN1 = 7;
const int AIN2 = 8;

const int PWMB = 6;
const int BIN1 = 9;
const int BIN2 = 10;

const int STBY = 4;

// Velocidad
const int leftSpeed = 180;
const int rightSpeed = 180;

// Estado actual
int leftState = 0;   // -1 atrás, 0 parado, 1 adelante
int rightState = 0;  // -1 atrás, 0 parado, 1 adelante

// Último refresco recibido por motor
unsigned long lastLeftCmdMs = 0;
unsigned long lastRightCmdMs = 0;

// Si no llegan refrescos en este tiempo, parar motor
const unsigned long commandTimeoutMs = 120;

void setup() {
  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);

  pinMode(PWMB, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);

  stopLeftMotor();
  stopRightMotor();

  Serial.begin(9600);
  BT.begin(9600);

  Serial.println("Dead-man tank control ready");
}

void loop() {
  readCommandsFromBluetooth();
  readCommandsFromUSB();
  applyTimeoutSafety();
  applyMotorStates();
}

void readCommandsFromBluetooth() {
  while (BT.available()) {
    char cmd = BT.read();
    handleCommand(cmd);
  }
}

void readCommandsFromUSB() {
  while (Serial.available()) {
    char cmd = Serial.read();
    handleCommand(cmd);
  }
}

void handleCommand(char cmd) {
  unsigned long now = millis();

  switch (cmd) {
    // Izquierdo adelante
    case 'Q':
    case 'q':
      leftState = 1;
      lastLeftCmdMs = now;
      break;

    // Izquierdo atrás
    case 'A':
    case 'a':
      leftState = -1;
      lastLeftCmdMs = now;
      break;

    // Derecho adelante
    case 'W':
    case 'w':
      rightState = 1;
      lastRightCmdMs = now;
      break;

    // Derecho atrás
    case 'S':
    case 's':
      rightState = -1;
      lastRightCmdMs = now;
      break;

    default:
      break;
  }
}

void applyTimeoutSafety() {
  unsigned long now = millis();

  if (leftState != 0 && (now - lastLeftCmdMs > commandTimeoutMs)) {
    leftState = 0;
  }

  if (rightState != 0 && (now - lastRightCmdMs > commandTimeoutMs)) {
    rightState = 0;
  }
}

void applyMotorStates() {
  digitalWrite(STBY, HIGH);

  if (leftState == 1) {
    leftForward(leftSpeed);
  } else if (leftState == -1) {
    leftBackward(leftSpeed);
  } else {
    stopLeftMotor();
  }

  if (rightState == 1) {
    rightForward(rightSpeed);
  } else if (rightState == -1) {
    rightBackward(rightSpeed);
  } else {
    stopRightMotor();
  }
}

void leftForward(int speedVal) {
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);
  analogWrite(PWMA, speedVal);
}

void leftBackward(int speedVal) {
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, HIGH);
  analogWrite(PWMA, speedVal);
}

void stopLeftMotor() {
  analogWrite(PWMA, 0);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
}

void rightForward(int speedVal) {
  digitalWrite(BIN1, HIGH);
  digitalWrite(BIN2, LOW);
  analogWrite(PWMB, speedVal);
}

void rightBackward(int speedVal) {
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, HIGH);
  analogWrite(PWMB, speedVal);
}

void stopRightMotor() {
  analogWrite(PWMB, 0);
  digitalWrite(BIN1, LOW);
  digitalWrite(BIN2, LOW);
}