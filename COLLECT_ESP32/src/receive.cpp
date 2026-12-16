//Bullshit design but this should work? If receive buffer is not consumed yet, then append any incomming bytes
#include <receive.h>
#include <string.h>

QueueHandle_t Receive_Buffer_Queue = NULL;

void writeBuffer(CommunicationContext *context, const uint8_t *p_data, size_t length){
    if(context == NULL || p_data == NULL || length == 0 || Receive_Buffer_Queue == NULL){
        return;
    }

    Buffer_t buffer;
    buffer.data = NULL;
    buffer.data = new uint8_t[length];
    if(buffer.data == NULL){
        Serial.println("[RECEIVER] RX Buffer not allocated");
        return;
    }
    buffer.length = length;
    memcpy(buffer.data, p_data, length);
    buffer.context = context;

    if(xQueueSend(Receive_Buffer_Queue, (void*)&buffer, 10) != pdTRUE){
        Serial.println("[RECEIVER] Cannot write into queue");

        //IMPORTANT: If fails to do so, delete the allocated buffer
        delete[] buffer.data;
    }
}

size_t readBuffer(CommunicationContext *&out_context, uint8_t *out_buffer, size_t out_buffer_length){
    out_context = NULL;
    //Ensures that queue are established and buffer credentials are allocated
    if(Receive_Buffer_Queue == NULL || out_buffer == NULL || out_buffer_length == 0){
        return 0;
    }

    //Peak to check if current buffer head is available and if length is appropriate
    Buffer_t buffer;
    if(xQueueReceive(Receive_Buffer_Queue, (void*)&buffer, 0) != pdTRUE){
        return 0;
    }
    
    //Check if buffer is corrupted or exceeds the max out buffer size
    if(buffer.data == NULL || buffer.context == NULL || buffer.length == 0 || buffer.length > out_buffer_length){
        //free that buffer before returns
        if(buffer.data != NULL){
            delete[] buffer.data;
        }
        return 0;
    }

    //If able to copy, then copy over
    memcpy(out_buffer, buffer.data, buffer.length);
    out_context = buffer.context;

    //IMPORTANT: Because buffer pointers are dyncamically allocated, so we have to free them
    delete[] buffer.data;

    return buffer.length;
}
