## **TP3 – Actividad 04**

En una primera instancia se le solicitó a la IA Gemini que analice los archivos app.c , app_it.c , task_gate_a.c , task_gate_b.c , task_gate_c.c , task_gate_d.c,  task_test.c y freertos.c explicando su funcionamiento detallado.

La respuesta obtenida fue la siguiente:
```
### 1. `app.c` (Inicialización y Ciclo de Vida de Tareas)

Este archivo es el encargado de preparar la escena antes de arrancar el sistema operativo en tiempo real.

* **Declaración de Contadores:** Configura variables globales (`g_app_cnt`, `g_tasks_cnt`, etc.) para llevar registros numéricos de la ejecución general y verificar estadísticas.

* **Función `app_init()`:**

  * Setea los contadores del sistema en cero e imprime un encabezado que describe que la aplicación se trata de un sistema de compuertas/barreras múltiples administradas por eventos.

  * **Creación de Tareas:** Llama de manera sucesiva a la función `xTaskCreate()` para instanciar cinco hilos de ejecución en memoria (las 4 compuertas y la tarea de test).

  * **Estrategia de Prioridades:** Todas las compuertas (`Gate A` a `Gate D`) nacen con una prioridad baja e idéntica (`tskIDLE_PRIORITY + 1ul`), lo que significa que el planificador (_scheduler_) les otorgará tiempo de CPU de forma equitativa (esquema _Round-Robin_). La tarea `task_test` también comparte inicialmente esta prioridad base.

  * **Seguridad:** Utiliza `configASSERT` para asegurar que el microcontrolador cuente con suficiente memoria RAM (_Heap_) para alojar el _Stack_ de cada una de las tareas creadas. Al finalizar, inicializa los periféricos/interrupciones de hardware con `app_it_init()`.

### 2. `app_it.c` (Capa de Interrupciones por Hardware)

Es el archivo que vincula los eventos físicos exteriores con el entorno embebido mediante la capa HAL de STM32.

* **Aislamiento Crítico:** La función `app_it_init()` incluye instrucciones en lenguaje ensamblador (`CPSID i` y `CPSIE i`). Este es un patrón de diseño clásico para deshabilitar temporalmente todas las interrupciones del microcontrolador mientras se realiza un setup delicado, asegurando que ninguna señal de hardware interrumpa una configuración inicial crítica.

* **Callback de Interrupción Externa:** Define `HAL_GPIO_EXTI_Callback()`. Esta función es ejecutada automáticamente por el procesador (fuera del flujo normal del RTOS) cuando se genera un flanco de tensión en un pin GPIO asignado a un botón físico (ej. `BTN_A_PIN`). Actualmente, cuenta con la estructura condicional vacía, reservada para colocar notificaciones rápidas hacia el sistema de compuertas (como `xSemaphoreGiveFromISR`).

### 3. Las Tareas de Compuertas (`task_gate_a.c`, `task_gate_b.c`, `task_gate_c.c`, `task_gate_d.c`)

Estas cuatro tareas poseen estructuras idénticas (_gemelas_), representando cada una el ciclo de control de una barrera o portón independiente.

* **Comportamiento Cíclico Interno:** Cada tarea se inicializa, registra su nombre por el puerto serie y entra en su bucle infinito reglamentario (`for(;;)`).

* **Simulación de Carga:** En su estado de plantilla actual, cada compuerta simula estar realizando un proceso mecánico o de espera incrementando su contador individual (ej. `g_task_gate_a_cnt++`) y auto-bloqueándose de inmediato mediante la función `vTaskDelay(TASK_GATE_A_DEL_MAX)`.

* **Manejo del Tiempo:** El retardo está fijado en `pdMS_TO_TICKS(2500ul)`, lo que significa que cada tarea trabaja durante una fracción de microsegundo y voluntariamente **libera la CPU durante 2.5 segundos** para que el resto de las tareas del sistema puedan ejecutarse.

### 4. `task_test.c` (El Estimulador Espectral de Eventos)

Este es el cerebro de simulación y diagnóstico del proyecto. Su rol es "engañar" a las compuertas haciéndoles creer que están ocurriendo eventos reales en el entorno.

* **Definición de Escenarios (`E_TASK_TEST_X`):** Utiliza una macro numérica en la cabecera para indexar un arreglo de pruebas predefinido (`e_task_test_array[]`). Los eventos que inyecta están vinculados a peticiones de apertura y confirmaciones de cierre: `OPEN_REQUEST_A`, `DOOR_CLOSED_A`, `OPEN_REQUEST_C`, `DOOR_CLOSED_C`, etc.

* **El Truco de la Prioridad Dinámica:** Al arrancar el planificador, esta tarea adquiere el control y de inmediato ejecuta un cambio de prioridad en caliente:

  task_test_priority = uxTaskPriorityGet(NULL) + 2ul;
  vTaskPrioritySet(NULL, task_test_priority);
  
  Al elevarse autónomamente a prioridad 3 (quedando por encima de las compuertas que tienen prioridad 1), `task_test` se transforma en el hilo de ejecución dominante. Esto garantiza que cuando el temporizador expire, la tarea despertará de forma inmediata desplazando a cualquier compuerta y transmitiendo el siguiente estímulo sin retrasos.

* **Bucle Evaluador:** Recorre el arreglo de eventos secuencialmente, imprime por consola qué estímulo está procesando (utilizando una macro utilitaria `GET_NAME` para traducir en texto legible los enums de los eventos), ejecuta un bloque `switch-case` (actualmente preparado para albergar semáforos o colas de mensajes hacia cada compuerta), y finalmente se duerme exactamente por 5 segundos (`vTaskDelayUntil`).

### 5. `freertos.c` (Ganchos de Supervisión del Sistema)

Este módulo implementa las funciones _Hook_ o _Callback del Sistema Operativo_. No contienen lógica de negocio o de las compuertas, sino métricas de diagnóstico del Kernel:

* **`vApplicationIdleHook(void)`:** Es un lazo pasivo. Cuando ninguna de las 4 compuertas ni la tarea de test necesitan procesador (todas están dormidas en sus respectivos retardos), la CPU cae en la tarea _Idle_ del sistema e incrementa `g_task_idle_cnt`. Es el espacio por excelencia para apagar periféricos y ahorrar energía en la placa STM32.

* **`vApplicationTickHook(void)`:** Responde directamente al latido del corazón del sistema operativo (el temporizador por hardware _SysTick_). Cada 1 milisegundo incrementa `g_app_tick_cnt` desde adentro de una interrupción.

* **`vApplicationStackOverflowHook(...)`:** Es el guardián de memoria. Si la complejidad de las strings o variables locales de cualquiera de las tareas de las compuertas excede el tamaño de memoria reservado en `app.c`, FreeRTOS desviará el flujo a esta función, congelando el microcontrolador con un `configASSERT( 0 )` para evitar comportamientos erráticos o corrupción de variables globales.

```
El análisis del archivo `app.c` es un poco escueto, le falta agregar que se inicializan las tareas, entre otros. Pero en general las descripciones de cada uno de los archivos es correcta.

Luego se modificaron los archivos para simular un sistema puerta-esclusa donde hay cuatro puertas de acceso. Para esta situación, una puerta no se puede abrir hasta que las otras tres no se hayan cerrado.

Para la implemnetación de este sistema se cuenta con cuatro tareas que simulan las cuatro puertas y una `task_test.c` que simula la dinámica entre las puertas. Esta última fue modificada para que la dinámica contemple más casos.

Para realiza r esta implementación se utilizaron 8 semáforos y un mútex. Cada puerta tiene un semáforo `h_sem_open_req_XX` y `h_sem_door_closed_XX` los cuales se encargan de sincronizar con `task_test.c` las solicitudes de apertura y cierre de las puertas. Además, las tareas cuentan con un mutex `h_mutex_lock` el cual se encarga de forzar que sólo una puerta pueda estar abierta.

Se ejecutó el programa y por consola se observó que este funcionó como era de esperarse:
![Consola puerta-esclusa.png](ScreenShots\Consola puerta-esclusa.png)
Notar que en un momento se solicita abrir la puerta C mientras que la puerta B está abierta y esta no se habre hasta que se cierre la B. Además, si se solicita cerrar alguna puerta que no está abierta, esta señal es ignorada.
