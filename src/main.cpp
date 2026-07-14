#include <Arduino.h>
#include <EEPROM.h>

#include "config.h"
#include "modular/encoder.h"
#include "modular/sorter.h"
#include "modular/tray_system.h"
#include "ble_server.h"

// =========================
// 单例实例
// =========================
Encoder* encoder = Encoder::getInstance();
TraySystem* traySystem = TraySystem::getInstance();
BleServer* bleServer = BleServer::getInstance();
Sorter sorter;

uint32_t systemBootCount = 0;

void setupSystemData() {
    EEPROM.begin(512);

    // 1. 处理开机计数
    EEPROM.get(EEPROM_ADDR_BOOT_COUNT, systemBootCount);
    if (systemBootCount == 0xFFFFFFFF) systemBootCount = 0;
    systemBootCount++;
    EEPROM.put(EEPROM_ADDR_BOOT_COUNT, systemBootCount);
    EEPROM.commit();
    Serial.printf("[BOOT] System Boot Count: %u\n", systemBootCount);

    // 2. 加载相位偏移 (Phase Offset)
    uint8_t phaseOffsetMagic = EEPROM.read(EEPROM_ADDR_PHASE_OFFSET);
    uint8_t phaseOffsetValue = EEPROM.read(EEPROM_ADDR_PHASE_OFFSET + 1);
    uint8_t savedOffset = 0;
    if (phaseOffsetMagic == 0xA5 && phaseOffsetValue < ENCODER_MAX_PHASE) {
        savedOffset = phaseOffsetValue;
    }
    encoder->setPhaseOffset(savedOffset);
    Serial.printf("[BOOT] Phase Offset Loaded: %d\n", savedOffset);

    // 3. 加载托盘历史数据
    traySystem->loadFromEEPROM(EEPROM_ADDR_TRAY_DATA);
}

void setup() {
    Serial.begin(115200);
    Serial.println("\n--- Flux Dealer Dropper Booting ---");
    
    setupSystemData();
    
    encoder->initialize();
    sorter.initialize();
    bleServer->initialize();
    
    Serial.println("[BOOT] All systems ready\n");
}

void loop() {
    sorter.run();
    // delay(1); // 避免看门狗触发，根据需要添加
}
