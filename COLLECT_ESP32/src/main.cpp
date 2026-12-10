#include <global.h>
#include <BLE_Server.h>
#include <communication.h>
#include <simulation.h>
#include <ArduinoJson.h>
#include <CoreIOT.h>
#include <wifi_credentials.h>
#include <webpage.h>
#include <cstring>

#define LED_PIN 48

// Adafruit_NeoPixel led_pixel(1, LED_PIN);
unsigned int timer = 0;
uint16_t message_id = 0;
bool LED_state = false;
bool updating_telemetry = false;

WiFiClient netClient;
CoreIOT coreiot(netClient);

void onchange_light1(const bool &value);
void onchange_light2(const bool &value);
void onchange_fan(const unsigned int &value);
void onchange_neo(const std::string &value);
static void transmit_control(const JsonDocument &json_container);
void process_register(const JsonDocument &json_payload);
void process_telemetry(const JsonDocument &json_payload);

void setup(){
    //Connects WiFi
    Serial.begin(115200);
    // led_pixel.begin();
    // led_pixel.clear();
    // led_pixel.show();

    pinMode(LED_PIN, OUTPUT);
    randomSeed(analogRead(1));

    // BLE_Init();

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    coreiot.begin();
    Webpage_Init();

    // TaskCommunication owns the queues; the application only sends and receives frames.
    if(xTaskCreate(TaskCommunication, "communication task", 4096, NULL, 3, NULL) != pdPASS){
        Serial.println("[APP] Failed to start communication task");
    }

    // xTaskCreate(TaskSHT35, "SHT35 temp/humi sensor", 2048, NULL, 3, NULL);

    if(xTaskCreate(TaskEDGE1, "Edge device 1 simulation", 4096, NULL, 3, NULL) != pdPASS){
        Serial.println("[APP] Failed to start EDGE1 simulation");
    }
    if(xTaskCreate(TaskEDGE2, "Edge device 2 simulation", 4096, NULL, 3, NULL) != pdPASS){
        Serial.println("[APP] Failed to start EDGE2 simulation");
    }
}

void loop(){
    //library service
    const unsigned int current_timer = millis();
    if(current_timer - timer > 1000){
        timer = current_timer;
        // led_pixel.setPixelColor(0, LED_state ? led_pixel.Color(20, 20, 20) : 0);
        // led_pixel.show();
        // Serial.printf("Set led %s\r\n", LED_state ? "ON" : "OFF");
        digitalWrite(LED_PIN, LED_state);
        LED_state = !LED_state;
    }

    if(WiFi.status() == WL_CONNECTED){
        coreiot.loop();
    }
    Webpage_HandleClient();

    if(Transmit_Queue == NULL || Receive_Queue == NULL){
        delay(10);
        return;
    }

    SimpleProtocol_frame receive_frame = {};
    if(xQueueReceive(Receive_Queue, (void*)&receive_frame, 1) == pdTRUE){
        // Serial.print("[APP] message received: ");
        // Serial.write(receive_frame.payload, receive_frame.length);
        // Serial.println("");

        JsonDocument json_payload;
        DeserializationError error = deserializeJson(json_payload, receive_frame.payload, receive_frame.length);
        if(!error && json_payload.is<JsonObject>() && json_payload["data"].is<JsonObject>()){
            if (json_payload["data_type"] == "register") {
                process_register(json_payload);
            }
            else if (json_payload["data_type"] == "telemetry"){
                process_telemetry(json_payload);
            }
        }
        else{
            Serial.println("[APP] Received invalid json packet");
        }
    }

}

// Register type payload can contain something like:
// "data": {
//     "temperature": ["float", false],
//     "humidity": ["float", false],
//     "gas": ["unsigned int", false],
//     "tinyml": ["float", false]
// }
void process_register(const JsonDocument &json_payload){
    JsonObjectConst data = json_payload["data"].as<JsonObjectConst>();

    //Loops throught each data keys
    for (JsonPairConst key_value: data) {

        //Extract key name
        const char* key_name = key_value.key().c_str();

        //Extract the array
        JsonArrayConst metadata = key_value.value().as<JsonArrayConst>();

        //Check if it's the correct formatting
        if (metadata.size() != 2 || !metadata[0].is<const char*>() || !metadata[1].is<bool>()) {
            return;
        }

        //Extract data type
        const char* data_type = metadata[0].as<const char*>();

        //Extract if this data key is telemetry or a controllable data key
        bool controllable = metadata[1].as<bool>();

        // Serial.printf("Key: %s\n", key_name);
        // Serial.printf("Type: %s\n", data_type);
        // Serial.printf("Controllable: %s\n", controllable ? "true" : "false");

        // CIOT_DataKeyBase *base_key = NULL;
        if (strcmp(data_type, "bool") == 0) {

            std::function<void(const bool&)> callback;
            if(controllable && strcmp(key_name, "light1") == 0){
                callback = onchange_light1;
            }
            else if(controllable && strcmp(key_name, "light2") == 0){
                callback = onchange_light2;
            }
            CIOT_DataKey<bool> key(key_name, false, callback,
            controllable ? CIOT_PublishTarget::ATTRIBUTES : CIOT_PublishTarget::TELEMETRY);
            coreiot.add_key(key);
        }
        else if (strcmp(data_type, "int") == 0){
            CIOT_DataKey<int> key(key_name, 0, NULL,
            controllable ? CIOT_PublishTarget::ATTRIBUTES : CIOT_PublishTarget::TELEMETRY);
            coreiot.add_key(key);
        }
        else if (strcmp(data_type, "unsigned int") == 0){

            std::function<void(const unsigned int&)> callback;
            if(controllable && strcmp(key_name, "fan") == 0){
                callback = onchange_fan;
            }
            CIOT_DataKey<unsigned int> key(key_name, 0, callback,
            controllable ? CIOT_PublishTarget::ATTRIBUTES : CIOT_PublishTarget::TELEMETRY);
            coreiot.add_key(key);
        }
        else if (strcmp(data_type, "float") == 0){
            CIOT_DataKey<float> key(key_name, 0, NULL,
            controllable ? CIOT_PublishTarget::ATTRIBUTES : CIOT_PublishTarget::TELEMETRY);
            coreiot.add_key(key);
        }
        else if (strcmp(data_type, "double") == 0){
            CIOT_DataKey<double> key(key_name, 0, NULL,
            controllable ? CIOT_PublishTarget::ATTRIBUTES : CIOT_PublishTarget::TELEMETRY);
            coreiot.add_key(key);
        }
        else if (strcmp(data_type, "string") == 0){
            std::function<void(const std::string&)> callback;
            if(controllable && strcmp(key_name, "neo") == 0){
                callback = onchange_neo;
            }
            CIOT_DataKey<std::string> key(key_name, "", callback,
            controllable ? CIOT_PublishTarget::ATTRIBUTES : CIOT_PublishTarget::TELEMETRY);
            coreiot.add_key(key);
        }
    }
}

