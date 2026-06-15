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
#include "semphr.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"

/********************** macros and definitions *******************************/
#define G_TASK_CONSUMER_CNT_INI	0ul
#define TASK_CONSUMER_DEL_MAX	(pdMS_TO_TICKS(2500ul))
#define TASK_CONSUMER_DEL		(pdMS_TO_TICKS(750))
#define BUFFER_SIZE 5

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/
uint32_t g_task_consumer_cnt;
extern SemaphoreHandle_t h_buffer_access_m;
extern SemaphoreHandle_t h_amount_items_s;
extern SemaphoreHandle_t h_amount_spaces_s;
extern int products_buffer[];
extern int buffer_tail;

/********************** external functions definition ************************/
/* Task thread */
void task_consumer(void *parameters)
{
	/*  Declare & Initialize Task Function variables */
	g_task_consumer_cnt = G_TASK_CONSUMER_CNT_INI;
	int received_event;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());

	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
    {
		// Simulating the time taken to select a product.
		vTaskDelay(TASK_CONSUMER_DEL);

		/* Update Task Counter */
		g_task_consumer_cnt++;
		//The consumer locks the buffer through the mutex.
		xSemaphoreTake(h_buffer_access_m, portMAX_DELAY);

		// Waits till there is at least one item on the buffer
		xSemaphoreTake(h_amount_items_s, TASK_CONSUMER_DEL_MAX);
		{
		// Receives the product from the buffer.
		received_event = products_buffer[buffer_tail];
		buffer_tail = (buffer_tail + 1) % BUFFER_SIZE;
		// Increasing the amount of free spaces on the buffer.
		xSemaphoreGive(h_amount_spaces_s);
		LOGGER_INFO(" %s: Consumed the product %d. Remaining items: %d", pcTaskGetName(NULL), received_event, uxSemaphoreGetCount(h_amount_items_s));
		}
		// Freeing the products buffer.
		xSemaphoreGive(h_buffer_access_m);
	}
}

/********************** end of file ******************************************/
