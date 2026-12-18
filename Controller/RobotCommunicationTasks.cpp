#include "RobotCommunicationTasks.hpp"

void sendSerialMessage(const char* msg, bool keys = true) {
  if (keys) {
    Serial.print("{");
  }
  
  Serial.print(msg);

  if (keys) {
    Serial.print("}");
  }
} 

String receiveSerialMessage() {
    static String msg = "";
    static bool reading = false;
    char c;

    while (Serial.available() > 0) {
        c = Serial.read();

        if (c == '{') {
            msg = "";
            reading = true;
        }
        else if (c == '}' && reading) {
            reading = false;
            return msg;
        }
        else if (reading) {
            msg += c;
        }
    }

    return "";
}

void SerialCommunication(void *parameter) {
    
    (void) parameter;

    bool is_esp_connected = false;
    CommunicationStates communicationState = WAIT;
    CommunicationStates lastCommunicationState = WAIT;
    float percentage = 0.0f;
    bool obstacle_sent = false;
    bool is_start_send = false;
    char buffer[12];
    bool local_event_line_lost, local_event_init_search, local_event_stop_search, local_event_line_found;
    bool end_sent = false;

    while (1) {

      if (!is_esp_connected) {
        if (receiveSerialMessage() == "R") {
          is_esp_connected = true;
          xSemaphoreGive(mutex_init);
        } else {
          vTaskDelay(pdMS_TO_TICKS(10));
          continue;
        }
      } 

      local_event_line_lost = event_line_lost;
      local_event_init_search = event_init_search;
      local_event_stop_search = event_stop_search;
      local_event_line_found = event_line_found;

      if (obstacle_distance <= 0 || obstacle_distance >= MIN_DISTANCE) {
          obstacle_sent = false;
      }

      if (!is_start_send) {
        communicationState = START;
        is_start_send = true;

      } else if (communicationState == END && end_sent) {
        communicationState = VISIBLE;

      } else if (is_obstacle_detected && !obstacle_sent) {
        communicationState = OBSTACLE;
        is_obstacle_detected = false;

      } else if (local_event_init_search) {
        communicationState = LOST;
        event_init_search = false;

      } else if (local_event_stop_search) {
        communicationState = FOUND;
        event_stop_search = false;

      }

      if ((communicationState != lastCommunicationState && communicationState != WAIT) ||
          communicationState == END ||
          communicationState == VISIBLE) {
        switch (communicationState) {
          case START:
            sendSerialMessage("S");
            break;
          case LOST:
            sendSerialMessage("L");
            sendSerialMessage("I");
            break;
          case FOUND:
            sendSerialMessage("T");
            sendSerialMessage("F");
            break;
          case OBSTACLE:

            snprintf(buffer, sizeof(buffer), "O:%d",
                    (int)obstacle_distance);

            sendSerialMessage(buffer);

            obstacle_sent = true;
            communicationState = END;
            break;

          case VISIBLE:
            percentage = 0.0f;

            if (total_line_estimations > 0) {
              percentage = (float)line_detected * 100.0f /
                          (float)total_line_estimations;
            }

            snprintf(buffer, sizeof(buffer), "V:%d",
                    (int)percentage);

            sendSerialMessage(buffer);
            line_detected = 0;
            total_line_estimations = 0;
            communicationState = WAIT;
            break;
          case END:
              if (!end_sent) {
                  sendSerialMessage("E");
                  end_sent = true;
              }
              communicationState = END;
            break;
          default:
            break;
        }

        lastCommunicationState = communicationState;
      }

    vTaskDelay(pdMS_TO_TICKS(100));
  }

}