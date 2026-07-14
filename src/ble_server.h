#pragma once

#include <Arduino.h>

class BleServer {
public:
    static BleServer* getInstance();
    
    void initialize();
    
    // PC 通过 Characteristic 写入数据时的回调
    void onDimensionsReceived(float length, float diameter);
    
    // 发送落料通知给 PC
    void sendDropAck();

private:
    BleServer();
    static BleServer* instance;
};
