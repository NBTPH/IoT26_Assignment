#ifndef LED_STATUS_H
#define LED_STATUS_H

#include <global.h>

enum class CollectStatus_t{
    INITIALIZED, //Fast red blink
    PLATFORM_NOT_CONNECTED, // 1Hz red blink (this is either wifi not connected or cannot established connection to platform)
    NONE_DEVICE_CONNECTED, // alternating yellow and blue 1Hz (this is after a connection to platform has been established)
    EDGE1_CONNECTED, //removes yellow from the alternating pattern (so only blue blink 1HZ, again only when connection to platform has been established) 
    EDGE2_CONNECTED, //removes blue from the alternating pattern (so only yellow blink 1HZ, again only when connection to platform has been established)
    NORMAL_FUNCTION, //green 1Hz link (all are connected)
};

extern CollectStatus_t device_status;

void TaskStatusLED(void *pvParameter);

#endif
