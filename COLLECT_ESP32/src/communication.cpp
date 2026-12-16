#include <communication.h>
#include <receive.h>
#include <esp_now_transport.h>
#include <string.h>
#include <new>
#include <vector>

//Some internal helper funcions
static void process_transmit(CommunicationContext *ctx, const SimpleProtocol_frame &frame, bool retransmit);
static void process_receive(CommunicationContext *ctx, const uint8_t *buffer, size_t buffer_length);

//Constant configs
static const uint8_t awaiting_size = 5;
static const uint8_t queue_size = 5;

//Queues and state variables
QueueHandle_t Transmit_Queue = NULL;
QueueHandle_t Receive_Queue = NULL;

void TaskCommunication(void *pvParameter){
    Transmit_Queue = xQueueCreate(queue_size, sizeof(SimpleProtocol_frame));
    Receive_Queue = xQueueCreate(queue_size, sizeof(SimpleProtocol_frame));
    if(Transmit_Queue == NULL || Receive_Queue == NULL){
        Serial.println("[COMM] [ERROR] Failed to create communication queues");
        if(Transmit_Queue != NULL){
            vQueueDelete(Transmit_Queue);
            Transmit_Queue = NULL;
        }
        if(Receive_Queue != NULL){
            vQueueDelete(Receive_Queue);
            Receive_Queue = NULL;
        }
        vTaskDelete(NULL);
        return;
    }

    initESPNOW();
    CommunicationContext &transmit_context = espnow_communication_context;
    transmit_context.last_transmit_ms = millis();

    uint8_t receive_data[MAX_PAYLOAD_LENGTH + 6] = {0};

    vTaskDelay(1000); //wait for a bit for the queues to be initialized
    
    while(1){

        //Because simulation run don't need any communication processing and just use the application's queue interface
        if(simulation_run){
            vTaskDelay(1000);
            continue;
        }

        SimpleProtocol_frame transmit_frame = {};
        if(xQueueReceive(Transmit_Queue, &transmit_frame, 1) == pdTRUE){
            process_transmit(&transmit_context, transmit_frame, false);
        }

        const uint32_t current_time = millis();
        if(!transmit_context.awaiting_ack.empty() &&
           current_time - transmit_context.last_transmit_ms >= transmit_context.retry_interval_ms){
            if(transmit_context.retry_attempt >= transmit_context.max_retries){

                SimpleProtocol_frame failed_frame = transmit_context.awaiting_ack.front();
                transmit_context.awaiting_ack.erase(transmit_context.awaiting_ack.begin());
                
                transmit_context.retry_attempt = 0;
                transmit_context.last_transmit_ms = millis();

                Serial.print("[COMM] [ERROR] Communication failed to transmit ");
                Serial.printf("msg id: %d\r\n", failed_frame.msg_id);

            }
            else{
                process_transmit(&transmit_context, transmit_context.awaiting_ack.front(), true);
            }
        }

        CommunicationContext *context = NULL;
        const size_t received_amount = readBuffer(context, receive_data, sizeof(receive_data));
        if(received_amount > 0 && received_amount <= sizeof(receive_data)){
            process_receive(context, receive_data, received_amount);
        }
    }
}

