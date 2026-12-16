#ifndef TINYML_H
#define TINYML_H

#include <global.h>

extern QueueHandle_t TinyML_result_queue;

void setInput(float val1, float val2);

void TaskTinyML(void *pvParameter);

#endif