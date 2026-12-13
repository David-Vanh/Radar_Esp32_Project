// ESP32-C3: GC9A01 radar display + UART receiver
// GC9A01:
//   VCC -> 3.3V
//   GND -> GND
//   SCL -> GPIO4
//   SDA -> GPIO6
//   DC  -> GPIO9
//   CS  -> GPIO10
//   RST -> GPIO8
// UART packet format from the other ESP32: <angle,distance>

#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <SPI.h>
#include <stdlib.h>
#include <string.h>

#define TFT_DC 9
#define TFT_CS 10
#define TFT_RST 8

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);

uint16_t gridColor;
uint16_t circleColor;

int step = 20;
int start = 20;
int angle = 0;
int direction = 1;
const int cx = 120;
const int cy = 120;
const int R = 100;
const int tailLength = 20;
int oldAngle = 0;
float distance = -1;
int oldTargetX = -1;
int oldTargetY = -1;

char data[32];
byte dataIndex = 0;
bool frameReady = false;

void setup() {
  Serial.begin(115200);

  tft.begin();
  tft.setRotation(0);
  tft.fillScreen(GC9A01A_BLACK);
  tft.setTextColor(tft.color565(120, 255, 120));
  tft.setTextSize(1);

  gridColor = tft.color565(0, 35, 0);
  circleColor = tft.color565(0, 150, 0);

  nenrada();
}

void nhanUART() {
  while(Serial.available()) {
    char c = Serial.read();

    if(c == '<') {
      dataIndex = 0;
      data[0] = '\0';
    } else if(c == '>') {
      data[dataIndex] = '\0';
      char *dauPhay = strchr(data, ',');

      if(dauPhay != NULL) {
        *dauPhay = '\0';

        int newAngle = atoi(data);

        if(newAngle > angle) {
          direction = 1;
        } else if(newAngle < angle) {
          direction = -1;
        }

        angle = newAngle;
        distance = atof(dauPhay + 1);
        frameReady = true;
      }

      dataIndex = 0;
      data[0] = '\0';
    } else if(dataIndex < sizeof(data) - 1) {
      data[dataIndex++] = c;
      data[dataIndex] = '\0';
    }
  }
}

void khoangcach() {
  if(distance > 0 && distance <= 100) {
    tft.setTextColor(GC9A01A_RED);
  } else {
    tft.setTextColor(GC9A01A_WHITE);
  }

  tft.fillRect(0, 220, 240, 30, GC9A01A_BLACK);
  tft.setCursor(100, 220);
  tft.print(angle);
  tft.print(" deg");
  tft.setCursor(100, 230);

  if(distance < 0) {
    tft.print("--.- cm");
  } else {
    tft.print(distance, 1);
    tft.print(" cm");
  }
}

void veMucTieu() {
  if(oldTargetX != -1) {
    tft.fillCircle(oldTargetX, oldTargetY, 4, GC9A01A_BLACK);
    oldTargetX = -1;
    oldTargetY = -1;
  }

  if(distance <= 0 || distance > 100) {
    return;
  }

  int r = map((int)distance, 0, 100, 0, R);
  float rad = angle * PI / 180.0;

  int x = cx + r * cos(rad);
  int y = cy - r * sin(rad);

  tft.fillCircle(x, y, 4, GC9A01A_RED);

  oldTargetX = x;
  oldTargetY = y;
}

void xoaDuoi() {
  for(int i = 0; i <= tailLength; i++) {
    int a;

    if(direction == 1) {
      a = oldAngle - i;
    } else {
      a = oldAngle + i;
    }

    if(a < 0 || a > 180) {
      continue;
    }

    float rad = a * PI / 180.0;

    int x = cx + R * cos(rad);
    int y = cy - R * sin(rad);

    tft.drawLine(cx, cy, x, y, GC9A01A_BLACK);
  }
}

void veDuoi() {
  for(int i = tailLength; i >= 0; i--) {
    int a;

    if(direction == 1) {
      a = angle - i;
    } else {
      a = angle + i;
    }

    if(a < 0 || a > 180) {
      continue;
    }

    float rad = a * PI / 180.0;

    int x = cx + R * cos(rad);
    int y = cy - R * sin(rad);

    uint16_t color;

    if(i < 2) {
      color = tft.color565(150, 255, 150);
    } else if(i < 5) {
      color = tft.color565(80, 220, 80);
    } else if(i < 10) {
      color = tft.color565(30, 150, 30);
    } else {
      color = tft.color565(0, 60, 0);
    }

    tft.drawLine(cx, cy, x, y, color);
  }

  oldAngle = angle;
}

void nenrada() {
  tft.fillCircle(120, 120, 2, circleColor);

  for(int x = start; x <= 220; x += step) {
    tft.drawFastVLine(x, start, 200, gridColor);
  }

  for(int y = start; y <= 220; y += step) {
    tft.drawFastHLine(start, y, 200, gridColor);
  }

  tft.drawFastVLine(120, 20, 200, circleColor);
  tft.drawFastHLine(20, 120, 200, circleColor);

  for(int r = 20; r <= 100; r += 20) {
    tft.drawCircle(120, 120, r, circleColor);
  }
}

void loop() {
  nhanUART();

  if(!frameReady) {
    return;
  }

  frameReady = false;

  xoaDuoi();
  nenrada();
  veDuoi();
  veMucTieu();
  khoangcach();
}
