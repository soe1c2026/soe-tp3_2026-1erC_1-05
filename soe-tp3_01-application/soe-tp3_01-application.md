## **TP3 – Actividad 01**

En una primera instancia se le solicitó a la IA Gemini que analice los archivos app.c, app_it:c, task_a.c, task_b.c y freertos.c explicando su funcionamiento detallado.

La respuesta obtenida fue la siguiente:
```
### 1. `app.c` - Inicialización de la Aplicación

Este es el archivo principal donde se configura tu aplicación a nivel de usuario antes de que el kernel tome el control.

* **Propósito:** Contiene la función `app_init()`, que se encarga de configurar el entorno de la aplicación y preparar todo antes de que el planificador (scheduler) de FreeRTOS comience a ejecutar las tareas.

* **Creación de Tareas:** La parte más importante de este archivo es la creación de los hilos de ejecución utilizando la API de FreeRTOS `xTaskCreate`.

  * Se crean dos tareas principales: `Task A` (que ejecutará la función `task_a`) y `Task B` (que ejecutará `task_b`).

  * Ambas tareas se crean con la **misma prioridad** (`tskIDLE_PRIORITY + 1ul`) y con un tamaño de pila (stack) mínimo definido por `configMINIMAL_STACK_SIZE`.

* Además de crear las tareas, este archivo gestiona la memoria dinámica inicial (`xPortGetFreeHeapSize()`) e invoca las inicializaciones de las interrupciones mediante `app_it_init()`.

### 2. `task_a.c` y `task_b.c` - Implementación de las Tareas

Estos dos archivos contienen el código real que ejecutarán las tareas `Task A` y `Task B` creadas en `app.c`. Ambos comparten una estructura casi idéntica, típica de un RTOS.

* **Estructura de Bucle Infinito:** En FreeRTOS, una tarea no debe retornar nunca (llegar al final de su función). Por ello, todo su trabajo se encuentra dentro de un bucle `for(;;)` infinito.

* **Comportamiento (Task A y Task B):** \* Dentro del bucle, cada tarea incrementa su propio contador global (`g_task_a_cnt` y `g_task_b_cnt` respectivamente).

  * Imprimen un mensaje por el puerto de depuración (logger) indicando que van a esperar 2500 milisegundos (`"==> Task A/B - Wait: 2500mS"`).

  * **Concepto de Bloqueo:** Tras esto, entran en estado de bloqueo (Blocked state) durante 2.5 segundos (2500ms). En un RTOS, las funciones de retardo como `vTaskDelay()` no realizan una "espera ocupada" quemando ciclos de procesador. En su lugar, el sistema operativo saca a la tarea del procesador y le permite a otra tarea ejecutarse durante ese tiempo.

### 3. `freertos.c` - Funciones Hook (Enganches del Sistema)

Este archivo implementa los "Hooks" (ganchos o callbacks), que son funciones que el núcleo de FreeRTOS llama automáticamente cuando ocurren eventos muy específicos a bajo nivel en el sistema operativo.

* **`vApplicationIdleHook(void)`:** La tarea "Idle" (inactiva) es una tarea especial de prioridad cero que FreeRTOS crea automáticamente. Solo se ejecuta cuando ninguna otra tarea tiene trabajo que hacer (en tu caso, cuando la Tarea A y B están esperando sus 2500ms). Este _hook_ se llama desde la tarea Idle. En tu código incrementa `g_task_idle_cnt` y suele ser el lugar ideal para poner al microcontrolador STM32 en modo de bajo consumo (Sleep Mode) para ahorrar batería.

* **`vApplicationTickHook(void)`:** El "Tick" es el pulso cardíaco de FreeRTOS, provisto por una interrupción de un temporizador de hardware (generalmente el SysTick en un ARM Cortex-M) que ocurre a intervalos fijos (ej. cada 1ms). Esta función se ejecuta en cada pulsación. Aquí se incrementa la variable `g_app_tick_cnt`.

* **`vApplicationStackOverflowHook(...)`:** Es una rutina vital de seguridad. Cada tarea tiene asignado un bloque de memoria RAM fijo (Stack). Si debido a la anidación excesiva de funciones o variables locales gigantes una tarea sobrepasa su límite, FreeRTOS lo detecta y llama a esta función. Aquí, el sistema entra en una sección crítica, incrementa un contador de errores y detiene la ejecución para su depuración.

### 4. `app_it.c` - Inicialización de Interrupciones

Este archivo está destinado a gestionar la configuración de las interrupciones (Interrupts) a nivel de _bare-metal_ para tu aplicación.

* Contiene la función `app_it_init()`.

* Utiliza instrucciones en lenguaje ensamblador de la arquitectura ARM Cortex-M: `__asm("CPSID i")` para deshabilitar temporalmente todas las interrupciones globales, y luego `__asm("CPSIE i")` para volver a habilitarlas. Este es un patrón estándar para inicializar periféricos o recursos compartidos de forma segura sin riesgo de que una interrupción salte a mitad del proceso de configuración.

### Resumen del Flujo General:

Cuando el microcontrolador arranca, se llama a `app_init()`, la cual crea la `Task A` y la `Task B`. Al iniciar el planificador (scheduler) de FreeRTOS, las tareas comenzarán a ejecutarse. Al tener la misma prioridad, compartirán el procesador de forma justa. Ambas incrementarán sus contadores y se irán "a dormir" por 2.5 segundos. Durante esos 2.5 segundos en los que no hacen nada, FreeRTOS cederá todo el poder de procesamiento a la Tarea Idle, donde el `vApplicationIdleHook()` se estará ejecutando continuamente hasta que termine el periodo de espera y las tareas A y B vuelvan a la vida.

```
Si bien este análisis es bastante acertado, no se corresponde con el funcionamiento real del programa. Esto se debe a que en el archivo `main.c` nunca se llama a la función `app_init()` por lo que nunca se ejecuta esta parte del código. En su lugar se imprime "Hola Mundo!" por `LOGGER_LOG` cada un intervalo de 1 segundo.

Se modificó este programa para que simule la dinámica **"Productor - Consumidor"**. Esta implementación se realizó por medio de un buffer donde se podían colocar y retirar productos. Para evitar que múltiples tareas accedan al buffer en simultáneo se implementó un mutex y para evitar que se tome o se libere el mutex sin tener productos disponibles se implementaron dos semáforos contadores; uno de ellos almacena la cantidad de espacios libres que hay en el buffer y el otro la cantidad de productos que hay almacenados.

Para poder detectar que estuviera funcionando se decidió imprimir por consola cada vez que alguien intentaba acceder al buffer de productos. El resultado de esta implementación se puede observar en la siguiente captura de pantalla:
![productor-consumidor.png](Screenshots\productor-consumidor.png)







