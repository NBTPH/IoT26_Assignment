#include <BLE_Server.h>
#include <BLE2902.h>
#include <string.h>
#include <Arduino.h>

#define BLE_Device_name "ESP32(1)"

QueueHandle_t SHT35_Queue = nullptr;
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

void BLE_Init(){

    BLEDevice::init(BLE_Device_name);

    BLEServer *pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID);

    pCharacteristics = pService->createCharacteristic(CHARACTERISTIC_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);

    pCharacteristics->addDescriptor(new BLE2902());

    pCharacteristics->setValue("11/12/2005");

    pService->start();

    BLEAdvertising *pAdvertising  = BLEDevice::getAdvertising();

    pAdvertising->addServiceUUID(SERVICE_UUID);
    
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMaxPreferred(0x12);

    BLEDevice::startAdvertising();
    Serial.println("BLE Server is ready");
}

void send_temp_humid_data(float temp, float humid){
    if(!deviceConnect || pCharacteristics== nullptr){
        return;
    }

    char data[48];
    snprintf(data, sizeof(data), "Temp = %.3f; Humid = %.3f", temp, humid);

    pCharacteristics->setValue(reinterpret_cast<uint8_t *>(data), strlen(data));
    pCharacteristics->notify();
}