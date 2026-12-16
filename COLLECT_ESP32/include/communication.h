#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include <vector>
#include <global.h>
#include <SimpleProtocol.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

const bool simulation_run = false;

extern QueueHandle_t Transmit_Queue;
extern QueueHandle_t Receive_Queue;

struct CommunicationContext {
    bool delivery_check;
    bool (*send)(uint8_t *data, size_t length);

    uint32_t retry_interval_ms = 1000;
    uint8_t max_retries = 5;

    std::vector<SimpleProtocol_frame> awaiting_ack;
    uint32_t last_transmit_ms = 0;
    uint8_t retry_attempt = 0;
};

// Queue items are copied as SimpleProtocol_frame values, not deep-copied payloads.
// A transmitter must keep a queued frame's payload valid until this task consumes it.
// A receiver owns the payload in each frame removed from Receive_Queue and must delete[] it.
void TaskCommunication(void *pvParameter);

#endif
