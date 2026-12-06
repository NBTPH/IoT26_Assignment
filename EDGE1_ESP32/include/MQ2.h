#ifndef MQ2_H
#define MQ2_H

#include <global.h>

extern QueueHandle_t MQ2_result_queue;

void TaskMQ2(void *pvParameter);

#endif