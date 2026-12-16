#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <global.h>
#include <SimpleProtocol.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

extern QueueHandle_t Transmit_Queue;
extern QueueHandle_t Receive_Queue;

extern bool connected;

// Queue items are copied as SimpleProtocol_frame values, not deep-copied payloads.
// A transmitter must keep a queued frame's payload valid until this task consumes it.
// A receiver owns the payload in each frame removed from Receive_Queue and must delete[] it.
void TaskCommunication(void *pvParameter);

#endif
