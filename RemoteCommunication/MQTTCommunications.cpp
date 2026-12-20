#include "WiFi.h"
#include "Adafruit_MQTT.h"
#include "Adafruit_MQTT_Client.h"
#include "MQTTCommunications.hpp"
#include "secrets.h" //Archivo donde se guarda el email a usar y la contraseña

const char* ssid = "eduroam";

WiFiClient clientHigh;
WiFiClient clientLow;

Adafruit_MQTT_Client mqttHigh(&clientHigh, "193.147.79.117", 21883);
Adafruit_MQTT_Client mqttLow(&clientLow, "193.147.79.117", 21883);

Adafruit_MQTT_Publish publisherHigh = Adafruit_MQTT_Publish(&mqttHigh, "/SETR/2026/6/");
Adafruit_MQTT_Publish publisherLow = Adafruit_MQTT_Publish(&mqttLow, "/SETR/2026/6/");

volatile bool inLap = false;
volatile bool readyHigh = false;
volatile bool readyLow = false;
volatile bool sendPing = false;
volatile unsigned long lapStart = 0;
volatile unsigned long lapTime = 0;

volatile bool sendStart = false;
volatile bool sendEnd = false;
volatile bool sendObstacle = false;
volatile bool sendLost = false;
volatile bool sendFound = false;
volatile bool sendInit = false;
volatile bool sendStop = false;
volatile bool sendVisible = false;

volatile int distance = 0;
volatile float visible = 0;

void connectMQTT(Adafruit_MQTT_Client *mqtt) {
  while (!mqtt->connected()) {
    if (mqtt->connect() != 0) {
      Serial.println("Error MQTT");
      mqtt->disconnect();
      TickType_t wait = xTaskGetTickCount();
      xTaskDelayUntil(&wait, (2000 / portTICK_PERIOD_MS));
    }
  }
}

void initMQTT() {
  WiFi.disconnect(true);
  WiFi.begin(ssid, WPA2_AUTH_PEAP, EAP_IDENTITY, EAP_USERNAME, EAP_PASSWORD); //Identity, username, password estan en secrets y corresponden al correo ,2 veces, y la contraseña
  while (WiFi.status() != WL_CONNECTED) {
    TickType_t wait = xTaskGetTickCount();
    xTaskDelayUntil(&wait, (500 / portTICK_PERIOD_MS));
    Serial.print(".");
  }
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  connectMQTT(&mqttHigh);
  connectMQTT(&mqttLow);
}

void sendMessage(Adafruit_MQTT_Client *mqtt, Adafruit_MQTT_Publish *publisher, const char *json) {
  connectMQTT(mqtt);
  while (!publisher->publish(json)) {
    mqtt->disconnect();
    connectMQTT(mqtt);
  }
  Serial.println(json);
}

void sendAction(Adafruit_MQTT_Client *mqtt, Adafruit_MQTT_Publish *publisher, const char *action) {
  char json[150];
  sprintf(json,
          "{\n"
          "    \"team_name\": \"vectorRobotics\",\n"
          "    \"id\": \"6\",\n"
          "    \"action\": \"%s\"\n"
          "}",
          action);
  sendMessage(mqtt, publisher, json);
}

void sendNumber(Adafruit_MQTT_Client *mqtt, Adafruit_MQTT_Publish *publisher,
                const char *action, const char *field, unsigned long number) {
  char json[150];
  sprintf(json,
          "{\n"
          "    \"team_name\": \"vectorRobotics\",\n"
          "    \"id\": \"6\",\n"
          "    \"action\": \"%s\",\n"
          "    \"%s\": %lu\n"
          "}",
          action, field, number);
  sendMessage(mqtt, publisher, json);
}

void taskMQTTHigh(void *pvParameters) {
  TickType_t xLastWakeTime;

  while (1) {
    xLastWakeTime = xTaskGetTickCount();

    readyHigh = mqttHigh.connected();
    if (!inLap) {
      connectMQTT(&mqttHigh);
    }

    if (sendStart) {
      sendStart = false;
      sendAction(&mqttHigh, &publisherHigh, "START_LAP");
      sendPing = true;
    }
    if (sendLost) {
      sendLost = false;
      sendAction(&mqttHigh, &publisherHigh, "LINE_LOST");
    }
    if (sendFound) {
      sendFound = false;
      sendAction(&mqttHigh, &publisherHigh, "LINE_FOUND");
    }
    if (sendObstacle) {
      sendObstacle = false;
      sendNumber(&mqttHigh, &publisherHigh, "OBSTACLE_DETECTED", "distance", distance);
    }
    if (sendEnd) {
      sendEnd = false;
      sendNumber(&mqttHigh, &publisherHigh, "END_LAP", "time", lapTime);
    }

    xTaskDelayUntil(&xLastWakeTime, (20 / portTICK_PERIOD_MS));
  }
}

void taskMQTTLow(void *pvParameters) {
  TickType_t xLastWakeTime;
  unsigned long nextPing = 0;

  while (1) {
    xLastWakeTime = xTaskGetTickCount();

    readyLow = mqttLow.connected();
    if (!inLap) {
      connectMQTT(&mqttLow);
    }

    if (sendInit) {
      sendInit = false;
      sendAction(&mqttLow, &publisherLow, "INIT_LINE_SEARCH");
    }
    if (sendStop) {
      sendStop = false;
      sendAction(&mqttLow, &publisherLow, "STOP_LINE_SEARCH");
    }

    if (!inLap || !sendPing) {
      nextPing = 0;
    } else if (xTaskGetTickCount() - lapStart >= nextPing) {
      unsigned long t = (xTaskGetTickCount() - lapStart) * portTICK_PERIOD_MS;
      if (nextPing == 0) {
        t = 0;
      }
      sendNumber(&mqttLow, &publisherLow, "PING", "time", t);
      nextPing = nextPing + (4000 / portTICK_PERIOD_MS);
    }

    if (sendVisible) {
      sendVisible = false;
      sendNumber(&mqttHigh, &publisherHigh, "VISIBLE_LINE", "value", visible);
    }

    xTaskDelayUntil(&xLastWakeTime, (50 / portTICK_PERIOD_MS));
  }
}