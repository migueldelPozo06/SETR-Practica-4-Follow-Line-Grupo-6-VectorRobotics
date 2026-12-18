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
  Esta práctica consiste en desarrollar un robot sigue líneas con comunicaciones IoT, formado por un Arduino UNO (que se encarga del movimiento del robot y de marcar el estado del robot) y un ESP32-CAM (encargado de recibir los estados y comunicarlos). El Arduino ejecuta las tareas de sensores y motores y, cuando ocurre un evento (inicio de vuelta, línea perdida, obstáculo...), se lo envía al ESP32 por el puerto serie. El ESP32 lo convierte en un mensaje JSON y lo publica por MQTT en el servidor de la asignatura.
  
## 2. Desarrollo del controlador de motores (Arduino)
  ### Librerías
  En esta parte del programa se utilizan las siguientes librerías:
  **FreeRtos**, librería necesaria para poder utilizar un sistema operativo de tiempo real.
  **FastLed**, librería utilizada para poder controlar el led incluido en el robot.

  ### Tareas
  En esta parte del programa encontramos las siguientes tareas:
  **UltrasonicSensor**: esta tarea calcula la distancia que hay entre el robot y un obstáculo frontal, en este caso sirve para saber si se ha terminado una vuelta al circuito.
  **LedControl**: esta tarea sirve para controlar el color del led, es la tarea con menos prioridad, ya que el led es solo para depurar y saber si el robot ha perdido la linea, también se envían mensajes para notificar cuando se ha perdido y encontrado la linea.
  **MotorsControl**: esta tarea se encarga de leer la lectura del sensor infrarrojos y utilizando un controlador PD (Proporcional-derivativo) se controla el movimiento y en caso de perdida de la linea la recuperación de la linea. En este caso se ha utilizado un PD porque la parte integral hace que el coche no corrija el movimiento pasado un rato y con un PD se ha conseguido un movimiento bastante suave y que no pierde la linea en la mayoría de casos.
  **SerialCommunication**: esta tarea se encarga de leer el estado de las tareas mencionadas y envía según el caso una trama por serial al esp32 para que este microcontrolador pueda enviar el mensaje correspondiente al servidor, los mensajes enviados están definidos en el apartado 4.

  ### Comunicación entre tareas
Las tareas se comunican utilizando variables globales compartidas definidas como volatile para evitar que el compilador aplique optimizaciones y pueda haber problemas al compartir valores entre tareas, aunque definir las variables como volatile no garantizan sincronización.

  ### Controlador
Como se ha mencionado antes en este caso se ha utilizado un controlador PD (Proporcional-derivativo), que recibe los valores normalizados de la lectura del infrarrojo, siguiendo la siguiente formula:   
error = -(valor_sensor_izquierdo + valor_sensor_derecho) / (valor_sensor_izquierdo + valor_sensor_central + valor_sensor_derecho).
```c++
sensor_sum = ir_left_local + ir_middle_local + ir_right_local;
error = float(-ir_left_local + ir_right_local) / sensor_sum;
```
Utilizando este valor ahora se calcula el valor de la corrección:
```c++
pid_derivative = (error - last_error) / DT;
correction = KP * error + KD * pid_derivative;
last_error = error; // Error de la iteración anterior
```
Y luego aplicamos la corrección calculada de la siguiente manera, ademas de la corrección, también se aplica un factor que depende del error y que ayuda al robot a girar correctamente ya que reduce la velocidad a medida que el error aumenta:
```c++
abs_error = fabs(error);

factor = 1.0f - (FACTOR * abs_error * abs_error);

right_velocity = (INITIAL_VEL_RIGHT * factor) - correction;
left_velocity = (INITIAL_VEL_LEFT * factor) + correction;
```

Ademas, como se permite la perdida de la linea también se ha implementado este código que se activa cuando se pierde la linea durante ciertas iteraciones definidas en una constante:
```c++
if (last_error < 0) {

  right_velocity = INITIAL_VEL_RIGHT * TURN_FORWARD_FACTOR;
  left_velocity = INITIAL_VEL_LEFT * TURN_REVERSE_FACTOR;

} else {

  right_velocity = INITIAL_VEL_RIGHT * TURN_REVERSE_FACTOR;
  left_velocity = INITIAL_VEL_LEFT * TURN_FORWARD_FACTOR;

}
```

