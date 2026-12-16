//Common receiver buffer allocation and management interface for underlying transport and communication
#ifndef RECEIVE_H
#define RECEIVE_H

#include <global.h>
#include <communication.h>

typedef struct{
    uint8_t *data;
    size_t length;
    CommunicationContext *context;
}Buffer_t;

extern QueueHandle_t Receive_Buffer_Queue;

void writeBuffer(CommunicationContext *context, const uint8_t *p_data, size_t length);
size_t readBuffer(CommunicationContext *&context, uint8_t *out_buffer, size_t out_buffer_length);

#endif
