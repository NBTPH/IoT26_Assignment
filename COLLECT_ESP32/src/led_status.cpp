#include <led_status.h>
#if defined(NEO_PIN) && NEO_PIN >= 0
#include <Adafruit_NeoPixel.h>
#endif

CollectStatus_t device_status = CollectStatus_t::INITIALIZED;

void TaskStatusLED(void *pvParameter){
    if(NEO_PIN < 0){
        vTaskDelete(NULL);
        return;
    }

    Adafruit_NeoPixel neo(1, NEO_PIN);
    neo.begin();
    bool phase = true;

    while(1){
        uint32_t color = 0;
        uint32_t interval_ms = 1000;

        switch(device_status){
            case CollectStatus_t::INITIALIZED:
                color = neo.Color(255, 0, 0);
                interval_ms = 200;
                break;
            case CollectStatus_t::PLATFORM_NOT_CONNECTED:
                color = phase ? neo.Color(255, 0, 0) : 0;
                break;
            case CollectStatus_t::NONE_DEVICE_CONNECTED:
                color = phase ? neo.Color(255, 255, 0) : neo.Color(0, 0, 255);
                break;
            case CollectStatus_t::EDGE1_CONNECTED:
                color = phase ? 0 : neo.Color(0, 0, 255);
                break;
            case CollectStatus_t::EDGE2_CONNECTED:
                color = phase ? neo.Color(255, 255, 0) : 0;
                break;
            case CollectStatus_t::NORMAL_FUNCTION:
                color = phase ? neo.Color(0, 255, 0) : 0;
                break;
        }

        neo.setPixelColor(0, color);
        neo.show();
        phase = !phase;
        vTaskDelay(pdMS_TO_TICKS(interval_ms));
    }
}
