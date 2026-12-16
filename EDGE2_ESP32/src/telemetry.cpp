#include <telemetry.h>
#include <communication.h>
#include <main.h>
#include <ArduinoJson.h>

uint16_t edge2_msg_id = 2; //Even message id, ensures that it doesn't clash with EDGE1 message id
bool last_connected = false;

bool edge2_setup(){
    JsonDocument json_container;

    json_container["device_name"] = "EDGE2";
    json_container["data_type"] = "register";

    JsonObject data = json_container["data"].to<JsonObject>();

    JsonArray light1 = data["light1"].to<JsonArray>();
    light1.add("bool");
    light1.add(true);

    JsonArray light2 = data["light2"].to<JsonArray>();
    light2.add("bool");
    light2.add(true);

    JsonArray fan = data["fan"].to<JsonArray>();
    fan.add("unsigned int");
    fan.add(true);

    JsonArray neo = data["neo"].to<JsonArray>();
    neo.add("string");
    neo.add(true);

    String payload;
    serializeJson(json_container, payload);
    size_t payload_length = payload.length();

    if(payload_length <= MAX_PAYLOAD_LENGTH){
        SimpleProtocol_frame transmit_frame = {};
        transmit_frame.msg_id = edge2_msg_id;
        memcpy(&transmit_frame.payload[0], payload.c_str(), payload_length);
        transmit_frame.length = payload_length;
        transmit_frame.crc = 0;

        if(Transmit_Queue != NULL &&
           xQueueSend(Transmit_Queue, (void *)&transmit_frame, pdMS_TO_TICKS(5)) == pdTRUE){
            edge2_msg_id += 2;
            return true;
        }
    }

    Serial.print("[TELEM] EDGE2 Device cannot register data keys");
    return false;
}

//Because telemetry will be send every 1s, seperate it from main task which manages controls
void TaskTelemetry(void *pvParameter){
    while(Transmit_Queue == NULL){
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    while(1){
        if(!connected){
            last_connected = false;
        }
        else if(!last_connected){
            if(!edge2_setup()){
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;
            }
            last_connected = true;
        }

        // Keep sending while disconnected so delivery callbacks can detect recovery.
        JsonDocument json_container;

        json_container["device_name"] = "EDGE2";
        json_container["data_type"] = "telemetry";

        JsonObject data = json_container["data"].to<JsonObject>();

        // main's control handler can update these values concurrently.
        if(xSemaphoreTake(state_mutex, 10) == pdTRUE){
            data["light1"] = light1_state;
            data["light2"] = light2_state;
            data["fan"] = fan_speed;
            data["neo"] = neo_hex_color;
            xSemaphoreGive(state_mutex);

            String payload;
            serializeJson(json_container, payload);
            size_t payload_length = payload.length();

            if(payload_length <= MAX_PAYLOAD_LENGTH){
                SimpleProtocol_frame transmit_frame = {};
                transmit_frame.msg_id = edge2_msg_id;
                memcpy(&transmit_frame.payload[0], payload.c_str(), payload_length);
                transmit_frame.length = payload_length;
                transmit_frame.crc = 0;

                if(xQueueSend(Transmit_Queue, (void *)&transmit_frame, pdMS_TO_TICKS(5)) != pdTRUE){
                    Serial.print("[TELEM] EDGE2 Device cannot send telemetry");
                }
                else{
                    edge2_msg_id += 2;
                }
            }
        }
        //Update devices state every 1s
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