// Telemetry type payload can contain something like:
// "device_name": "EDGE1",
// "data_type": "telemetry",
// "data": {
//     "temperature": 27.5,
//     "humidity": 78.2,
//     "gas": 2048
// }
void process_telemetry(const JsonDocument &json_payload){
    JsonObjectConst data = json_payload["data"].as<JsonObjectConst>();
    updating_telemetry = true;

    //Loops throught each data keys
    for (JsonPairConst key_value: data) {

        //Extract key name
        const char* key_name = key_value.key().c_str();

        // CoreIOT templates require a concrete supported C++ type.
        // write_key() also returns false for an unchanged value.
        bool accepted = false;
        if((strcmp(key_name, "temperature") == 0 || strcmp(key_name, "humidity") == 0 || strcmp(key_name, "tinyml") == 0) && key_value.value().is<float>()){
            float previous = 0;
            const float value = key_value.value().as<float>();
            accepted = coreiot.read_key(key_name, previous) && (previous == value || coreiot.write_key(key_name, value));
        }
        else if((strcmp(key_name, "gas") == 0 || strcmp(key_name, "fan") == 0) && key_value.value().is<unsigned int>()){
            unsigned int previous = 0;
            const unsigned int value = key_value.value().as<unsigned int>();
            accepted = coreiot.read_key(key_name, previous) && (previous == value || coreiot.write_key(key_name, value));
        }
        else if((strcmp(key_name, "light1") == 0 || strcmp(key_name, "light2") == 0) && key_value.value().is<bool>()){
            bool previous = false;
            const bool value = key_value.value().as<bool>();
            accepted = coreiot.read_key(key_name, previous) && (previous == value || coreiot.write_key(key_name, value));
        }
        else if(strcmp(key_name, "neo") == 0 && key_value.value().is<const char*>()){
            std::string previous = "";
            const std::string value = key_value.value().as<std::string>();
            accepted = coreiot.read_key(key_name, previous) && (previous == value || coreiot.write_key(key_name, value));
        }

        if(!accepted){
            Serial.print("[APP] [ERROR] Cannot write key ");
            Serial.printf("%s", key_name);
            Serial.print(" with value ");
            serializeJson(key_value.value(), Serial);
            Serial.println("");
        }

        // Serial.printf("Key: %s\n", key_name);
        // Serial.printf("Type: %s\n", data_type);
        // Serial.printf("Controllable: %s\n", controllable ? "true" : "false");
    }
    updating_telemetry = false;
}

void onchange_light1(const bool &value){
    JsonDocument json_container;
    json_container["light1"] = value;
    transmit_control(json_container);
}

void onchange_light2(const bool &value){
    JsonDocument json_container;
    json_container["light2"] = value;
    transmit_control(json_container);
}

void onchange_fan(const unsigned int &value){
    JsonDocument json_container;
    json_container["fan"] = value;
    transmit_control(json_container);
}

void onchange_neo(const std::string &value){
    JsonDocument json_container;
    json_container["neo"] = value;
    transmit_control(json_container);
}

static void transmit_control(const JsonDocument &json_container){
    //Check if the changes comes from edge device or the platform, if it comes from edge then we do not need to send update back
    if(updating_telemetry || Transmit_Queue == NULL){
        return;
    }

    String payload;
    serializeJson(json_container, payload);
    size_t payload_length = payload.length();

    if(payload_length <= MAX_PAYLOAD_LENGTH){
        SimpleProtocol_frame transmit_control_frame = {};
        transmit_control_frame.msg_id = message_id;
        memcpy(&transmit_control_frame.payload[0], payload.c_str(), payload_length);
        transmit_control_frame.length = payload_length;
        transmit_control_frame.crc = 0;

        if(xQueueSend(Transmit_Queue, (void *)&transmit_control_frame, pdMS_TO_TICKS(5)) == pdTRUE){
            message_id++;
        }
        else{
            Serial.println("[APP] Control queue full; command discarded");
        }
    }
}
