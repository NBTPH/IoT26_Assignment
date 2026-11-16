#include "espNOW.h"
// dc:0a:69:c7:e3:cc

//adjust to the MAC address device you want to send data
uint8_t broadcastAddress[6] = {0xA4, 0xCB, 0X8F, 0xF1, 0xF6, 0x04};
// uint8_t broadcastAddress[6] = {0xdc, 0x0a, 0x69, 0xc7, 0xe3, 0xcc}; // esp32 s3
String success;

struct_message  incomingReadings;
struct_message myData;
esp_now_peer_info_t peerInfo = {};

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status){

    Serial.print("\r\nLast Packet Sent Status: \t");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "[SUCCESS] Delivery Success" : "[ERROR] Delivery fail");
    if(status == 0){
        success = "[SUCCESS] Delivery Success.";
    }
    else{
        success = "[ERROR] Delivery fail";
    }

}

void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len){
    if(len != sizeof(incomingReadings)){
        Serial.println("[ERROR] Invalid data size");
        return;
    }

    memcpy(&incomingReadings, incomingData, sizeof(incomingReadings));
    Serial.print("Byte received: ");
    Serial.println(len);
    
    //   Add the incoming value here:
    float incomingFloat = incomingReadings.sensorData;
    Serial.print("[Received] Float: ");
    Serial.println(incomingFloat);
    const char* incomingText = incomingReadings.text;
    Serial.print("[Received] Text: ");
    Serial.println(incomingText);
}

void initESPNOW(){
    WiFi.mode(WIFI_STA);
    
    Serial.print("My MAC: ");
    Serial.println(WiFi.macAddress());

    if(esp_now_init() != ESP_OK){
        Serial.println("[ERROR] Failed to initializing ESP-NOW");
        return;
    }

    // Once ESPNow is successfully Init, we will register for Send CB to
    // get the status of Trasnmitted packet
    esp_now_register_send_cb(esp_now_send_cb_t(onDataSent));
    esp_now_register_recv_cb(esp_now_recv_cb_t(onDataRecv));

    //register peer
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);

    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    // add peer
    if(esp_now_add_peer(&peerInfo) != ESP_OK){
        Serial.println("[ERROR] Failed to add peer");
        return;
    }

    // Register for a callback function that will be called when data is received
    esp_now_register_recv_cb(esp_now_recv_cb_t(onDataRecv));
}

// TESTING FUNCTION
void sendData(){
     myData.sensorData = random(0, 10000) / 100.0f;

    snprintf(myData.text, sizeof(myData.text),
             "Hello from %s", WiFi.macAddress().c_str());

    esp_err_t result = esp_now_send(
        broadcastAddress,
        (uint8_t *)&myData,
        sizeof(myData)
    );

    if (result != ESP_OK) {
        Serial.println("[ERROR] Send request failed");
        return;
    }

    Serial.print("[TRANSMITTED] Float: ");
    Serial.println(myData.sensorData);

    Serial.print("[TRANSMITTED] Text: ");
    Serial.println(myData.text);

}