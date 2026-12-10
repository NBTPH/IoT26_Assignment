#ifndef MAIN_H
#define MAIN_H

#include <global.h>
#include <string>
#include <freertos/semphr.h>

#define ONBOARD_LED_PIN -1
#define LIGHT1_PIN -1
#define LIGHT2_PIN -1
#define FAN_PIN -1
#define NEO_PIN -1

#define LIGHT1_BUTTON_PIN -1
#define LIGHT2_BUTTON_PIN -1
#define FAN_ADJUST_PIN -1

extern bool light1_state;
extern bool light2_state;
extern unsigned int fan_speed;
extern std::string neo_hex_color;
extern SemaphoreHandle_t state_mutex;

#endif
