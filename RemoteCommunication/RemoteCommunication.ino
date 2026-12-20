#include "MQTTCommunications.hpp"
#include "SerialCommunication.hpp"

void setup() {
  Serial.begin(115200);
  initSerial();
  initMQTT();

  xTaskCreate(taskSerial,   "Serial",   4096, NULL, 2, NULL);
  xTaskCreate(taskMQTTHigh, "MQTTHigh", 8192, NULL, 1, NULL);
  xTaskCreate(taskMQTTLow,  "MQTTLow",  8192, NULL, 0, NULL);
}

void loop() {

}