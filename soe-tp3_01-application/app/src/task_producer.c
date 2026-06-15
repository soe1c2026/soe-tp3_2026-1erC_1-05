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
#define G_TASK_PRODUCER_CNT_INI	0ul
#define TASK_PRODUCER_PRODUCE_TIME	(pdMS_TO_TICKS(500))
#define TASK_PRODUCER_DEL_MAX	(pdMS_TO_TICKS(2500ul))
#define BUFFER_SIZE 5

/********************** internal data declaration ****************************/

/********************** internal functions declaration ***********************/

/********************** internal data definition *****************************/

/********************** external data declaration ****************************/
uint32_t g_task_producer_cnt;
extern SemaphoreHandle_t h_buffer_access_m;
extern SemaphoreHandle_t h_amount_items_s;
extern SemaphoreHandle_t h_amount_spaces_s;
extern int products_buffer[];
extern int buffer_head;


/********************** external functions definition ************************/
/* Task thread */
void task_producer(void *parameters)
{
	/*  Declare & Initialize Task Function variables */
	g_task_producer_cnt = G_TASK_PRODUCER_CNT_INI;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", pcTaskGetName(NULL), xTaskGetTickCount());


	/* As per most tasks, this task is implemented in an infinite loop. */
	for (;;)
	{
		// Simulates the amount of time taken to produce a product.
		vTaskDelay(TASK_PRODUCER_PRODUCE_TIME);

		/* Update Task Counter */
		g_task_producer_cnt++;

		xSemaphoreTake(h_buffer_access_m, portMAX_DELAY);

		// The producer waits till there is free spaces on the buffer.
		xSemaphoreTake(h_amount_spaces_s, TASK_PRODUCER_DEL_MAX);
		{
		// Adding the product to the products buffer.
		xSemaphoreGive(h_amount_items_s);
		products_buffer[buffer_head] = g_task_producer_cnt;
		buffer_head = (buffer_head + 1) % BUFFER_SIZE;
		LOGGER_INFO(" %s: Product added. Amount of remaining spaces: %d", pcTaskGetName(NULL), uxSemaphoreGetCount(h_amount_spaces_s));
		}

		// Freeing the products buffer and
		xSemaphoreGive(h_buffer_access_m);
	}
}

/********************** end of file ******************************************/
