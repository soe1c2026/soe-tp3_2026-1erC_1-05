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
#include "semphr.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"

/********************** macros and definitions *******************************/
#define G_TASK_WRITER_B_CNT_INI	0ul

#define TASK_WRITER_B_DEL_ZERO		(pdMS_TO_TICKS(0ul))
#define TASK_WRITER_B_DEL_MED		(pdMS_TO_TICKS(150ul))
#define TASK_WRITER_B_DEL_MAX		(pdMS_TO_TICKS(450ul))

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/
uint32_t g_task_writer_b_cnt;
extern SemaphoreHandle_t h_turnstile_m;
extern SemaphoreHandle_t h_room_empty_cs;

/********************** external functions definition ************************/
/* Task thread */
void task_writer_b(void *parameters)
{
	/*  Declare & Initialize Task Function variables */
	g_task_writer_b_cnt = G_TASK_WRITER_B_CNT_INI;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
	{
		/* Update Task Counter */
		g_task_writer_b_cnt++;

		/* --- SECCIÓN DE ENTRADA --- */
		// The writer takes the turnstile and blocks the room for new readers.
		xSemaphoreTake(h_turnstile_m, portMAX_DELAY);
		{
			// The writer waits till the room is empty
			xSemaphoreTake(h_room_empty_cs, portMAX_DELAY);
		}
		// Frees the turnstile to allow other writers or readers access to the room.
		xSemaphoreGive(h_turnstile_m);

		/*
		 * The writer can do all the changes needed.
		 */
		LOGGER_INFO(">>> %s is WRITING.", pcTaskGetName(NULL));

		// Simulates the time taken to modify the shared resource
		vTaskDelay(TASK_WRITER_B_DEL_MED);

		// The writer leaves the room.
		xSemaphoreGive(h_room_empty_cs);

		LOGGER_INFO("<<< %s finished editing. The room is empty.", pcTaskGetName(NULL));

		vTaskDelay(TASK_WRITER_B_DEL_MAX);
	}
}

/********************** end of file ******************************************/
