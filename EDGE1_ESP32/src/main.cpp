#include <global.h>
#include <SHT35.h>
#include <tinyml.h>
#include <MQ2.h>
#include <ble_server.h>
#include <communication.h>
#include <ArduinoJson.h>
#include <freertos/semphr.h>

#define RANDOM_SEED 26
// #define LED_PIN 48

const bool ble_enable = true; // Set true to enable BLE registration and telemetry transmission.

// Adafruit_NeoPixel led_pixel(1, LED_PIN);
uint16_t edge1_msg_id = 1; //Odd message id, ensures that it doesn't clash with EDGE2 message id
unsigned int blinky_timer = 0;
bool LED_state = false;
bool registration_queued = false;

TempHumiSensor SHT35_result = {0, 0};
uint16_t MQ2_result = 0;
float TinyML_result = 0;
static SemaphoreHandle_t state_mutex = NULL;
unsigned int last_log_print = 0;

void logs(){
    const unsigned int current_time = millis();
    if(current_time - last_log_print < 1000){
        return;
    }
    if(state_mutex == NULL || xSemaphoreTake(state_mutex, portMAX_DELAY) != pdTRUE){
        return;
    }

    last_log_print = current_time;

    Serial.println("[EDGE1] Current state:");
    Serial.printf("- Temperature: %.2f\r\n", SHT35_result.temperature);
    Serial.printf("- Humidity: %.2f\r\n", SHT35_result.humidity);
    Serial.printf("- Gas (MQ2): %u\r\n", static_cast<unsigned int>(MQ2_result));
    Serial.printf("- TinyML: %.2f\r\n", TinyML_result);
    xSemaphoreGive(state_mutex);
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

    state_mutex = xSemaphoreCreateMutex();
    pinMode(LED_PIN, OUTPUT);


    // if(xTaskCreate(TaskCommunication, "communication task", 4096, NULL, 3, NULL) != pdPASS){
    //     Serial.println("[APP] Failed to start communication task");
    // }
    if(ble_enable){
        xTaskCreate(TaskCommunication, "communication task", 4096, NULL, 3, NULL);
    }
    xTaskCreate(TaskSHT35, "SHT35 temp/humi sensor", 2048, NULL, 3, NULL);
    xTaskCreate(TaskMQ2, "MQ2 gas sensor", 2048, NULL, 3, NULL);
    xTaskCreate(TaskTinyML, "SHT35 temp/humi sensor", 2048, NULL, 3, NULL);

    // loop() queues registration once per BLE connection after subscription.
}

void loop(){
    //library service
    const unsigned int current_timer = millis();
    if(current_timer - blinky_timer > 1000){
        blinky_timer = current_timer;
        // led_pixel.setPixelColor(0, LED_state ? led_pixel.Color(20, 20, 20) : 0);
        // led_pixel.show();
        // Serial.printf("Set led %s\r\n", LED_state ? "ON" : "OFF");
        digitalWrite(LED_PIN, LED_state);
        LED_state = !LED_state;
    }

    if(state_mutex == NULL){
        delay(10);
        return;
    }
    if(ble_enable){
        if(Transmit_Queue == NULL){
            delay(10);
            return;
        }
        if(!deviceConnect){
            registration_queued = false;
            delay(10);
            return;
        }
        if(ble_registration_pending.exchange(false)){
            registration_queued = false;
        }
        if(!registration_queued){
            if(!ble_notifications_enabled){
                delay(10);
                return;
            }
            registration_queued = edge1_setup();
            delay(10);
            return;
        }
    }

    xSemaphoreTake(state_mutex, portMAX_DELAY);

    // Sensor tasks may not be started yet. Consume the latest available samples.
    if(SHT35_result_queue != NULL){
        // while(xQueueReceive(SHT35_result_queue, &SHT35_result, 0) == pdTRUE){}
        xQueueReceive(SHT35_result_queue, &SHT35_result, 1);
    }
    //Receive MQ2 result
    if(MQ2_result_queue != NULL){
        // while(xQueueReceive(MQ2_result_queue, &MQ2_result, 0) == pdTRUE){}
        xQueueReceive(MQ2_result_queue, &MQ2_result, 1);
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

    setInput(SHT35_result.temperature, SHT35_result.humidity);

    if(tinyml_received){
        TinyML_result = temp_tinyml_result;
        data["tinyml"]  = TinyML_result;
    }
    xSemaphoreGive(state_mutex);

    String payload;
    serializeJson(json_container, payload);
    size_t payload_length = payload.length();

    if(ble_enable && payload_length <= MAX_PAYLOAD_LENGTH){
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
    logs();
    vTaskDelay(1000);
}
