#include <CIOT_Debug.h>
#include <Arduino.h>

int CIOT_printf(int level, const char* format, ...) {
    if (level > DEBUG_LEVEL || format == nullptr) {
        return 0;
    }

    va_list args;
    va_start(args, format);
    int size = vsnprintf(nullptr, 0, format, args);
    va_end(args);

    if (size < 0) {
        return -1;
    }

    char* buffer = static_cast<char*>(malloc(static_cast<size_t>(size) + 1));
    if (buffer == nullptr) {
        return -1;
    }

    va_start(args, format);
    vsnprintf(buffer, static_cast<size_t>(size) + 1, format, args);
    va_end(args);

    CIOT_DBSerial.printf("%s", buffer);
    free(buffer);

    return size;
}