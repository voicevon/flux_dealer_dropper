#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// System Information
// ==========================================
constexpr const char* SYSTEM_NAME = "Flux Dealer Dropper";
constexpr const char* FIRMWARE_VERSION = "1.0.0";

// ==========================================
// Pin Definitions
// ==========================================

// 级联 74HC595 移位寄存器引脚 (控制指示 LED 与 Solenoids H-Bridge)
constexpr int PIN_HC595_DS   = 33;  // 数据输入
constexpr int PIN_HC595_SHCP = 4;   // 移位脉冲
constexpr int PIN_HC595_STCP = 2;   // 锁存脉冲

// Main Encoder
constexpr int PIN_ENCODER_A = 19;
constexpr int PIN_ENCODER_B = 21;
constexpr int PIN_ENCODER_Z = 18;

// Drop Sensor (from PC Vision / Physical Sensor)
constexpr int PIN_DROP_SENSOR = 36;

// Power Monitor (Voltage Divider Input)
constexpr int PIN_POWER_MONITOR = 32;

// Hardware Serial 0 (Debug)
constexpr int PIN_UART0_TX = 1;
constexpr int PIN_UART0_RX = 3;

// ==========================================
// Hardware Constants
// ==========================================

// Encoder / Conveyor
constexpr int ENCODER_MAX_PHASE = 200;
constexpr int PULSES_PER_TRAY = 200;
constexpr bool ENCODER_REVERSE_DIRECTION = false; // 软件反转编码器计数方向

// Output
constexpr int NUM_OUTLETS = 8;

// ==========================================
// Timing & Phases
// ==========================================

// Critical Encoder Phases (核心分拣时序相位, 0-199 循环)

// 1. 数据锁存阶段：通常不需要，但为了保留兼容性留一个相位点，或者直接以 BLE 接收时机为准
constexpr int PHASE_DATA_LATCH = 170;

// 2. 执行分级阶段：根据锁存的直径，在流水线出口处匹配对应的分拣仓位，触发电磁铁翻转动作
constexpr int PHASE_OUTLET_EXECUTE = 30;

// 3. 重置归位阶段：在当前托架周期结束前，重置出口控制信号位，清理中间计算标志位，准备下一轮
constexpr int PHASE_OUTLET_RESET = 150;

// ==========================================
// Sorting Logic Constants
// ==========================================
enum LengthMask {
    LEN_NONE = 0x00,
    LEN_S    = 0x01, // 1 << 0
    LEN_M    = 0x02, // 1 << 1
    LEN_L    = 0x04, // 1 << 2
    LEN_ALL  = 0x07  // S | M | L
};

// ==========================================
// EEPROM Addresses
// ==========================================
// Layout: [0x00] Diameter  [0x64] BootCount  [0x70] TrayData  [0x110] PhaseOffset
constexpr int EEPROM_ADDR_DIAMETER       = 0x00; // 1 byte:  magic marker (0xAA = initialized)
constexpr int EEPROM_ADDR_DIAMETER_DATA  = 0x01; // 24 bytes: NUM_OUTLETS * 3 (min, max, length)
constexpr int EEPROM_ADDR_OUTLET0_MODE   = 0x19; // 1 byte:  outlet 0 mode (0=multi-obj, 1=diameter)
constexpr int EEPROM_ADDR_BOOT_COUNT     = 0x64; // 4 bytes: uint32 boot counter
constexpr int EEPROM_ADDR_TRAY_DATA      = 0x70; // 145 bytes: magic + 18*(diameter+count) ints => ends at 0x100
constexpr int EEPROM_ADDR_PHASE_OFFSET   = 0x110; // 2 bytes: [0]=magic(0xA5), [1]=offset value

// Power Loss Threshold (ADC value: 0-4095)
constexpr int POWER_LOSS_ADC_THRESHOLD = 3000;

// 脉冲宽度配置 (单位：ms) - 硬编码方案
constexpr int PULSE_OPEN_MS  = 100;
constexpr int PULSE_CLOSE_MS = 300;

#endif // CONFIG_H
