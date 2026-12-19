#include "RobotControlTasks.hpp"

void controlMotor(int pinIN, int pinPWM, int velocity){

  if (velocity >= 0) {
    digitalWrite(pinIN, HIGH);
  } else {
    digitalWrite(pinIN, LOW);
  }

  if (velocity > 255) velocity = 255;
  if (velocity < -255) velocity = -255;

  analogWrite(pinPWM, abs(velocity));

}

void controlMotors(int right_velocity, int left_velocity) {

  digitalWrite(PIN_Motor_STBY, HIGH);

  controlMotor(PIN_Motor_AIN_1, PIN_Motor_PWMA, right_velocity);
  controlMotor(PIN_Motor_BIN_1, PIN_Motor_PWMB, left_velocity);

}

void controlDevicesBegin() {
  pinMode(PIN_Motor_STBY, OUTPUT);
  pinMode(PIN_Motor_AIN_1, OUTPUT);
  pinMode(PIN_Motor_PWMA, OUTPUT);
  pinMode(PIN_Motor_BIN_1, OUTPUT);
  pinMode(PIN_Motor_PWMB, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(PIN_ITR20001_LEFT, INPUT);
  pinMode(PIN_ITR20001_MIDDLE, INPUT);
  pinMode(PIN_ITR20001_RIGHT, INPUT);

  FastLED.addLeds<NEOPIXEL, PIN_RBGLED>(leds, NUM_LEDS);
  FastLED.setBrightness(20);

  digitalWrite(PIN_Motor_STBY, HIGH);
}

void LedControl(void *parameter) {

  (void) parameter;

  while (1) {

    if(is_line_detected) {
      leds[0] = CRGB::Green;
    } else {
      leds[0] = CRGB::Red;
    }

    FastLED.show();

    vTaskDelay(pdMS_TO_TICKS(200));
  }

}

void MotorsControl(void *parameter) {

  (void) parameter;

  int ir_left_local, ir_middle_local, ir_right_local;
  int local_obstacle_distance;
  float error = 0.0f, last_error = 0.0f;
  int right_velocity = 0, left_velocity = 0;
  float pid_derivative = 0.0f;
  float correction = 0.0f;
  int searching_counter = 0;
  int advance_counter = 0;
  int sensor_sum = 0;
  float factor;
  float abs_error;

  ControlStates controlState = ADVANCE;

  xSemaphoreTake(mutex_init, portMAX_DELAY);

  while (1) {

    ir_left_local = analogRead(PIN_ITR20001_LEFT);
    ir_middle_local = analogRead(PIN_ITR20001_MIDDLE);
    ir_right_local = analogRead(PIN_ITR20001_RIGHT);
    local_obstacle_distance = obstacle_distance;

    is_line_detected =
      (ir_left_local >= IR_SENSOR_THRESHOLD) ||
      (ir_middle_local >= IR_SENSOR_THRESHOLD) ||
      (ir_right_local >= IR_SENSOR_THRESHOLD);

    if (local_obstacle_distance >= 0 && 
        local_obstacle_distance <= MIN_DISTANCE) {
        controlMotors(0, 0);
        is_obstacle_detected = true;
        xSemaphoreTake(obstacle_mutex, portMAX_DELAY);
        is_obstacle_detected = false;
    }

    switch (controlState) {

      case ADVANCE:
        // Code to calculate the correction using the PD
        sensor_sum = ir_left_local + ir_middle_local + ir_right_local;

        if (is_line_detected && sensor_sum > 0) {
            error = float(-ir_left_local + ir_right_local) / sensor_sum;

            pid_derivative = (error - last_error) / DT;

            correction = KP * error + KD * pid_derivative;

            last_error = error;
        }

        total_line_estimations++;

        if (is_line_detected) {
          line_detected++;
        }

        abs_error = fabs(error);

        // Factor for reducing speed on curves
        factor = 1.0f - (FACTOR * abs_error * abs_error);

        right_velocity = (INITIAL_VEL_RIGHT * factor) - correction;
        left_velocity = (INITIAL_VEL_LEFT * factor) + correction;

        if (!is_line_detected) {
          searching_counter++;
        } else {
            searching_counter = 0;
        }

        if (searching_counter > SEARCHING_COUNTER_THRESHOLD) {
          controlState = SEARCHING;

          event_init_search = true;

          searching_counter = 0;
          advance_counter = 0;
        } 

        break;

      case SEARCHING:

        // Recovery mechanism: this consists of attempting to return 
        // to the line by turning in the direction opposite 
        // to the one in which the line was lost.
        if (last_error < 0) {

          right_velocity = INITIAL_VEL_RIGHT * TURN_FORWARD_FACTOR;
          left_velocity = INITIAL_VEL_LEFT * TURN_REVERSE_FACTOR;

        } else {

          right_velocity = INITIAL_VEL_RIGHT * TURN_REVERSE_FACTOR;
          left_velocity = INITIAL_VEL_LEFT * TURN_FORWARD_FACTOR;

        }

        if (ir_middle_local >= IR_SENSOR_THRESHOLD) {
          advance_counter++;
        } else {
            advance_counter = 0;
        }

        if (advance_counter > ADVANCE_COUNTER_THRESHOLD) {
          is_line_detected = true;

          event_stop_search = true;

          controlState = ADVANCE;
          advance_counter = 0;
        }

        break;

      default:
        break;

    }

    // Limit speed between -255 and 255
    if (right_velocity > 255) {
      right_velocity = 255;
    }

    if (right_velocity < -255) { 
      right_velocity = -255;
    }

    if (left_velocity > 255) {
       left_velocity = 255;
    }

    if (left_velocity < -255) { 
      left_velocity = -255;
    }

    controlMotors(right_velocity, left_velocity);

    vTaskDelay(pdMS_TO_TICKS(MOTORS_CONTROL_DELAY));
  }

}

void UltrasonicSensor(void *parameter) {

  (void) parameter;

  float duration;

  xSemaphoreGive(obstacle_mutex);

  while (1) {
    digitalWrite(TRIG_PIN, LOW);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    duration = pulseIn(ECHO_PIN, HIGH, 15000UL);

    if (duration == 0) {
      obstacle_distance = -1;

    } else {
       obstacle_distance = (duration * V_SOUND_AIR) / 2.0f;
    }

    if (obstacle_distance != -1 && obstacle_distance >= MIN_DISTANCE) {
      xSemaphoreGive(obstacle_mutex);
    }

    vTaskDelay(pdMS_TO_TICKS(30));

  }

}