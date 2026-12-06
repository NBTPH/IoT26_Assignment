#include <global.h>
#include <SHT35.h>
#include <tinyml.h>
#include <MQ2.h>
#include <communication.h>
#include <ArduinoJson.h>

// Adafruit_NeoPixel led_pixel(1, LED_PIN);
uint16_t edge1_msg_id = 1; //Odd message id, ensures that it doesn't clash with EDGE2 message id
unsigned int blinky_timer = 0;
bool LED_state = false;
bool registration_queued = false;

TempHumiSensor SHT35_result = {0, 0};
uint16_t MQ2_result = 0;
float TinyML_result = 0;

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

        if(Transmit_Queue != NULL &&
           xQueueSend(Transmit_Queue, (void *)&transmit_frame, pdMS_TO_TICKS(5)) == pdTRUE){
            edge1_msg_id += 2;
            return true;
        }
    }

    Serial.print("[SIM] EDGE1 Device cannot register data keys");
    return false;
}

void setup(){
    Serial.begin(115200);

#ifdef LED_PIN
    pinMode(LED_PIN, OUTPUT);
#endif

    if(xTaskCreate(TaskCommunication, "communication task", 4096, NULL, 3, NULL) != pdPASS){
        Serial.println("[APP] Failed to start communication task");
    }

    // xTaskCreate(TaskSHT35, "SHT35 temp/humi sensor", 2048, NULL, 3, NULL);

    // loop() queues registration once TaskCommunication has created its queues.
}

void loop(){
    //library service
    const unsigned int current_timer = millis();
    if(current_timer - blinky_timer > 1000){
        blinky_timer = current_timer;
        // led_pixel.setPixelColor(0, LED_state ? led_pixel.Color(20, 20, 20) : 0);
        // led_pixel.show();
        // Serial.printf("Set led %s\r\n", LED_state ? "ON" : "OFF");
#ifdef LED_PIN
        digitalWrite(LED_PIN, LED_state);
#endif
        LED_state = !LED_state;
    }

    if(Transmit_Queue == NULL){
        delay(10);
        return;
    }
    if(!registration_queued){
        registration_queued = edge1_setup();
        delay(10);
        return;
    }

    // Sensor tasks may not be started yet. Consume the latest available samples.
    if(SHT35_result_queue != NULL){
        while(xQueueReceive(SHT35_result_queue, &SHT35_result, 0) == pdTRUE){}
    }
    //Receive MQ2 result
    if(MQ2_result_queue != NULL){
        while(xQueueReceive(MQ2_result_queue, &MQ2_result, 0) == pdTRUE){}
    }
    //Receive TinyML result, because tinyml frequency is significantly lower than other sensor read
    //send it only when a new sample is available (including a valid zero).
    float temp_tinyml_result = TinyML_result;
    bool tinyml_received = false;
    if(TinyML_result_queue != NULL){
        while(xQueueReceive(TinyML_result_queue, &temp_tinyml_result, 0) == pdTRUE){
            tinyml_received = true;
        }
    }

    JsonDocument json_container;

    json_container["device_name"] = "EDGE1";
    json_container["data_type"] = "telemetry";

    JsonObject data = json_container["data"].to<JsonObject>();

    data["temperature"] = SHT35_result.temperature;
    data["humidity"] = SHT35_result.humidity;
    data["gas"] = MQ2_result;

    if(tinyml_received){
        TinyML_result = temp_tinyml_result;
        data["tinyml"]  = TinyML_result;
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

        if(xQueueSend(Transmit_Queue, (void *)&transmit_frame, pdMS_TO_TICKS(5)) != pdTRUE){
            Serial.print("[SIM] [EDGE1] Device cannot send telemetry");
        }
        else{
            edge1_msg_id += 2;
        }
    }

    //Send telemetry every 1s
    vTaskDelay(pdMS_TO_TICKS(1000));
}
