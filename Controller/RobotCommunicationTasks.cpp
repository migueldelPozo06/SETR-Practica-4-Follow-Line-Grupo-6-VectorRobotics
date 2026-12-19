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
    bool last_obstacle_detected = false;
    bool is_start_send = false, is_end_send = false;
    char buffer[12];
    bool local_event_init_search, local_event_stop_search;

    while (1) {
      
      // Code block to determine whether the ESP32 has connected to the server
      if (!is_esp_connected) {
        if (receiveSerialMessage() == "R") {
          is_esp_connected = true;
          xSemaphoreGive(mutex_init);
        } else {
          vTaskDelay(pdMS_TO_TICKS(10));
          continue;
        }
      } 

      local_event_init_search = event_init_search;
      local_event_stop_search = event_stop_search;

      // Code that selects the state for sending a message
      if (!is_start_send) {
        communicationState = START;
        is_start_send = true;

      } else if (communicationState == END) {
        communicationState = END;

      } else if (communicationState == VISIBLE) {
        communicationState = VISIBLE;

      } else if (is_obstacle_detected && !last_obstacle_detected) {
        communicationState = OBSTACLE;

      } else if (local_event_init_search) {
        communicationState = LOST;
        event_init_search = false;

      } else if (local_event_stop_search) {
        communicationState = FOUND;
        event_stop_search = false;

      }

      if ((communicationState != lastCommunicationState && 
          communicationState != WAIT) ||
          communicationState == END ||
          communicationState == VISIBLE) {
        switch (communicationState) {
          // State that sends START when beginning the lap
          case START:
            sendSerialMessage("S");
            break;
          // State that sends LOST and INIT upon losing the line 
          // and beginning to search for it
          case LOST:
            sendSerialMessage("L");
            sendSerialMessage("I");
            break;
          // State that sends STOP and FOUND 
          // when stopping the search and finding the line
          case FOUND:
            sendSerialMessage("T");
            sendSerialMessage("F");
            break;
          // State that sends OBSTACLE upon detecting an obstacle
          case OBSTACLE:

            snprintf(buffer, sizeof(buffer), "O:%d",
                    (int)obstacle_distance);

            sendSerialMessage(buffer);
            communicationState = END;
            break;
          // Status sent (visible) upon detecting an obstacle, 
          // including the percentage of times the line has been lost.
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
          // State that sends END upon completing the first round
          case END:
            if (!is_end_send) {
              sendSerialMessage("E");
              is_end_send = true;
            }
            
            communicationState = VISIBLE;
            break;
          default:
            break;
        }
        // Update the last communication state to detect state changes
        lastCommunicationState = communicationState;
      }
    // Update the previous state of the obstacle sensor
    last_obstacle_detected = is_obstacle_detected;

    vTaskDelay(pdMS_TO_TICKS(100));
  }

}