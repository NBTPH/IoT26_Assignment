#include "ble_server.h"
#include <Arduino.h>
#include <BLE2902.h>
#include <string.h>
#define bleServername "Yolo Uno ESP32 S3"

BLECharacteristic *pCharacteristics = nullptr;
volatile bool deviceConnect=false;

void MyServerCallbacks::onConnect(BLEServer *pvServer){
    deviceConnect = true;
    Serial.println("Client connected");
}

void MyServerCallbacks::onDisconnect(BLEServer *pvServer){
    deviceConnect  =false;
    BLEDevice::startAdvertising();
}

void bleServerTask(void *pvParameters){

    BLEDevice::init(bleServername);

    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID );

    pCharacteristics = pService->createCharacteristic(CHARACTERISTIC_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);

    pCharacteristics->addDescriptor(new BLE2902());

    pCharacteristics->setValue("Co cai con cac hahaha");

    pService->start();

    BLEAdvertising *pAdvertising  =BLEDevice::getAdvertising();

    pAdvertising->addServiceUUID(SERVICE_UUID);
    
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMaxPreferred(0x12);

    BLEDevice::startAdvertising();
    Serial.println("BLE Server is ready");

    vTaskDelete(NULL);
}

void sendDHT20(float temp, float humid){
    if(!deviceConnect || pCharacteristics== nullptr){
        return;
    }

    char data[48];
    snprintf(data, sizeof(data), "Temp = %.1f; Humid =%.1f", temp, humid);

    pCharacteristics->setValue( reinterpret_cast<uint8_t *>(data), strlen(data));
    pCharacteristics->notify();
}
void sendText(const char *message) {

    if (!deviceConnect || pCharacteristics == nullptr) {
        Serial.println("Client not connected!");
        return;
    }

    pCharacteristics->setValue(message);

    pCharacteristics->notify();

    Serial.print("Sent: ");
    Serial.println(message);
}