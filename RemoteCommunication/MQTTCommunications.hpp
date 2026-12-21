#ifndef MQTT_COMMUNICATIONS_HPP
#define MQTT_COMMUNICATIONS_HPP

#include <Arduino.h>

extern volatile bool inLap;
extern volatile bool readyHigh;
extern volatile bool readyLow;
extern volatile bool sendPing;
extern volatile unsigned long lapStart;
extern volatile unsigned long lapTime;

extern volatile bool sendStart;
extern volatile bool sendEnd;
extern volatile bool sendObstacle;
extern volatile bool sendLost;
extern volatile bool sendFound;
extern volatile bool sendInit;
extern volatile bool sendStop;
extern volatile bool sendVisible;

extern volatile int distance;
extern volatile float visible;

void initMQTT();
void taskMQTTHigh(void *pvParameters);
void taskMQTTLow(void *pvParameters);

#endif
