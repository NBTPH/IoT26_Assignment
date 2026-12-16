#include <global.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>
#include <cctype>
#include <cstdlib>
#include <cstring>

#include <main.h>
#include <telemetry.h>
#include <simulation.h>
#include <button.h>
#include <communication.h>
#include <esp_now_transport.h>

// Supply hardware pins through board build flags when the controls are wired.

Adafruit_NeoPixel onboard_neo(1, NEO_ONBOARD_PIN);
Adafruit_NeoPixel module_neo(4, NEO_MODULE_PIN);
unsigned int blinky_timer = 0;
bool LED_state = false;

bool light1_state = false;
bool light2_state = false;
unsigned int new_fan_speed = 0;
unsigned int fan_speed = 0;
unsigned int last_adc = 0; //this is to differentiate if adc has been adjusted after platform adjust it
std::string neo_hex_color = "#000000";
SemaphoreHandle_t state_mutex = NULL;

void led_module(uint8_t led_num, bool state){
    static uint8_t module_state = 0;
    switch(led_num){
        case 1:
            module_state = state ? (module_state | 1U) : (module_state & (~1U));
            break;
        case 2:
            module_state = state ? (module_state | (1U << 1)) : (module_state & (~(1U << 1)));
            break;
        default:
            return;
    }
    module_neo.setPixelColor(0, (module_state & 1U) ? module_neo.Color(255, 255, 255) : module_neo.Color(0, 0, 0));
    module_neo.setPixelColor(2, ((module_state >> 1) & 1U) ? module_neo.Color(255, 255, 255) : module_neo.Color(0, 0, 0));
    module_neo.show();
    // digitalWrite(LIGHT1_PIN, (module_state & 1U));
    // digitalWrite(LIGHT2_PIN, ((module_state >> 1) & 1U));
}

void neo_led(const std::string neo_hex_color){
    if(neo_hex_color.size() != 7 || neo_hex_color[0] != '#'){
        return;
    }
    for(size_t i = 1; i < neo_hex_color.size(); ++i){
        if(!std::isxdigit(static_cast<unsigned char>(neo_hex_color[i]))){
            return;
        }
    }

    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    const unsigned long rgb = std::strtoul(neo_hex_color.c_str() + 1, nullptr, 16);
    r = static_cast<uint8_t>((rgb >> 16) & 0xFF);
    g = static_cast<uint8_t>((rgb >> 8) & 0xFF);
    b = static_cast<uint8_t>(rgb & 0xFF);

    onboard_neo.setPixelColor(0, onboard_neo.Color(r, g, b));
    onboard_neo.show();
}

unsigned int last_log_print = 0;

void logs(){
    unsigned int current_time = millis();
    if(current_time - last_log_print < 1000){
        return;
    }

    last_log_print = current_time;

    Serial.printf("[EDGE2] Current state:\r\n"
                  "- Light 1: %s\r\n"
                  "- Light 2: %s\r\n"
                  "- Fan speed: %u\r\n"
                  "- Neo RGB color: %s\r\n",
                  light1_state ? "ON" : "OFF",
                  light2_state ? "ON" : "OFF",
                  fan_speed,
                  neo_hex_color.c_str());
}

void setup(){
    //Connects WiFi
    Serial.begin(115200);
    onboard_neo.begin();
    onboard_neo.clear();
    onboard_neo.show();

    module_neo.begin();
    module_neo.clear();
    module_neo.show();

    pinMode(ONBOARD_LED_PIN, OUTPUT);
    // pinMode(LIGHT1_PIN, OUTPUT);
    // pinMode(LIGHT2_PIN, OUTPUT);
    pinMode(FAN_PIN, OUTPUT);

    pinMode(LIGHT1_BUTTON_PIN, INPUT);
    pinMode(LIGHT2_BUTTON_PIN, INPUT);
    analogReadResolution(12);

    add_button(LIGHT1_BUTTON_PIN);
    add_button(LIGHT2_BUTTON_PIN);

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

    // if(xTaskCreate(TaskSimulation, "simulation task", 4096, NULL, 1, NULL) != pdPASS){
    //     Serial.println("[APP] Failed to start telemetry task");
    // }

    if(xTaskCreate(TaskButtonDebounce, "button task", 4096, NULL, 1, NULL) != pdPASS){
        Serial.println("[APP] Failed to start telemetry task");
    }

    vTaskDelay(2000);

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
                led_module(1, light1_state);
            }

            if(receive_json_container["light2"].is<bool>()){
                light2_state = receive_json_container["light2"].as<bool>();
                led_module(2, light2_state);
            }

            if(receive_json_container["neo"].is<const char*>()){
                neo_hex_color_set = receive_json_container["neo"].as<std::string>();
                bool valid_color = neo_hex_color_set.size() == 7 && neo_hex_color_set[0] == '#';
                for(size_t i = 1; valid_color && i < neo_hex_color_set.size(); ++i){
                    valid_color = std::isxdigit(static_cast<unsigned char>(neo_hex_color_set[i])) != 0;
                }
                if(valid_color && neo_hex_color != neo_hex_color_set){
                    neo_hex_color = neo_hex_color_set;
                    neo_led(neo_hex_color);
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
    const unsigned int adc_difference = adc_fan_control >= last_adc ? adc_fan_control - last_adc : last_adc - adc_fan_control;
    if(adc_difference > 50){ //Only accept ADC changes greater than 20 counts.
        last_adc = adc_fan_control;
        new_fan_speed = adc_fan_control;
    }
    else if(received_platform_fan_control){
        new_fan_speed = platform_fan_control;
    }

    //Assign all controls output here
    xSemaphoreTake(state_mutex, portMAX_DELAY);
    if(light1_pushed){
        light1_state = !light1_state;
        led_module(1, light1_state);
    }   
    if(light2_pushed){
        light2_state = !light2_state;
        led_module(2, light2_state);
    }
    fan_speed = new_fan_speed;
    //TODO: Implements output controls here
    analogWrite(FAN_PIN, (int)fan_speed);
    xSemaphoreGive(state_mutex);

    logs();
}
