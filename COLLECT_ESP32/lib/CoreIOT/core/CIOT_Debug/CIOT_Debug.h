#ifndef _CIOT_DEBUG_H_
#define _CIOT_DEBUG_H_

#include <configs.h>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

#define CIOT_DBSerial Serial //change which serial port to use accordingly

int CIOT_printf(int level, const char* format, ...);

#define CORE_IOT_PRINTF(level, tag, fmt, ...) CIOT_printf(level, "[%s] " fmt "\r\n", tag, ##__VA_ARGS__)

#define CORE_IOT_DEBUG(fmt, ...) CORE_IOT_PRINTF(1, "CoreIOT", fmt, ##__VA_ARGS__)

#define CIOT_MQTT_DEBUG(fmt, ...) CORE_IOT_PRINTF(2, "CIOT_MQTT", fmt, ##__VA_ARGS__)

#define CIOT_DATAKEY_DEBUG(fmt, ...) CORE_IOT_PRINTF(2, "CIOT_DATAKEY", fmt, ##__VA_ARGS__)

#endif