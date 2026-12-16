#ifndef ESP_NOW_H
#define ESP_NOW_H

#include <global.h>

#include <stdio.h>
#include <WiFi.h>
#include <esp_now.h>

// change address to your ESP32 MAC ADDRESS here!!!
extern uint8_t broadcastAddress[6];

extern String success;

struct CommunicationContext;
extern CommunicationContext espnow_communication_context;

typedef struct {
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
// int recvData(uint8_t *p_buffer, size_t max_length);

#endif
