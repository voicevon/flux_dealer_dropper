#include "ble_server.h"
#include <NimBLEDevice.h>
#include "modular/tray_system.h"
#include "config.h"

BleServer* BleServer::instance = nullptr;

static const char* SERVICE_UUID = "1e95e8fc-f450-48fc-8fdb-a22fcb6c0e0b";
static const char* CHAR_UUID_WRITE = "1e95e8fc-f451-48fc-8fdb-a22fcb6c0e0b";
static const char* CHAR_UUID_NOTIFY = "1e95e8fc-f452-48fc-8fdb-a22fcb6c0e0b";

NimBLECharacteristic* pNotifyCharacteristic = nullptr;

class MyCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pCharacteristic) {
        std::string rxValue = pCharacteristic->getValue();
        if (rxValue.length() == 8) {
            float length_mm = 0.0f;
            float diameter_mm = 0.0f;
            memcpy(&length_mm, rxValue.data(), 4);
            memcpy(&diameter_mm, rxValue.data() + 4, 4);
            Serial.printf("[BLE] Received - Length: %.2f mm, Diameter: %.2f mm\n", length_mm, diameter_mm);
            BleServer::getInstance()->onDimensionsReceived(length_mm, diameter_mm);
        } else {
            Serial.println("[BLE] Error: Invalid payload length received");
        }
    }
};

BleServer::BleServer() {}

BleServer* BleServer::getInstance() {
    if (instance == nullptr) {
        instance = new BleServer();
    }
    return instance;
}

void BleServer::initialize() {
    NimBLEDevice::init("flux_dealer");
    NimBLEServer *pServer = NimBLEDevice::createServer();
    NimBLEService *pService = pServer->createService(SERVICE_UUID);

    NimBLECharacteristic *pWriteCharacteristic = pService->createCharacteristic(
                                         CHAR_UUID_WRITE,
                                         NIMBLE_PROPERTY::WRITE
                                       );
    pWriteCharacteristic->setCallbacks(new MyCallbacks());

    pNotifyCharacteristic = pService->createCharacteristic(
                                         CHAR_UUID_NOTIFY,
                                         NIMBLE_PROPERTY::NOTIFY
                                       );

    pService->start();
    
    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->start();
    Serial.println("[BLE] Server initialized and advertising.");
}

void BleServer::onDimensionsReceived(float length, float diameter) {
    int diameterMm = (int)diameter;
    int lengthLevel = LEN_M; 
    if (length < 150) lengthLevel = LEN_S;
    else if (length > 200) lengthLevel = LEN_L;
    else lengthLevel = LEN_M;
    
    // ScanCount 传入 1 即可（原本用于区分是否是碎片/多物体）
    TraySystem::getInstance()->pushNewAsparagus(diameterMm, 1, lengthLevel);
}

void BleServer::sendDropAck() {
    if (pNotifyCharacteristic) {
        uint8_t ack = 1;
        pNotifyCharacteristic->setValue(&ack, 1);
        pNotifyCharacteristic->notify();
        Serial.println("[BLE] Notification sent: Drop ACK");
    }
}
