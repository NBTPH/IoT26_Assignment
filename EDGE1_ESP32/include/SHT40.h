#ifndef SHT40_H
#define SHT40_H

#include <global.h>
#include <TinyModbusMaster.h>

typedef struct {
    float temperature;
    float humidity;
} TempHumiSensor;

extern QueueHandle_t SHT35_result_queue;

void TaskSHT35(void *pvParameter);

#endif