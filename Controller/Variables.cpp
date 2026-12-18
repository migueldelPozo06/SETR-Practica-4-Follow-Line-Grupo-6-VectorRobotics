#include "Variables.hpp"

volatile float obstacle_distance = 0;

volatile bool is_line_detected = false;
int line_detected = 0;
int total_line_estimations = 0;
volatile bool event_line_lost = false;
volatile bool event_init_search = false;
volatile bool event_stop_search = false;
volatile bool event_line_found = false;
volatile bool is_obstacle_detected = false;

SemaphoreHandle_t mutex_init = NULL;
SemaphoreHandle_t obstacle_mutex = NULL;
SemaphoreHandle_t event_mutex = NULL;

CRGB leds[NUM_LEDS];