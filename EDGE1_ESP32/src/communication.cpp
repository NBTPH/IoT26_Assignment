#include <communication.h>
#include <ble_server.h>
#include <string.h>
#include <new>
#include <vector>

//Some internal helper funcions
static void process_transmit(const SimpleProtocol_frame &frame, bool retransmit);
static void process_receive(SimpleProtocol_frame *frame, const uint8_t *buffer, size_t buffer_length);

//Constant configs
static const bool delivery_check = false;
static const uint8_t transmit_retries = 5;
static const uint32_t retry_interval = 1000;
static const uint8_t awaiting_size = 5;
static const uint8_t queue_size = 5;

//Queues and state variables
static std::vector<SimpleProtocol_frame> awaiting_ack_queue;
static uint32_t last_transmit = 0;
static uint8_t retry_attempt = 0;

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

    BLE_Init();
    last_transmit = millis();

    uint8_t receive_data[256] = {0};

    vTaskDelay(1000); //wait for a bit for the queues to be initialized
    
    while(1){
        const uint32_t current_time = millis();

        SimpleProtocol_frame transmit_frame = {};
        if(xQueueReceive(Transmit_Queue, &transmit_frame, 1) == pdTRUE){
            process_transmit(transmit_frame, false);
        }

        // One way communication for EDGE1 so we don't have receiving message flow

        if(!awaiting_ack_queue.empty() && current_time - last_transmit >= retry_interval){
            if(retry_attempt >= transmit_retries && !awaiting_ack_queue.empty()){

                SimpleProtocol_frame failed_frame = awaiting_ack_queue.front();
                awaiting_ack_queue.erase(awaiting_ack_queue.begin());
                
                retry_attempt = 0;
                last_transmit = millis();

                Serial.print("[COMM] [ERROR] Communication failed to transmit ");
                Serial.printf("msg id: %d\r\n", failed_frame.msg_id);

            }
            else{
                process_transmit(awaiting_ack_queue.front(), true);
            }
        }
        
        // const int received_amount = recvData(receive_data, sizeof(receive_data));
        // if(received_amount > 0 && (size_t)(received_amount) <= sizeof(receive_data)){
        //     process_receive(receive_data, (size_t)(received_amount));
        // }
    }
}

static void process_transmit(const SimpleProtocol_frame &frame, bool retransmit){
    //Check if the frame's payload is too large for config
    if(frame.length > MAX_PAYLOAD_LENGTH){
        Serial.println("[COMM] [ERROR] Payload exceeds protocol maximum");
        return;
    }

    //If this is a retrasnmit attempt, increment retransmit count and record the time of retransmit
    if(retransmit){
        retry_attempt++;
        last_transmit = millis();
    }

    //If delivery check is enabled, check if the frame is not an ack, that this is not a retransmit and queue size has not exceeds the max awaiting queue size
    if(delivery_check && frame.length > 0 && !retransmit && awaiting_ack_queue.size() >= awaiting_size){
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
    const bool transmit_success = sendData(buffer, buffer_length);
    delete[] buffer;

    if(!transmit_success){
        Serial.println("[COMM] [ERROR] Transport rejected frame");
        return;
    }

    //if delivery_check is enabled, and the transmit frame is not an ack frame or this operation is not a retransmit, add the frame to awaiting queue
    if(delivery_check && frame.length > 0 && !retransmit){
        if(awaiting_ack_queue.size() < awaiting_size){
            //Adds to the awaiting queue
            const bool was_empty = awaiting_ack_queue.empty();
            awaiting_ack_queue.push_back(frame);

            //If queue was empty before and this is first added, reset timing variables
            if(was_empty){
                retry_attempt = 0;
                last_transmit = millis();
            }
        }
        else{
            Serial.println("[COMM] [ERROR] Could not retain frame for delivery checking");
        }
    }

    // Serial.print("[COMM] [INFO] Communication request transmitted ");
    // Serial.printf("msg id: %d\r\n", frame.msg_id);
}

static void process_receive(const uint8_t *buffer, size_t buffer_length){
    if(buffer == NULL || buffer_length == 0){
        return;
    }

    SimpleProtocol_frame receive_frame = {};
    if(parse_frame(&receive_frame, buffer, buffer_length) != SimpleProtocol_ret::OK){
        return;
    }

    //If receive an ack frame
    if(receive_frame.length == 0){
        
        if(delivery_check){
            
            for(auto it = awaiting_ack_queue.begin(); it != awaiting_ack_queue.end(); it++){
                
                if(it->msg_id == receive_frame.msg_id){
                    const bool was_front = (it == awaiting_ack_queue.begin());
                    SimpleProtocol_frame acknowledged_frame = *it;
                    awaiting_ack_queue.erase(it);

                    if(was_front){
                        retry_attempt = 0;
                        last_transmit = millis();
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
    if(delivery_check){
        SimpleProtocol_frame ack_frame = {receive_frame.msg_id, 0, NULL, 0};
        process_transmit(ack_frame, false);
    }

    // Serial.print("[COMM] [INFO] Communication received ");
    // Serial.printf("msg id: %d\r\n", frame->msg_id);
}
