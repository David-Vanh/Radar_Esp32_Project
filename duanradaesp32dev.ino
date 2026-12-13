// ESP32 Dev: HC-SR04 + buzzer + SG90 servo + UART sender
// HC-SR04:
//   VCC  -> 5V
//   GND  -> GND
//   TRIG -> GPIO12
//   ECHO -> GPIO14 through a voltage divider if the sensor is powered by 5V
// Buzzer:
//   +    -> GPIO5
//   -    -> GND
// SG90:
//   Signal -> GPIO4
//   Brown  -> GND
//   Red    -> external 5V supply
// Important: servo supply GND and ESP32 GND must be connected together.

#include <ESP32Servo.h>

#define TRIG 12
#define ECHO 14
#define BUZZER 5
#define SERVO_PIN 4

const unsigned long SCAN_INTERVAL_MS = 20;
const unsigned long ECHO_TIMEOUT_US = 25000;

Servo servo;

int angle = 0;
int direction = 1;
unsigned long servoTime = 0;
unsigned long beepTime = 0;
bool beepState = false;
float distance = -1;

void setup() {
  Serial.begin(115200);

  servo.attach(SERVO_PIN);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(TRIG, LOW);
  digitalWrite(BUZZER, LOW);
}

void docCamBien() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, ECHO_TIMEOUT_US);

  if(duration == 0) {
    distance = -1;
  } else {
    distance = duration * 0.0343 / 2.0;
  }
}

void capNhatCoi() {
  if(distance < 0) {
    digitalWrite(BUZZER, LOW);
    beepState = false;
    return;
  }

  int interval;

  if(distance <= 10) {
    interval = 100;
  } else if(distance <= 50) {
    interval = 250;
  } else if(distance <= 100) {
    interval = 600;
  } else {
    interval = -1;
  }

  if(interval == -1) {
    digitalWrite(BUZZER, LOW);
    beepState = false;
    return;
  }

  if(millis() - beepTime >= interval) {
    beepTime = millis();
    beepState = !beepState;
    digitalWrite(BUZZER, beepState);
  }
}

void guiDuLieu(int measuredAngle) {
  Serial.print("<");
  Serial.print(measuredAngle);
  Serial.print(",");
  Serial.print(distance, 1);
  Serial.println(">");
}

void capNhatGocTiepTheo() {
  angle += direction;

  if(angle >= 180) {
    angle = 180;
    direction = -1;
  }

  if(angle <= 0) {
    angle = 0;
    direction = 1;
  }
}

void loop() {
  capNhatCoi();

  if(millis() - servoTime >= SCAN_INTERVAL_MS) {
    servoTime = millis();

    int measuredAngle = angle;
    servo.write(measuredAngle);
    docCamBien();
    capNhatCoi();
    guiDuLieu(measuredAngle);
    capNhatGocTiepTheo();
  }
}
