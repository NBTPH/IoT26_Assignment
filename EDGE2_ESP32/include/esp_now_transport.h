#ifndef PROJECT_ESP_NOW_TRANSPORT_H
#define PROJECT_ESP_NOW_TRANSPORT_H

#include <stdio.h>
#include <esp_now.h>
#include <WiFi.h>

#include <string.h>

// change address to your esp32 MAC ADDRESS here!!!
extern uint8_t broadcastAddress[6];

extern String success;

typedef struct{
    float sensorData;
    char text[32];
    
} struct_message;

extern struct_message incomingReadings;
extern struct_message myData;
extern esp_now_peer_info_t peerInfo;

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status);
void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len);

void initESPNOW();
bool sendData(uint8_t *p_data, size_t length);
int recvData(uint8_t *p_buffer, size_t max_length);

#endif
