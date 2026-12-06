#ifndef BUTTON_H
#define BUTTON_H

#include <global.h>
#include <freertos/queue.h>

typedef struct{
    unsigned int pin;
    bool state; // true = pressed, false = released
}ButtonState;

extern QueueHandle_t Button_Read_Queue;

void TaskButtonDebounce(void *pvParameter);

// Configure each pin's input/pull-up mode in the application.
// Add/remove buttons only while TaskButtonDebounce is stopped.
bool add_button(unsigned int pin);
void remove_button(unsigned int pin);

#endif
