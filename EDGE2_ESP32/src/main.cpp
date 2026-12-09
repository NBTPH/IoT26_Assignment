#include <global.h>
#include <communication.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>
#include <main.h>
#include <telemetry.h>
#include <simulation.h>
#include <button.h>
#include <cctype>
#include <cstring>

// Supply hardware pins through board build flags when the controls are wired.


Adafruit_NeoPixel led_pixel(1, NEO_PIN);
unsigned int blinky_timer = 0;
bool LED_state = false;

bool light1_state = false;
bool light2_state = false;
float new_fan_speed = 0;
float fan_speed = 0;
unsigned int last_adc = 0; //this is to differentiate if adc has been adjusted after platform adjust it
std::string neo_hex_color = "#000000";
SemaphoreHandle_t state_mutex = NULL;

void setup(){
    //Connects WiFi
    Serial.begin(115200);
    led_pixel.begin();
    led_pixel.clear();
    led_pixel.show();

    pinMode(ONBOARD_LED_PIN, OUTPUT);

    // BLE_Init();

    state_mutex = xSemaphoreCreateMutex();
    if(state_mutex == NULL){
        Serial.println("[APP] Failed to create state mutex");
        return;
    }
    if(xTaskCreate(TaskCommunication, "communication task", 4096, NULL, 3, NULL) != pdPASS){
        Serial.println("[APP] Failed to start communication task");
        return;
    }
    if(xTaskCreate(TaskTelemetry, "telemetry task", 4096, NULL, 1, NULL) != pdPASS){
        Serial.println("[APP] Failed to start telemetry task");
    }

    if(xTaskCreate(TaskSimulation, "simulation task", 4096, NULL, 1, NULL) != pdPASS){
        Serial.println("[APP] Failed to start telemetry task");
    }

    // xTaskCreate(TaskSHT35, "SHT35 temp/humi sensor", 2048, NULL, 3, NULL);
}

void loop(){
    //library service
    const unsigned int current_timer = millis();
    if(current_timer - blinky_timer > 1000){
        blinky_timer = current_timer;
        digitalWrite(ONBOARD_LED_PIN, LED_state);
        LED_state = !LED_state;
    }

    bool light1_pushed = false;
    bool light2_pushed = false;
    std::string neo_hex_color_set;

    if(Receive_Queue == NULL || state_mutex == NULL){
        delay(10);
        return;
    }
    

    unsigned int platform_fan_control = 0;
    bool received_platform_fan_control = false;

    //Evaluate controls from platform first, then external controls later because external controls will be high prioritized to assign
    SimpleProtocol_frame receive_frame = {};
    if(xQueueReceive(Receive_Queue, (void*)&receive_frame, 1) == pdTRUE){
        JsonDocument receive_json_container;
        DeserializationError error = deserializeJson(
            receive_json_container,
            receive_frame.payload,
            receive_frame.length
        );
        if(!error && receive_json_container.is<JsonObject>()){
            // Commands are absolute values. Repeating a command must not toggle a light.
            xSemaphoreTake(state_mutex, portMAX_DELAY);

            //Because platform control is a switch and not a button, assign the LED state directly
            if(receive_json_container["light1"].is<bool>()){ //
                light1_state = receive_json_container["light1"].as<bool>();
            }

            if(receive_json_container["light2"].is<bool>()){
                light2_state = receive_json_container["light2"].as<bool>();
            }

            if(receive_json_container["neo"].is<const char*>()){
                neo_hex_color_set = receive_json_container["neo"].as<std::string>();
                bool valid_color = neo_hex_color_set.size() == 7 && neo_hex_color_set[0] == '#';
                for(size_t i = 1; valid_color && i < neo_hex_color_set.size(); ++i){
                    valid_color = std::isxdigit(static_cast<unsigned char>(neo_hex_color_set[i])) != 0;
                }
                if(valid_color && neo_hex_color != neo_hex_color_set){
                    neo_hex_color = neo_hex_color_set;
                    //TODO: Implements output controls here, neo led can only be controled from platform
                }
                else if(!valid_color){
                    Serial.println("[APP] Invalid neo color; expected #RRGGBB");
                }
            }
            xSemaphoreGive(state_mutex);

            if(receive_json_container["fan"].is<unsigned int>()){
                platform_fan_control = receive_json_container["fan"].as<unsigned int>();
                received_platform_fan_control = true;
            }
        }
        else{
            Serial.println("[APP] Received invalid control JSON");
        }
    }

    ButtonState button_change;
    if(Button_Read_Queue != NULL && xQueueReceive(Button_Read_Queue, (void*)&button_change, 1) == pdTRUE){
        switch(button_change.pin){
            case LIGHT1_BUTTON_PIN:
                light1_pushed = button_change.state;
                break;
            case LIGHT2_BUTTON_PIN:
                light2_pushed = button_change.state;
                break;
        }
    }

    unsigned int adc_fan_control = 0;
    if(SIMULATION_DATA){
        adc_fan_control = sim_adc;
    }
    else{
        adc_fan_control = analogRead(FAN_ADJUST_PIN);
    }

    //ADC controls take the priority first
    const unsigned int adc_difference = adc_fan_control >= last_adc
        ? adc_fan_control - last_adc
        : last_adc - adc_fan_control;
    if(adc_difference > 10){ //to avoid ADC noise, only take in when it has a difference of more than 10
        last_adc = adc_fan_control;
        new_fan_speed =  (float)adc_fan_control;
    }
    else if(received_platform_fan_control){
        new_fan_speed =  (float)platform_fan_control;
    }

    //Assign all controls output here
    xSemaphoreTake(state_mutex, portMAX_DELAY);
    if(light1_pushed){
        light1_state = !light1_state;
        //TODO: Implements output controls here
    }   
    if(light2_pushed){
        light2_state = !light2_state;
        //TODO: Implements output controls here
    }
    fan_speed += (new_fan_speed - fan_speed) * 0.5; //gradual update to smooth the controls output
    //TODO: Implements output controls here
    xSemaphoreGive(state_mutex);
}
