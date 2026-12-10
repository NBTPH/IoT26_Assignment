#include <simulation.h>
#include <communication.h>
#include <ArduinoJson.h>

uint16_t edge1_msg_id = 1; //odd message IDs
uint16_t edge2_msg_id = 2; //even message IDs

//Generate random float from interger
float random_f(float min, float max){
    return min + (max - min) * (random(0, 10000) / 10000.0f);
}

bool edge1_setup(){
    JsonDocument json_container;

    json_container["device_name"] = "EDGE1";
    json_container["data_type"] = "register";

    JsonObject data = json_container["data"].to<JsonObject>();

    JsonArray temperature = data["temperature"].to<JsonArray>();
    temperature.add("float");
    temperature.add(false);

    JsonArray humidity = data["humidity"].to<JsonArray>();
    humidity.add("float");
    humidity.add(false);

    JsonArray gas = data["gas"].to<JsonArray>();
    gas.add("unsigned int");
    gas.add(false);

    JsonArray tinyml = data["tinyml"].to<JsonArray>();
    tinyml.add("float");
    tinyml.add(false);

    String payload;
    serializeJson(json_container, payload);
    size_t payload_length = payload.length();

    if(payload_length <= MAX_PAYLOAD_LENGTH){
        SimpleProtocol_frame transmit_frame = {};
        transmit_frame.msg_id = edge1_msg_id;
        memcpy(&transmit_frame.payload[0], payload.c_str(), payload_length);
        transmit_frame.length = payload_length;
        transmit_frame.crc = 0;

        if(xQueueSend(Receive_Queue, (void *)&transmit_frame, portMAX_DELAY) == pdTRUE){
            edge1_msg_id += 2;
            return true;
        }
    }

    Serial.print("[SIM] EDGE1 Device cannot register data keys");
    return false;
}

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

        if(xQueueSend(Receive_Queue, (void *)&transmit_frame, portMAX_DELAY) == pdTRUE){
            edge2_msg_id += 2;
            return true;
        }
    }

    Serial.print("[SIM] EDGE2 Device cannot register data keys");
    return false;
}

