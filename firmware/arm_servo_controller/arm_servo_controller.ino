#include <Servo.h>

// Pin mapping for Arduino Uno:
// Pin 9  -> Servo 1 (joint1: Base rotation)
// Pin 10 -> Servo 2 (joint2: Shoulder)
// Pin 11 -> Servo 3 (joint3: Elbow - optional)
// Pin 6  -> Servo 4 (joint4: Wrist - optional)
const int NUM_JOINTS = 4;
const int SERVO_PINS[NUM_JOINTS] = {9, 10, 11, 6};

Servo servos[NUM_JOINTS];

const int BUFFER_SIZE = 64;
char rxBuffer[BUFFER_SIZE];
int rxIndex = 0;

void parseAndMove(char* line) {
  int angles[NUM_JOINTS];
  int count = 0;

  char* token = strtok(line, ",");
  while (token != NULL && count < NUM_JOINTS) {
    int angle = atoi(token);
    angles[count] = constrain(angle, 0, 180);
    count++;
    token = strtok(NULL, ",");
  }

  // Move servos if at least 2 joint angles were parsed
  if (count >= 2) {
    for (int i = 0; i < count; i++) {
      servos[i].write(angles[i]);
    }
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < NUM_JOINTS; i++) {
    servos[i].attach(SERVO_PINS[i]);
    servos[i].write(90);  // Neutral / Home position (0.0 rad -> 90 deg)
  }
}

void loop() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      rxBuffer[rxIndex] = '\0';
      if (rxIndex > 0) {
        parseAndMove(rxBuffer);
      }
      rxIndex = 0;
    } else if (c != '\r') {
      if (rxIndex < BUFFER_SIZE - 1) {
        rxBuffer[rxIndex++] = c;
      } else {
        rxIndex = 0;  // Guard against buffer overflow
      }
    }
  }
}
