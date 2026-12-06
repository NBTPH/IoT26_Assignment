#include <ble_server.h>
#include <BLE2902.h>
#include <string.h>

#define BLE_Device_name "ESP32(1)"

QueueHandle_t SHT35_Queue = nullptr;
BLECharacteristic *pCharacteristics = nullptr;
volatile bool deviceConnect=false;

void MyServerCallbacks::onConnect(BLEServer *pvServer){
    deviceConnect = true;
    Serial.println("[BLE] Client connected");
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
    Serial.println("[BLE] BLE Server is ready");
}

void BLE_Send(const uint8_t *p_data, size_t length){
    if(!deviceConnect || pCharacteristics== nullptr){
        return;
    }

    pCharacteristics->setValue(p_data, length);
    pCharacteristics->notify();
}