## 3. Desarrollo de la comunicación IoT (ESP32)
  ### Librerías
  En esta parte del código utilizamos solamente 3 librerías:
  * **WiFi.h**: que se usa para crear las conexiones a internet o siendo, mas específicos a nuestro caso, a eduroam.
  * **Adafruit_MQTT.h** y **Adafruit_MQTT_Client.h**: que son las librerías que nos permiten crear el cliente de MQTT y publicar los mensajes.
  * **FreeRtos**: librería necesaria para poder utilizar un sistema operativo de tiempo real, en el caso del esp32 ya viene instalado, por lo que no se necesita añadir librerías externas.

  ### Tareas
  En esta parte del código encontramos tres tareas: 
  * **taskSerial**, con prioridad 2: Que se encarga de la comunicación entre el Arduino y el ESP32, recibiendo los mensajes para saber que publicar y comunicándole al arduino cuando esta el sistema conectado al wifi y a MQTT.  
  * **taskMQTTHigh**, con prioridad 1: Que se encarga de publicar los mensajes mas importantes: START_LAP, LINE_LOST, LINE_FOUND, OBSTACLE_DETECTED y END_LAP.  
  * **taskMQTTLow**, con prioridad 0: Que se encarga de publicar los mensajes menos importantes: PING, VISIBLE_LINE, INIT_LINE_SEARCH y STOP_LINE_SEARCH.  

  Otra información importante acerca de las tareas incluye que la taskSerial tiene la prioridad mas alta debido a la importancia de no perder tramas del Arduino, y que cada tarea MQTT tiene su propio cliente y publicador lo que permite tener dos clientes independientes de MQTT, evitando tener un mismo objeto de comunicación MQTT.

  ### Comunicación entre tareas
  
  Las tareas se comunican utilizando variables globales compartidas definidas como volatile para evitar que el compilador aplique optimizaciones y pueda haber problemas al compartir valores entre tareas, aunque definir las variables como volatile no garantizan sincronización. La tarea **serial** al recibir una trama desde el Arduino, activa un aviso y al tarea MQTT correspondiente lo detecta, desactiva el aviso y publica un mensaje a través de MQTT.

  ### Mensajes MQTT
  Los mensajes publicados se envían con el formato JSON, pero se construyen con la función sprintf, utilizando un buffer de 150 caracteres, sin hacer uso de una librería para JSON.

  ### Conexión y reconexión a internet
  Cuando el sistema se encuentra fuera de una vuelta, cada tarea MQTT comprueba su conexión y la recupera en caso de haberla perdido. Y durante la vuelta, si se produce un error al enviar un paquete, se reconecta a la red y intenta reconectarse antes de enviar el mensaje. Además, la conexión al Wifi requiere de un documento secrets.h que contenga a través de defines: el usuario visible (EAP_IDENTITY), el usuario de la cuenta de eduroam (EAP_USERNAME) y la contraseña de dicha cuenta (EAP_PASSWORD) con el fin de funcionar. Este archivo no se añadido por temas de seguridad
  
## 4. Comunicación de los microcontroladores
  Los microcontroladores se comunican entre ellos a través del uso de UART, debido a como recibimos el coche ya prediseñado se opto por este método ya que las conexiones del coche no permitían hacer uso del protocolo SPI, y los otros métodos eran mas complicados de lo necesario para la práctica.

  ### Conexión entre maquinas
  El Arduino y el ESP32 se comunicaban entre ellos a través del puerto serie (segundo puerto seria para el esp32 ya que en esp32 se disponen de dos puertos serial y el primero se ha usado para depuración), por el que se enviaban tramas para comunicar en que estado se encuentra el coche.

  ### Formato de las tramas y protocolo
  Las tramas se encuentran dentro de {} (que sirven para delimitar los mensajes) y envían una letra que indica el mensaje que se debe publicar y, en caso de necesitarlos, un numero después de un (:) para indicar el valor del dato necesario en dicho mensaje.
* El ESP32 envía al Arduino:
  * {R} Ready: el ESP32 tiene WiFi y MQTT 
Este mensaje se envía para que el robot sepa cuando esta conectado a internet y puede publicar, ya que hasta que no se puedan realizar estas dos acciones el coche no puede comenzar la vuelta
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
Las pruebas realizadas para probar el controlador y la comunicación del robot se ha realizado en el siguiente circuito:
<img width="4096" height="3072" alt="Circuito_practica_4" src="https://github.com/user-attachments/assets/01b2e158-7f8e-4cdb-bd92-2b2cfacea057" />

Se han conseguido el siguiente resultado después de ajustar el PD, esta versión no se sale de la linea y recorre el circuito en unos 10,5 segundos aproximadamente:

https://github.com/user-attachments/assets/43e49d17-0f30-4679-a48b-937b57dd9793



## 6. Problemas y dificultades
En la practica se han encontrado varios problemas:

1. Un problema que fue difícil de solucionar fue ajustar los tamaños de las pilas de las tareas de FreeRtos en el arduino, al estar la memoria tan limitada si no se gestionan bien los tamaños, el coche no funciona o tiene comportamientos inesperados, para solucionarlo se han ido ejecutando las tareas una a una hasta encontrar el tamaño de pila mínimo para que funcione correctamente.

2. El problema que mas se ha tardado en arreglar es ajustar el PD, para arreglarlo se ha ido ajustando la velocidad y las constantes, primero se ha utilizado solo la parte proporcional y luego la parte derivativa, consiguiendo bajar el tiempo de unos 25 segundos a 10,5 segundos aproximadamente.

3. Otro problema ha sido gestionar el paso de mensajes entre el Arduino y el Esp32, para evitar que los mensajes se envíen repetidamente, se obtiene el estado actual y si el estado siguiente a enviar es igual se ignora.

4. Otro problema surgió cuando el robot terminaba la linea y las distancias eran erróneas, para solucionarlo se ha cambiado el lugar donde el obstáculo se detecta, antes se detectaba en la parte de comunicación y ahora se detecta antes de parar los motores en la parte de control y la comunicación solo envía los datos al servidor.

## 7. Conclusiones
  Como conclusión, en este trabajo se ha desarrollado un programa para controlar y comunicar un robot sigue lineas y gestionar sus comunicaciones, para el cual se ha usado un sistema operativo en tiempo real (FreeRtos) y un protocolo de comunicación (MQTT). Según los resultados obtenidos, se observa que el coche sigue bastante bien la linea y todos los problemas que se han tenido han podido ser resueltos.
  
## 8. Bibliografía y referencias
[Enunciado de la practica](https://gitlab.eif.urjc.es/roberto.calvo/setr/-/wikis/P4FollowLine)  
[Pagina de arduino](https://www.arduino.cc/)   
[Github de freeRtos](https://github.com/feilipu/Arduino_FreeRTOS_Library)  
[Github de mqtt adafruit](https://github.com/adafruit/Adafruit_MQTT_Library)
[Github libreria FastLed](https://github.com/FastLED/FastLED)