//This edge device will carries 4 data keys: temperature, humididty, gas sensor, tinyml result
void TaskEDGE1(void *pvParameter){
    float temperature = 0;
    float humidity = 0;
    unsigned int gas = 0;
    float tinyml_result = 0;
    uint8_t tinyml_result_count = 0;

    vTaskDelay(pdMS_TO_TICKS(1000));

    //register data keys

    if(!edge1_setup()){
        vTaskDelete(NULL);
        return;
    }

    while(1){
        JsonDocument json_container;

        json_container["device_name"] = "EDGE1";
        json_container["data_type"] = "telemetry";

        //usually sensor read are bunched together
        temperature = random_f(10.0f, 50.0f);
        humidity = random_f(60.0f, 100.0f);
        gas = random(0, 4096); //analog read from ESP32 max is 4095

        JsonObject data = json_container["data"].to<JsonObject>();

        data["temperature"] = temperature;
        data["humidity"] = humidity;
        data["gas"] = gas;

        if(++tinyml_result_count >= 5){
            tinyml_result_count = 0;
            tinyml_result = random_f(0, 1);
            data["tinyml"]  = tinyml_result;
        }

        String payload;
        serializeJson(json_container, payload);
        size_t payload_length = payload.length();

        if(payload_length <= MAX_PAYLOAD_LENGTH){
            SimpleProtocol_frame transmit_frame = {};
            transmit_frame.msg_id = edge1_msg_id;
            memcpy(&transmit_frame.payload[0], payload.c_str(), payload_length);
            transmit_frame.length = payload_length;
            transmit_frame.crc = 0;

            if(xQueueSend(Receive_Queue, (void *)&transmit_frame, portMAX_DELAY) != pdTRUE){
                Serial.print("[SIM] [EDGE1] Device cannot send telemetry");
            }
            else{
                edge1_msg_id += 2;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void TaskEDGE2(void *pvParameter){
    bool light1 = false;
    bool light2 = false;
    unsigned int fan = 0;
    std::string neo = "#000000";
    static const char *const neo_colors[5] = {
        "#FF0000", // red
        "#00FF00", // green
        "#0000FF", // blue
        "#FFFF00", // yellow
        "#FF00FF"  // magenta
    };

    vTaskDelay(pdMS_TO_TICKS(1000));

    unsigned int light1_timer = random(7, 10) * 1000;
    unsigned int light1_last_timer = 0;
    unsigned int light2_timer = random(7, 10) * 1000;
    unsigned int light2_last_timer = 0;
    unsigned int fan_timer = random(17, 20) * 1000;
    unsigned int fan_last_timer = 0;
    unsigned int neo_timer = random(17, 20) * 1000;
    unsigned int neo_last_timer = 0;

    light1_last_timer = light2_last_timer = fan_last_timer = neo_last_timer = millis();

    //register data keys
    if(!edge2_setup()){
        vTaskDelete(NULL);
        return;
    }

    while(1){

        SimpleProtocol_frame receive_frame = {};
        if(xQueueReceive(Transmit_Queue, (void*)&receive_frame, 1) == pdTRUE){
            JsonDocument receive_json_container;
            DeserializationError error = deserializeJson(
                receive_json_container,
                receive_frame.payload,
                receive_frame.length
            );
            if(!error && receive_json_container.is<JsonObject>()){
                if(receive_json_container["light1"].is<bool>()){
                    light1 = receive_json_container["light1"].as<bool>();
                    Serial.print("[SIM] [EDGE2] Switched light1 to: ");
                    Serial.println(light1 ? "ON" : "OFF");
                    light1_last_timer = millis();
                }

                if(receive_json_container["light2"].is<bool>()){
                    light2 = receive_json_container["light2"].as<bool>();
                    Serial.print("[SIM] [EDGE2] Switched light2 to: ");
                    Serial.println(light2 ? "ON" : "OFF");
                    light2_last_timer = millis();
                }

                if(receive_json_container["fan"].is<unsigned int>()){
                    fan = receive_json_container["fan"].as<unsigned int>();
                    Serial.print("[SIM] [EDGE2] Changed fan speed to: ");
                    Serial.print(fan);
                    Serial.println("");
                    fan_last_timer = millis();
                }

                if(receive_json_container["neo"].is<const char*>()){
                    neo = receive_json_container["neo"].as<std::string>();
                    Serial.print("[SIM] [EDGE2] Changed neo color to: ");
                    Serial.println(neo.c_str());
                    neo_last_timer = millis();
                }
            }
        }

        unsigned int current_time = millis();
        JsonDocument json_container;

        json_container["device_name"] = "EDGE2";
        json_container["data_type"] = "telemetry";

        //usually controlling data keys can be changed by the iot platform or extenally controlled
        if(current_time - light1_last_timer > light1_timer){
            light1_last_timer = current_time;
            light1_timer = random(5, 10) * 1000; //schedule the next time light is controlled externally
            light1 = !light1;
        }

        if(current_time - light2_last_timer > light2_timer){
            light2_last_timer = current_time;
            light2_timer = random(5, 10) * 1000; //schedule the next time light is controlled externally
            light2 = !light2;
        }

        if(current_time - fan_last_timer > fan_timer){
            fan_last_timer = current_time;
            fan_timer = random(10, 20) * 1000; //schedule the next time light is controlled externally
            fan = random(0, 4096);
        }

        if(current_time - neo_last_timer > neo_timer){
            neo_last_timer = current_time;
            neo_timer = random(10, 20) * 1000;
            neo = neo_colors[random(0, 5)];
        }

        JsonObject data = json_container["data"].to<JsonObject>();

        data["light1"] = light1;
        data["light2"] = light2;
        data["fan"] = fan;
        data["neo"] = neo;

        String payload;
        serializeJson(json_container, payload);
        size_t payload_length = payload.length();

        if(payload_length <= MAX_PAYLOAD_LENGTH){
            SimpleProtocol_frame transmit_frame = {};
            transmit_frame.msg_id = edge2_msg_id;
            memcpy(&transmit_frame.payload[0], payload.c_str(), payload_length);
            transmit_frame.length = payload_length;
            transmit_frame.crc = 0;

            if(xQueueSend(Receive_Queue, (void *)&transmit_frame, portMAX_DELAY) != pdTRUE){
                Serial.print("[SIM] EDGE2 Device cannot send telemetry");
            }
            else{
                edge2_msg_id += 2;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