static void process_transmit(CommunicationContext *ctx, const SimpleProtocol_frame &frame, bool retransmit){
    if(ctx == NULL || ctx->send == NULL){
        Serial.println("[COMM] [ERROR] Transport is not available for transmission");
        return;
    }

    //Check if the frame's payload is too large for config
    if(frame.length > MAX_PAYLOAD_LENGTH){
        Serial.println("[COMM] [ERROR] Payload exceeds protocol maximum");
        return;
    }

    //If this is a retrasnmit attempt, increment retransmit count and record the time of retransmit
    if(retransmit){
        ctx->retry_attempt++;
        ctx->last_transmit_ms = millis();
    }

    //If delivery check is enabled, check if the frame is not an ack, that this is not a retransmit and queue size has not exceeds the max awaiting queue size
    if(ctx->delivery_check && frame.length > 0 && !retransmit && ctx->awaiting_ack.size() >= awaiting_size){
        Serial.println("[COMM] [ERROR] Awaiting-ACK queue is full");
        return;
    }

    //Allocates transmit data buffer to serialize from frame and transmit it
    const size_t buffer_length = frame.length + (3 * 2);
    uint8_t *buffer = new uint8_t[buffer_length];
    if(buffer == NULL){
        Serial.println("[COMM] [ERROR] Failed to allocate transmit buffer");
        return;
    }

    //Convert frame struct to raw bytes
    if(serialize_frame(&frame, buffer, buffer_length) != SimpleProtocol_ret::OK){
        delete[] buffer;
        Serial.println("[COMM] [ERROR] Failed to serialize frame");
        return;
    }

    //Then transmit the data and delete the raw bytes buffer
    bool transmit_success = false;
    if(ctx->send != NULL){
        transmit_success = ctx->send(buffer, buffer_length);
    }
    delete[] buffer;

    if(!transmit_success){
        Serial.println("[COMM] [ERROR] Transport rejected frame");
        return;
    }

    //if delivery_check is enabled, and the transmit frame is not an ack frame or this operation is not a retransmit, add the frame to awaiting queue
    if(ctx->delivery_check && frame.length > 0 && !retransmit){
        if(ctx->awaiting_ack.size() < awaiting_size){
            //Adds to the awaiting queue
            const bool was_empty = ctx->awaiting_ack.empty();
            ctx->awaiting_ack.push_back(frame);

            //If queue was empty before and this is first added, reset timing variables
            if(was_empty){
                ctx->retry_attempt = 0;
                ctx->last_transmit_ms = millis();
            }
        }
        else{
            Serial.println("[COMM] [ERROR] Could not retain frame for delivery checking");
        }
    }

    // Serial.print("[COMM] [INFO] Communication request transmitted ");
    // Serial.printf("msg id: %d\r\n", frame.msg_id);
}

static void process_receive(CommunicationContext *ctx, const uint8_t *buffer, size_t buffer_length){
    if(buffer == NULL || buffer_length == 0 || ctx == NULL){
        return;
    }

    SimpleProtocol_frame receive_frame = {};
    if(parse_frame(&receive_frame, buffer, buffer_length) != SimpleProtocol_ret::OK){
        return;
    }

    //If receive an ack frame
    if(receive_frame.length == 0){
        
        if(ctx->delivery_check){
            
            for(auto it = ctx->awaiting_ack.begin(); it != ctx->awaiting_ack.end(); it++){
                
                if(it->msg_id == receive_frame.msg_id){
                    const bool was_front = (it == ctx->awaiting_ack.begin());
                    SimpleProtocol_frame acknowledged_frame = *it;
                    ctx->awaiting_ack.erase(it);

                    if(was_front){
                        ctx->retry_attempt = 0;
                        ctx->last_transmit_ms = millis();
                    }

                    // Serial.print("[COMM] [INFO] Communication received acknowledge frame for ");
                    // Serial.printf("msg id: %d\r\n", acknowledged_frame.msg_id);
                    break;
                }
            }
        }
        
        return;
    }

    //if receive a normal data frame, then send it to receive queue
    if(xQueueSend(Receive_Queue, (void*)&receive_frame, pdMS_TO_TICKS(1000)) != pdTRUE){
        Serial.print("[COMM] [ERROR] Communication can't take receive queue, discarding ");
        Serial.printf("msg id: %d\r\n", receive_frame.msg_id);

        return;
    }

    //If delivery check is enabled, send back an acknowledge frame
    if(ctx->delivery_check){
        SimpleProtocol_frame ack_frame = {};
        ack_frame.msg_id = receive_frame.msg_id;
        process_transmit(ctx, ack_frame, false);
    }

    // Serial.print("[COMM] [INFO] Communication received ");
    // Serial.printf("msg id: %d\r\n", frame->msg_id);
}
