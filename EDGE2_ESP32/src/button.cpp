#include <button.h>
#include <vector>

#define DEBOUNCE_SAMPLE_INTERVAL_MS 10
#define DEBOUNCE_COUNT_THRESHOLD    10
#define PUSH_POLARITY LOW

typedef struct{
    ButtonState last_state;
    uint8_t debounce_count;
}ButtonContext;

std::vector<ButtonContext> button_context_list;

QueueHandle_t Button_Read_Queue = NULL;

void TaskButtonDebounce(void *pvParameter){
    Button_Read_Queue = xQueueCreate(5, sizeof(ButtonState));
    if(Button_Read_Queue == NULL){
        Serial.println("[BUTTON] Failed to create button queue");
        vTaskDelete(NULL);
        return;
    }
    TickType_t xLastWake = xTaskGetTickCount();

    while(1){
        //Loops throught the whole list
        for(ButtonContext &button_ctx : button_context_list){
            //Check if raw state is different from last state
            bool raw_state = digitalRead(button_ctx.last_state.pin) == PUSH_POLARITY;
            if(raw_state != button_ctx.last_state.state){
                //Accumulate consecutive count
                if(button_ctx.debounce_count < DEBOUNCE_COUNT_THRESHOLD){
                    button_ctx.debounce_count++;
                }

                //If count reached the threshold, register the press and push to queue
                if(button_ctx.debounce_count == DEBOUNCE_COUNT_THRESHOLD){
                    ButtonState new_state = button_ctx.last_state;
                    new_state.state = raw_state;
                    
                    if(xQueueSend(Button_Read_Queue, &new_state, 0) == pdTRUE){
                        //Only update and reset state in context list when state is sent successfully
                        //This is for retry while the input stays stable.
                        button_ctx.last_state = new_state;
                        button_ctx.debounce_count = 0;
                    }
                }
            }
            else{
                button_ctx.debounce_count = 0;
            }
        }

        vTaskDelayUntil(&xLastWake, pdMS_TO_TICKS(DEBOUNCE_SAMPLE_INTERVAL_MS));
    }
}

bool add_button(unsigned int pin){
    for(const ButtonContext &button_ctx : button_context_list){
        if(pin == button_ctx.last_state.pin){
            return false;
        }
    }
    ButtonContext button_add = {};
    button_add.last_state.pin = pin;
    button_context_list.push_back(button_add);
    return true;
}

void remove_button(unsigned int pin){
    for(auto it = button_context_list.begin(); it != button_context_list.end(); ++it){
        if(pin == it->last_state.pin){
            button_context_list.erase(it);
            return;
        }
    }
}
