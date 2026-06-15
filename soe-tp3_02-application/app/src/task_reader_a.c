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
#define G_TASK_READER_A_CNT_INI	0ul

#define TASK_READER_A_DEL_ZERO		(pdMS_TO_TICKS(0ul))
#define TASK_READER_A_DEL_MID		(pdMS_TO_TICKS(100))
#define TASK_READER_A_DEL_MAX		(pdMS_TO_TICKS(200ul))

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/
uint32_t g_task_reader_a_cnt;
extern uint32_t g_readers_cnt;

extern SemaphoreHandle_t h_turnstile_m;
extern SemaphoreHandle_t h_room_empty_cs;
extern SemaphoreHandle_t h_room_access_m;

/********************** external functions definition ************************/
/* Task thread */
void task_reader_a(void *parameters)
{
	/*  Declare & Initialize Task Function variables */
	g_task_reader_a_cnt = G_TASK_READER_A_CNT_INI;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
    {
		/* Update Task Counter */
		g_task_reader_a_cnt++;

		// The readers goes though the Turnstile. If the turnstile is taken by a writer, new readers will wait here.
		xSemaphoreTake(h_turnstile_m, portMAX_DELAY);
		xSemaphoreGive(h_turnstile_m);

		// The room is only available for readers.
		xSemaphoreTake(h_room_access_m, portMAX_DELAY);
		{
			g_readers_cnt++;
			if (g_readers_cnt == 1)
			{
				// IF this is the first reader, it blocks the room for readers.
				xSemaphoreTake(h_room_empty_cs, portMAX_DELAY);
			}
		}
		xSemaphoreGive(h_room_access_m);

		LOGGER_INFO(">>> %s is READING. Amount of readers: %lu", pcTaskGetName(NULL), g_readers_cnt);

		// Simulación de la operación de lectura
		vTaskDelay(TASK_READER_A_DEL_MID);

		// The reader is leaving. Decreasing the readers count
		xSemaphoreTake(h_room_access_m, portMAX_DELAY);
		{
			g_readers_cnt--;
			if (g_readers_cnt == 0)
			{
				// If there is no more readers, the room is empty.
				xSemaphoreGive(h_room_empty_cs);
			}
		}
		xSemaphoreGive(h_room_access_m);

		LOGGER_INFO("<<< %s has finished reading and leaves the room.", pcTaskGetName(NULL));

		vTaskDelay(TASK_READER_A_DEL_MAX);
	}
}

/********************** end of file ******************************************/
