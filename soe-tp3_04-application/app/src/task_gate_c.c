/*
 * Copyright (c) 2026 Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * @author : Juan Manuel Cruz <jcruz@fi.uba.ar> <jcruz@frba.utn.edu.ar>
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"
#include "cmsis_os.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"

/********************** macros and definitions *******************************/
#define G_TASK_GATE_C_CNT_INI	0ul

#define TASK_GATE_C_DEL_ZERO	(pdMS_TO_TICKS(0ul))
#define TASK_GATE_C_DEL_MAX		(pdMS_TO_TICKS(2500ul))

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

/********************** external data declaration *****************************/
uint32_t g_task_gate_c_cnt;

extern SemaphoreHandle_t h_sem_open_req_c;
extern SemaphoreHandle_t h_sem_door_closed_c;
extern SemaphoreHandle_t h_mutex_lock;
extern uint32_t g_task_gate_c_cnt;

/********************** external functions definition ************************/
/* Task thread */
void task_gate_c(void *parameters)
{
	/*  Declare & Initialize Task Function variables */
	g_task_gate_c_cnt = G_TASK_GATE_C_CNT_INI;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
	{
		/* Update Task Counter */
		g_task_gate_c_cnt++;

		/* Wait till the door is asked to be opened */
		if (xSemaphoreTake(h_sem_open_req_c, portMAX_DELAY) == pdTRUE)
		{
			/* Asking access to the lock (shared resource) */
			if (xSemaphoreTake(h_mutex_lock, portMAX_DELAY) == pdTRUE)
			{
				/* Door C can be opened */
				LOGGER_INFO(" -> [DOOR C]: OPENED");

				if (xSemaphoreTake(h_sem_door_closed_c, portMAX_DELAY) == pdTRUE)
				{
					/* Door C is closed */
					LOGGER_INFO(" -> [DOOR C]: CLOSED");

					/* Free the lock (shared resource) so other doors can use it */
					xSemaphoreGive(h_mutex_lock);
				}
			}
		}
		vTaskDelay(TASK_GATE_C_DEL_MAX);
	}
}

/********************** end of file ******************************************/
