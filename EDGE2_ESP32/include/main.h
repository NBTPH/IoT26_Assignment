#ifndef MAIN_H
#define MAIN_H

#include <global.h>
#include <string>
#include <freertos/semphr.h>

extern bool light1_state;
extern bool light2_state;
extern unsigned int fan_speed;
extern std::string neo_hex_color;
extern SemaphoreHandle_t state_mutex;

#endif
