## **TP3 – Actividad 03**

En una primera instancia se le solicitó a la IA Gemini que analice los archivos app.c , app_it.c , task_enrtry_a.c , task_exit_a.c , task_test.c y freertos.c explicando su funcionamiento detallado.

La respuesta obtenida fue la siguiente:
```
## 1. `app.c` (Inicialización y Creación de Tareas)

Este archivo funciona como el orquestador principal del firmware antes de que arranque el planificador (_scheduler_) de FreeRTOS.

* **Variables de control (`g_app_cnt`, etc.):** Define contadores globales para medir ticks, tareas ejecutadas, tiempo de inactividad (_idle_) y desbordamientos de pila (_stack overflow_).

* **Función `app_init()`:**

  * Inicializa los contadores globales en 0.

  * Muestra mensajes de diagnóstico por consola indicando que se trata de un sistema "RTOS - Event-Triggered Systems (ETS)" para un "Vehicular crossing".

  * **Creación de Tareas:** Llama de manera consecutiva a `xTaskCreate` para instanciar 5 hilos de ejecución con prioridades específicas utilizando la constante `tskIDLE_PRIORITY` como base:

    1. `task_entry_a` (Prioridad: Base + 3) $\rightarrow$ Alta prioridad.

    2. `task_exit_a` (Prioridad: Base + 2) $\rightarrow$ Mediana prioridad.

    3. `task_entry_b` (Prioridad: Base + 3) $\rightarrow$ Alta prioridad.

    4. `task_exit_b` (Prioridad: Base + 2) $\rightarrow$ Mediana prioridad.

    5. `task_test` (Prioridad: Base + 1) $\rightarrow$ Baja prioridad inicial.

  * Verifica mediante `configASSERT` que todas las tareas se hayan creado correctamente (que no se hayan quedado sin memoria RAM).

  * Inicializa las interrupciones de la aplicación (`app_it_init()`) y un contador de ciclos de hardware (`cycle_counter_init()`).

## 2. `app_it.c` (Manejo de Interrupciones)

Este módulo está destinado a gestionar las interrupciones de hardware (_Hardware Interrupts_) mediante la capa HAL de STM32.

* **Función `app_it_init()`:** Configura las interrupciones. Utiliza instrucciones en lenguaje ensamblador para deshabilitar (`CPSID i`) y volver a habilitar (`CPSIE i`) las interrupciones globales de manera crítica mientras se realiza el setup.

* **Función `HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)`:** Es la función _Callback_ estándar de STM32 que se ejecuta cuando ocurre una interrupción externa en un pin GPIO (por ejemplo, al presionar un botón físico).

  * Tiene un bloque condicional que detecta si el pin que originó la interrupción es `BTN_A_PIN` (el botón A). Actualmente, el bloque está vacío (`/* Work to be done. */`), listo para que agregues código que interactúe con el RTOS (como liberar un semáforo o enviar una notificación desde la ISR).

## 3. `task_entry_a.c` y `task_exit_a.c` (Tareas de Entrada y Salida)

Ambos archivos tienen una estructura gemela y simplificada que representa el comportamiento (en este momento, de prueba) de los sensores o actuadores del cruce vehicular.

* **Estructura en bucle infinito (`for(;;)`):** Como es norma en FreeRTOS, las tareas no terminan, sino que se ejecutan cíclicamente.

* **Incremento de contadores:** Cada vez que la tarea despierta, incrementa su contador global de ejecuciones (`g_task_entry_a_cnt++` o `g_task_exit_a_cnt++`).

* **Bloqueo temporal:** Invocan a la función `vTaskDelay(TASK_ENTRY_A_DEL_MAX)` (donde el máximo está definido como `pdMS_TO_TICKS(2500ul)`). Esto significa que la tarea imprime un mensaje en el log de diagnóstico y **se bloquea por 2500 milisegundos (2.5 segundos)**, cediendo todo el tiempo de CPU a otras tareas listas antes de volver a despertar.

## 4. `freertos.c` (Funciones Gancho / Hook Functions)

Este archivo define funciones especiales de FreeRTOS llamadas _Hooks_ o _Callbacks del Sistema_, las cuales se ejecutan automáticamente cuando ocurren eventos específicos en el núcleo del sistema operativo.

* **`vApplicationIdleHook(void)`:** Se ejecuta repetidamente cada vez que la CPU no tiene ninguna tarea de usuario que procesar (la tarea _Idle_ toma el control). Aquí se incrementa `g_task_idle_cnt`. Es el lugar ideal en sistemas embebidos para poner al microcontrolador STM32 en modo de bajo consumo (_Low Power State_). **Regla estricta:** No debe contener funciones que bloqueen.

* **`vApplicationTickHook(void)`:** Se ejecuta de forma ultra corta dentro de la Interrupción del Tick del sistema (ISR del _Systick_). Incrementa `g_app_tick_cnt` en cada milisegundo (o la tasa configurada).

* **`vApplicationStackOverflowHook(...)`:** Es una función de seguridad fundamental en entornos embebidos. Si el stack (pila de memoria) de alguna tarea se desborda e invade memoria ajena, FreeRTOS lo detecta y salta aquí. El código ejecuta `taskENTER_CRITICAL(); configASSERT( 0 );`, lo que **congela por completo la ejecución del microcontrolador** para que el desarrollador pueda conectar un depurador y ver qué tarea falló por falta de memoria asignada.

## 5. Configuración de Escenarios (`E_TASK_TEST_X`)

En la parte superior del archivo se define una macro llamada `E_TASK_TEST_X` (que actualmente está seteada en `1`). Dependiendo del número que le asignes (del 0 al 5), el compilador activará un arreglo de eventos diferente (`e_task_test_array[]`):

* **Si es 1:** Simula que llega un auto al ingreso A (`Entry_A`) y luego sale (`Exit_A`).

* **Si es 2:** Simula dos ingresos seguidos y luego dos salidas.

* **Si es 3, 4 o 5:** Simula ráfagas de ingresos sucesivos seguidos por sus respectivas salidas (ideal para probar colas o contadores de vehículos).

* **Si es 0:** Simula un escenario de error.

## Orquestación y Truco de Prioridades 🎹

Cuando el planificador arranca, `task_test` inicia con **prioridad 1** (la más baja, justo por encima de Idle). Sin embargo, apenas toma el control de la CPU, se auto-eleva la prioridad a **3** (o más, dependiendo del cálculo) para quedar por encima de las tareas que va a testear. Al convertirse en la tarea "más importante", se asegura de tomar el control del procesador inmediatamente cuando sea necesario para disparar los eventos sin retrasos.

## El Bucle de Ejecución (`for(;;)`)

La tarea entra en un bucle infinito donde recorre secuencialmente el arreglo de eventos que elegiste en la macro:

1. **Incrementa un contador global:** `g_task_test_cnt++` (para saber cuántas pruebas van).

2. **Imprime diagnósticos:** Muestra por consola qué índice del arreglo está evaluando.

3. **Evaluación (`switch-case`):** Analiza el evento actual (`Entry_A`, `Exit_A`, `Error`, etc.). En el código actual, los bloques `case` están vacíos; están estructurados para que allí agregues las funciones que envían señales reales (como colas de mensajes `xQueueSend` o semáforos `xSemaphoreGive`) hacia las tareas de entrada y salida.

4. **Temporización Estricta (`vTaskDelayUntil`):** Al final de cada evento, la tarea ejecuta:

   vTaskDelayUntil(&last_wake_time, TASK_TEST_TICK_DEL_MAX);

   Donde `TASK_TEST_TICK_DEL_MAX` equivale a **5000 milisegundos (5 segundos)**. A diferencia de un `vTaskDelay` común, `vTaskDelayUntil` garantiza una **ejecución periódica exacta**. La tarea se bloqueará y dejará que las demás tareas procesen el evento durante 5 segundos antes de lanzar el siguiente estímulo.

```
Se considera que el análisis es correcto. Se ejecutó el código y lo obtenido es consistente con lo que indica Gemini.
Luego se buscó modificar la implementación de forma tal que se simule un cruce vial con dos entradas y dos salidas. Para esto se utilizaron semáforos y mutexes como sincronización. Se consideraron los siguientes recursos:
* `sem_entry_a` y `sem_entry_b`: dos semáforos que se sincronizaban con la tarea `task_test.c` para indicar cuándo llega un vehículo al cruce.
* `sem_exit_a` y `sem_exit_b`: análogamente a los dos semáforos anteriores, estos dos sincrinizan las salidas a y b con el `task_test.c` para indicar cuándo un vehículo solicita asalir del cruce.
* `h_mutex_counter`: sincroniza el acceso al recurso compartido `g_task_cnt`, que cuenta la cantidad de vehíclos en el cruce.

Se modificó la implementación de `task_test.c` de forma tal que realice más interacciones entre las distintas entradas y salidas. Se ejecutó el código y se obtuvo por consola lo siguiente:
![Vehicular-Crossing console.png](Screenshots\Vehicular-Crossing console.png)
Como se observa, el comportamiento del programa es el esperado.

