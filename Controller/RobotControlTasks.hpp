#ifndef ROBOT_CONTROL_TASKS_H
#define ROBOT_CONTROL_TASKS_H

#include <Arduino.h>
#include <Arduino_FreeRTOS.h>
#include <semphr.h>
#include "FastLED.h"
#include "Variables.hpp"

void controlDevicesBegin();
void LedControl(void *parameter);
void MotorsControl(void *parameter);
void UltrasonicSensor(void *parameter);

#endif