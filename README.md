# SETR-Practica-4-Follow-Line-Grupo-6-VectorRobotics  

Control robot (arduino):  
* Tarea 1: infrarrojo; prioridad: 4; sensor.hpp /.cpp  
* Tarea 2: Ultrasonido;  prioridad: 3; sensor.hpp /.cpp  
* Tarea 3: Led;  prioridad: 0; actuator.hpp /.cpp  
* Tarea 4: Motores;  prioridad: 2; actuator.hpp /.cpp  
* Tarea 5: Comunicación;  prioridad: 1; comunication.hpp / .cpp  

Comunicación (esp32):  
* Tarea 1: Comunicación con alta prioridad;  prioridad: 1 ; MQTTComunications.hpp / .cpp  
  Mensajes que gestiona esta tarea:
    * START_LAP
    * END_LAP
    * OBSTACLE_DETECTED
    * LINE_LOST
    * LINE_FOUND
  
* Tarea 2: Comunicación con baja prioridad;  prioridad: 0; MQTTComunications.hpp / .cpp  
  Mensajes que gestiona esta tarea:
    * PING
    * VISIBLE_LINE
    * INIT_LINE_SEARCH
    * STOP_LINE_SEARCH

* Tarea 3: Comunicacion serial; prioridad: 2; SerialComunication.hpp / .cpp
