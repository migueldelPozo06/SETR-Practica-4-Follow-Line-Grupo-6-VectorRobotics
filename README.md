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
  Esta práctica consiste en un robot sigue líneas con comunicaciones IoT, formado por un Arduino UNO (que se encarga del movimiento del robot y de marcar el estado del robot) y un ESP32-CAM (encargado en ver los estados y comunicarlos). El Arduino ejecuta las tareas de sensores y motores y, cuando ocurre un evento (inicio de vuelta, línea perdida, obstáculo...), se lo envía al ESP32 por el puerto serie. El ESP32 lo convierte en un mensaje JSON y lo publica por MQTT en el servidor de la asignatura.
  
## 2. Desarrollo del controlador de motores (Arduino)


## 3. Desarrollo de la comunicación IoT (ESP32)
  ### Librerías
  En esta parte del código utilizamos solamente 3 librerías:
    * Wifi.h: que se usa para crear las conexiones a internet o siendo, mas especificos a nuestro caso, a eduroam 
    * Adafruit_MQTT.h y Adafruit_MQTT_Client.h: que son las librerias que nos permiten crear el cliente de MQTT y publicacar los mensajes
  Tecnicamente tambien usamos la libreria de FreeRTOS, pero como esta ya viene implementada en ESP32, no es necesaria introducirla

  ### Tareas
  En esta parte del código encontramos 3 tareas: 
    * taskSerial, con prioridad 2: Que se encarga de la comunicación entre el Arduino y el ESP32, recibiendo los emnsajes para saber que publicar y comunicandole al arduino con cuando esta el sistema conectado al wifi y a MQTT
    * tasMQTTHigh, con prioridad 1: Que se encarga de publicar los mensajes mas importanes: START_LAP, LINE_LOST, LINE_FOUND, OBSTACLE_DETECTED y END_LAP
    * taskMQTTLow, con prioridad 0: Que se encarga de publicar los mensajes menos importantes: PING, VISIBLE_LINE, INIT_LINE_SEARCH y STOP_LINE_SEARCH

  Otra informacion importante acerca de las tareas incluye que la taskSerial tiene la prioridad mas alta debido a la importacion de no perder tramas del Arduino, y que cada tarea MQTT tiene su propio cliente y publicador para no compartir la conexion red y evitar problemas de sobreexplotar dicha red

  ### Comunicación entre tareas
  Las tareas se comunican a traves de variables globales volatile. La tarea serie, al recibir una trama del Arduino, activa un aviso, y la tareas MQTT correspondiente lo ve, lo desactiva y publica el mensaje

  ### Mensajes MQTT
  Los mensajes publicados se envian con el formato JSON, pero se construyen con sprintf sobre un texto de 150 caracteres, sin hacer uso de la librería JSON

  ### Conexión y reeconexión a internet
  Cuando el sistema se encuentra fuera de la vuelta, cada tarea MQTT comprueba su conexión y la recupera en caso de haberla perdido. Y durante la vuelta, si un envía da error, se reconecta a la red y lo vuelve a intentar. Además, la conexión al Wifi requiere de un documento secrets.h que contenga a traves de defines: el usuario visible (EAP_IDENTITY), el usuario de la cuenta de eduroam (EAP_USERNAME) y la contraseña de dicha cuenta (EAP_PASSWORD) con el fin de funcionar. Este archivo no se añadido por temas de seguridad
  
## 4. Comunicación del los microcontroladores
  Los microcontroladores se comunican entre ellos a través del uso de UART, debido a como recibimos el coche ya prediseñado se opto por este método ya que las conexiones del coche no permitían hacer uso del método SPI, y los otros métodos eran mas complicados de lo necesario para la práctica.

  ### Conexión entre maquinas
  El Arduino y el ESP32 se comunicaban entre ellos a través de una segunda terminal, en donde se enviaban tramas para comunicar en que estado se encuentra el coche

  ### Formato de las tramas y protocolo
  Las tramas se encuentran dentro de {} y envían una letra que indica el mensaje que se debe publicar y, en caso de necesitarlos, un numero después de un (:) para indicar el valor del dato necesario en dicho mensaje.
    * El ESP32 envía al Arduino:
      * {R} Ready: el ESP32 tiene WiFi y MQTT 
    Este mensaje se enva para que el robot sepa cuando esta conectado a internet y puede publicar, ya que hasta que no se puedan realizar estas dos acciones el coche no puede comenzar la vuelta
    * El Arduino envía al ESP32: 
      * {S}	Start: empieza la vuelta, corresponde a START_LAP	
      * {L}	Lost: línea perdida, corresponde a LINE_LOST	
      * {I}	Init: empieza la búsqueda de línea, corresponde a INIT_LINE_SEARCH	
      * {T}	Stop: Termina la búsqueda, corresponde a STOP_LINE_SEARCH	
      * {F}	Found: línea encontrada, corresponde a LINE_FOUND	
      * {O:N}	Obstacle: obstáculo a N cm, corresponde a OBSTACLE_DETECTED	
      * {V:M}	Visible: línea vista el M % de las lecturas, corresponde a VISIBLE_LINE	
      * {E}	End: fin de la vuelta, corresponde a END_LAP	

## 5. Pruebas y resultados finales


## 6. Problemas y dificultades


## 7. Conclusiones
  Como conclusión, podríamos decir que este trabajo, además de ser divertido por haber podido usar un robot real a diferencia de varias asignaturas vistas hasta la fecha, ha sido una muestra de lo que nos espera en el futuro, en donde tendremos que trabajar en equipo, juntar y adaptar el código de las partes implicadas y remodelarlo para que se ajuste acorde a la tarea que estabas buscando satisfacer.
  
## 8. Bibliografía y referencias
[Enunciado de la practica](https://gitlab.eif.urjc.es/roberto.calvo/setr/-/wikis/P4FollowLine)  
[Pagina de arduino]()   
[Github de freeRtos]()  
[Github de mqtt adafruit]()  
