#ifndef ROBOT_COMMUNICATION_TASKS_H
#define ROBOT_COMMUNICATION_TASKS_H

#include <Arduino.h>
#include <Arduino_FreeRTOS.h>
#include <semphr.h>
#include "Variables.hpp"

void SerialCommunication(void *parameter);

#endif