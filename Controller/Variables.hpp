#ifndef VARIABLES_H
#define VARIABLES_H

#include <Arduino.h>
#include <Arduino_FreeRTOS.h>
#include <semphr.h>
#include "FastLED.h"

// Sensors
#define TRIG_PIN 13  
#define ECHO_PIN 12 
#define V_SOUND_AIR 0.0343f
#define PIN_ITR20001_LEFT   A2
#define PIN_ITR20001_MIDDLE A1
#define PIN_ITR20001_RIGHT  A0
#define MIN_DISTANCE 10

// Actuators
#define KP 260 // 200 //150 //100 //130
#define KD 16 //8 //50 //4

// Enable/Disable motor control.
//  HIGH: motor control enabled
//  LOW: motor control disabled
#define PIN_Motor_STBY 3

// Group A Motors (Right Side)
// PIN_Motor_AIN_1: Digital output. HIGH: Forward, LOW: Backward
#define PIN_Motor_AIN_1 7
// PIN_Motor_PWMA: Analog output [0-255]. It provides speed.
#define PIN_Motor_PWMA 5

// Group B Motors (Left Side)
// PIN_Motor_BIN_1: Digital output. HIGH: Forward, LOW: Backward
#define PIN_Motor_BIN_1 8
// PIN_Motor_PWMB: Analog output [0-255]. It provides speed.
#define PIN_Motor_PWMB 6
#define INITIAL_VEL_RIGHT 160 //175 // 160 //130 //90 //85
#define INITIAL_VEL_LEFT 160 //175 // 160 //130 //100 //90 //85

#define TURN_FORWARD_FACTOR 1.0
#define TURN_REVERSE_FACTOR -0.35

#define FACTOR 0.6f // 0.6f
#define MOTORS_CONTROL_DELAY 25
#define DT (MOTORS_CONTROL_DELAY/1000.0f);
#define IR_SENSOR_THRESHOLD 500
#define SEARCHING_COUNTER_THRESHOLD 2 // 5
#define ADVANCE_COUNTER_THRESHOLD 1

#define PIN_RBGLED 4
#define NUM_LEDS 1

enum ControlStates {
  ADVANCE = 0,
  SEARCHING
};

// Communication
enum CommunicationStates {
  START = 0,
  LOST ,
  FOUND,
  OBSTACLE,
  VISIBLE,
  END,
  WAIT
};

// Global variables
extern volatile float obstacle_distance;

extern volatile bool is_line_detected;
extern int line_detected;
extern int total_line_estimations;
extern SemaphoreHandle_t mutex_init;
extern SemaphoreHandle_t obstacle_mutex;
extern volatile bool event_line_lost;
extern volatile bool event_init_search;
extern volatile bool event_stop_search;
extern volatile bool event_line_found;
extern volatile bool is_obstacle_detected;

extern CRGB leds[NUM_LEDS];

#endif