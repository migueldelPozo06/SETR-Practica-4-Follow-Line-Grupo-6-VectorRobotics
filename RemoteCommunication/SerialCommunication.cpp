#include "SerialCommunication.hpp"
#include "WiFi.h"
#include "MQTTCommunications.hpp"

#define RXD2 33
#define TXD2 4
#define MAX_MSG_LENGTH 20

void initSerial() {
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);
}

void processFrame(char *frame, int length) {
  char type = frame[0];
  float value = 0;

  if (length > 2) {
    value = atof(frame + 2);
  }

  if (type == 'S' && !inLap) {
    sendPing = false;
    inLap = true;
    lapStart = xTaskGetTickCount();
    sendStart = true;
  } else if (type == 'E' && inLap) {
    inLap = false;
    lapTime = (xTaskGetTickCount() - lapStart) * portTICK_PERIOD_MS;
    sendEnd = true;
  } else if (type == 'O') {
    distance = value;
    sendObstacle = true;
  } else if (type == 'L') {
    sendLost = true;
  } else if (type == 'F') {
    sendFound = true;
  } else if (type == 'I') {
    sendInit = true;
  } else if (type == 'T') {
    sendStop = true;
  } else if (type == 'V') {
    visible = value;
    sendVisible = true;
  }
}

void taskSerial(void *pvParameters) {
  TickType_t xLastWakeTime;
  char frame[MAX_MSG_LENGTH];
  int length = 0;
  unsigned long lastReady = 0;

  while (1) {
    xLastWakeTime = xTaskGetTickCount();

    while (Serial2.available()) {
      char c = Serial2.read();
      if (c == '{') {
        length = 0;
      } else if (c == '}') {
        frame[length] = '\0';
        Serial.print("Recived: ");
        Serial.println(frame);
        processFrame(frame, length);
        length = 0;
        frame[0] = '\0';
      } else if (length < (MAX_MSG_LENGTH - 1)) {
        frame[length] = c;
        length++;
      }
    }

    if (!inLap && WiFi.status() == WL_CONNECTED && readyHigh && readyLow
        && xTaskGetTickCount() - lastReady >= (500 / portTICK_PERIOD_MS)) {
      Serial2.print("{R}");
      lastReady = xTaskGetTickCount();
    }

    xTaskDelayUntil(&xLastWakeTime, (10 / portTICK_PERIOD_MS));
  }
}