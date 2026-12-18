#include <Arduino_FreeRTOS.h>
#include <semphr.h>
#include "RobotControlTasks.hpp"
#include "RobotCommunicationTasks.hpp"
#include "Variables.hpp"

void setup() {
  Serial.begin(9600);

  mutex_init = xSemaphoreCreateBinary();
  obstacle_mutex = xSemaphoreCreateBinary();

  controlDevicesBegin();

  xTaskCreate(UltrasonicSensor, "UltrasonicSensor", 64, NULL, 2, NULL);
  xTaskCreate(LedControl, "LedControl", 64, NULL, 0, NULL);
  xTaskCreate(MotorsControl, "MotorsControl", 120, NULL, 3, NULL);
  xTaskCreate(SerialCommunication, "SerialCommunication", 200, NULL, 1, NULL);

}

void loop() {

}
