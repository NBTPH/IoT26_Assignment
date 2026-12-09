#include <simulation.h>
#include <button.h>
#include <main.h>

volatile unsigned int sim_adc = 0;

namespace {

constexpr unsigned long BUTTON_PULSE_MS = 1000;
constexpr unsigned long LIGHT1_INTERVAL_MIN_MS = 20000;
constexpr unsigned long LIGHT1_INTERVAL_MAX_MS = 25000;
constexpr unsigned long LIGHT2_INTERVAL_MIN_MS = 25000;
constexpr unsigned long LIGHT2_INTERVAL_MAX_MS = 30000;
constexpr unsigned long ADC_PERIOD_MS = 10000;
constexpr unsigned long ADC_UPDATE_INTERVAL_MS = 1000;
constexpr unsigned int ADC_MAX = 4095;

struct SimulatedButton {
    unsigned int pin;
    unsigned long next_press;
    unsigned long release_at;
    bool pressed;
};

bool time_reached(unsigned long now, unsigned long target){
    return static_cast<long>(now - target) >= 0;
}

bool queue_button_event(unsigned int pin, bool pressed){
    if(Button_Read_Queue == NULL){
        return false;
    }

    ButtonState event = {};
    event.pin = pin;
    event.state = pressed;
    return xQueueSend(Button_Read_Queue, &event, 0) == pdTRUE;
}

void update_button(SimulatedButton &button, unsigned long now,
                   unsigned long interval_min, unsigned long interval_max){
    if(!button.pressed){
        if(time_reached(now, button.next_press) &&
           queue_button_event(button.pin, true)){
            button.pressed = true;
            button.release_at = now + BUTTON_PULSE_MS;
        }
        return;
    }

    if(time_reached(now, button.release_at) &&
       queue_button_event(button.pin, false)){
        button.pressed = false;
        button.next_press = now + random(interval_min, interval_max + 1);
    }
}

void update_simulated_adc(unsigned long now){
    const unsigned long phase = now % ADC_PERIOD_MS;
    if(phase <= ADC_PERIOD_MS / 2){
        sim_adc = static_cast<unsigned int>(
            (phase * ADC_MAX) / (ADC_PERIOD_MS / 2)
        );
    }
    else{
        sim_adc = static_cast<unsigned int>(
            ((ADC_PERIOD_MS - phase) * ADC_MAX) / (ADC_PERIOD_MS / 2)
        );
    }
}

}

void TaskSimulation(void *pvParameter){
    vTaskDelay(3000);

    randomSeed(static_cast<unsigned long>(micros()));

    const unsigned long start_time = millis();
    SimulatedButton light1 = {
        static_cast<unsigned int>(LIGHT1_BUTTON_PIN),
        start_time + random(LIGHT1_INTERVAL_MIN_MS, LIGHT1_INTERVAL_MAX_MS + 1),
        0,
        false
    };
    SimulatedButton light2 = {
        static_cast<unsigned int>(LIGHT2_BUTTON_PIN),
        start_time + random(LIGHT2_INTERVAL_MIN_MS, LIGHT2_INTERVAL_MAX_MS + 1),
        0,
        false
    };
    unsigned long last_adc_update = start_time;
    update_simulated_adc(start_time);

    while(1){
        const unsigned long current_time = millis();

        update_button(
            light1,
            current_time,
            LIGHT1_INTERVAL_MIN_MS,
            LIGHT1_INTERVAL_MAX_MS
        );
        update_button(
            light2,
            current_time,
            LIGHT2_INTERVAL_MIN_MS,
            LIGHT2_INTERVAL_MAX_MS
        );
        if(current_time - last_adc_update >= ADC_UPDATE_INTERVAL_MS){
            last_adc_update = current_time;
            update_simulated_adc(current_time);
        }

        //neo control is controlled from the platform so no need to be implemented here

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
