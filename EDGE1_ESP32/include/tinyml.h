#ifndef TINYML_H
#define TINYML_H

#include <global.h>

extern QueueHandle_t TinyML_result_queue;

void TaskTinyML(void *pvParameter);

#endif