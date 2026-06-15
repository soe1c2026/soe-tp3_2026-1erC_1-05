## **TP3 – Actividad 02**

En una primera instancia se le solicitó a la IA Gemini que analice los archivos app.c, app_it:c, task_a.c, task_b.c y freertos.c explicando su funcionamiento detallado.

La respuesta obtenida fue la siguiente:
```
### 1. `app.c` - Configuración Inicial y Creación de Tareas

Este archivo sigue siendo el punto de entrada de la configuración de tu aplicación.

* **Creación de Tareas:** Al igual que antes, utiliza `xTaskCreate` para instanciar dos hilos de ejecución: `Task A` y `Task B`.

* **Prioridades:** Es importante notar que ambas tareas se siguen creando con la **misma prioridad** (`tskIDLE_PRIORITY + 1ul`). Esto significa que, ante los ojos del planificador (scheduler) de FreeRTOS, ambas son igual de importantes. Si ambas estuvieran listas para ejecutarse al mismo tiempo, el RTOS alternaría entre ellas usando un algoritmo llamado _Round-Robin_ o partición de tiempo (Time Slicing).

### 2. `task_a.c` y `task_b.c` - La Gran Diferencia (Tiempos Asimétricos)

Aquí es donde radica el cambio principal en esta versión del código.

* **`task_a.c` (Ejecución Rápida):** \* Observamos que la macro de retardo ha cambiado a `#define TASK_A_DEL_MAX (pdMS_TO_TICKS(250ul))`.

  * Además, el mensaje por consola indica `"==> Task A - Wait: 250mS"`.

  * Esto significa que la Tarea A realiza su trabajo, incrementa su contador `g_task_a_cnt`, imprime su mensaje y luego usa la función de bloqueo (`vTaskDelay`) para "dormir" por **250 milisegundos**.

* **`task_b.c` (Ejecución Lenta):**

  * La Tarea B mantiene la macro `#define TASK_B_DEL_MAX (pdMS_TO_TICKS(2500ul))`.

  * Su mensaje sigue siendo `"==> Task B - Wait: 2500mS"`.

  * La Tarea B "duerme" por **2500 milisegundos (2.5 segundos)**.

**¿Cómo afecta esto al sistema?** En la versión anterior, ambas tareas despertaban al mismo tiempo cada 2.5 segundos. Ahora tenemos un sistema **asimétrico**. Como la Tarea A solo duerme 250ms, despertará, trabajará y volverá a dormir **10 veces** en el mismo lapso de tiempo que le toma a la Tarea B despertar una sola vez. Durante los periodos en los que la Tarea A está bloqueada (durante esos 250ms), si la Tarea B también lo está, la CPU no se desperdicia, sino que se cede a la Tarea Idle.

### 3. `freertos.c` - Funciones Hook (Enganches)

El comportamiento de los ganchos de bajo nivel se mantiene constante:

* **`vApplicationIdleHook`:** Se ejecutará únicamente cuando tanto la Tarea A como la Tarea B estén en estado de Bloqueo (dormidas). Es el momento perfecto para apagar periféricos y ahorrar energía en el STM32. Incrementa `g_task_idle_cnt`.

* **`vApplicationTickHook`:** Se ejecuta cada vez que el temporizador base del RTOS hace un "Tick" (por ejemplo, cada 1 milisegundo). Incrementa `g_app_tick_cnt`.

* **`vApplicationStackOverflowHook`:** El mecanismo de seguridad vitalicio. Si la Tarea A o la Tarea B consumen más RAM de su pila asignada, esta función atrapará el error para evitar un colapso impredecible del microcontrolador.

### 4. `app_it.c` - Interrupciones de la Aplicación

* Contiene la función `app_it_init()` que envuelve la configuración inicial en una sección crítica (deshabilitando temporalmente las interrupciones con la instrucción en ensamblador `__asm("CPSID i")` y luego habilitándolas con `__asm("CPSIE i")`). Esto protege el arranque del sistema.

```
Lo que indica Gemini es correcto, por más que el texto impreso por consola diga que la tarea B espera 250ms, está esperando 2500ms por lo que la tarea A se ejecutará 10 vece santes que se ejecute la tarea B como se puede ver en la siguiente captura de pantalla:
![Funcionamiento base.png](Screnshots\Funcionamiento base.png)

Teniendo este programa como base se decidió implementar el problema clásico de sincronización "Readers-Writers". El mismo consiste en el acceso a un recurso compartido al cual nos referiremos como "sala". A este recurso puede acceder múltiples lectores al mismo tiempo pero el acceso de los escritores es exclusivo; cuando hay un escritor en la sala no puede haber ni un lector ni otro escritor.
Para lograr esta implementación se utilizaron los siguientes recursos:

* **Un molinete** "`h_turnstile_m`", que se implementó como un mutex. La función de este es funcionar como barrera de acceso a la sala. Cuando un escritor quiera acceder al recurso bloquea el molinete y no permite que entren más lectores pero permite que salgan los lectores que ya están en la sala. Una vez que todos los lectores se van, el escritor puede acceder a la sala.
* **Una puerta de entrada** "`h_room_empty_cs`", que se implementó como un contador binario para evitar las restricciones de propiedad de los Mutex en FreeRTOS. Este semáforo indica si hay o no alguien en la sala.
* **Un contador de lectores** "`g_readers_cnt`", como su nombre lo indica permite llevar un conteo de la cantidad delectores presentes en la sala. Esto no es necesario con los escritores porque sólo pueden acceder de a uno al recurso. Cuando este contador llega a 0 se hace un give del semáforo `room_empty_cs` y el primer lector en entrar a la sala hace un take del mismo semáforo.
* **Una restricción de ancho de puerta** "`h_room_access_m`" implementado como un mutex. Este control permite que los lectores entren o salgan de a uno de la sala para evitar que más de uno modifique el contador de lectores en la sala y se haga un take o un give del semáforo `room_empty_cs` cuando no corresponda.

En esta implementación se crearon 3 lectores y 2 escritores para validar que se cumplan las restricciones de acceso a la sala y se imprimió por consola la acción que cada uno realiza y la cantidad de lectores en la sala. Para darle más dinamismo se implementaron retardos distintos entre tareas. Se ejecutó el programa y se obtuvo lo siguiente:
![Readers-writers console.png](Screnshots\Readers-writers console.png)

En esta captura de pantalla se puede observar cómo los escritores esperan a que la sala esté vacía para entrar, acceder de a uno por vez y la liberan al irse. Los lectores pueden acceder de a muchos por vez y cuando un escritor solicita el recuso, no acceder más lectores para pemitirle entrar a la sala y que no sufra inanición.







