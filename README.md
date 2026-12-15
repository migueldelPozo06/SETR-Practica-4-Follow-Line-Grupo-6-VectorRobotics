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


Mensajes entre controladores y su significado:
  * Lo que envía ESP32 y espera el arduino:
    * {R} Ready: el ESP32 tiene WiFi y MQTT 
    
  * Lo que envía el Arduino y espera el ESP32
    * {S}	Start: empieza la vuelta	Corresponde a START_LAP	
    * {L}	Lost: línea perdida	- Corresponde a LINE_LOST	
    * {I}	Init: empieza la búsqueda de línea	- Corresponde a INIT_LINE_SEARCH	
    * {T}	Termina la búsqueda (stop)	- Corresponde a STOP_LINE_SEARCH	
    * {F}	Found: línea encontrada  - Corresponde a LINE_FOUND	
    * {O:8}	Obstacle: obstáculo a 8 cm	- Corresponde a OBSTACLE_DETECTED	
    * {V:72.10}	Visible: línea vista el 72,10 % de las lecturas	- Corresponde a VISIBLE_LINE	
    * {E}	End: fin de la vuelta - Corresponde a	END_LAP	

## 1. Introducción
## 2. Descripción del hardware utilizado
## 3. Desarrollo del controlador de motores (Arduino)
## 4. Desarrollo de la comunicación IoT (ESP32)
## 5. Comunicación del los microcontroladores
## 6. Pruebas y resultados finales
## 7. Problemas y dificultades
## 8. Conclusiones
## 9. Bibliografía y referencias
[Enunciado de la practica](https://gitlab.eif.urjc.es/roberto.calvo/setr/-/wikis/P4FollowLine)  
[Pagina de arduino]()   
[Github de freeRtos]()  
[Github de mqtt adafruit]()  
