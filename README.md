# Flux Dealer Dropper (分拣机控制器)

本项目是基于 ESP32 开发的芦笋分拣系统的执行端（Dealer），是 `flux_sorter` 整个系统的关键硬件子系统。
本项目派生自 `esp32_sorter` 项目，继承了其全套的机械传动与执行器控制逻辑，但**移除了原有的激光/光电直径扫描模块**。系统的“眼睛”被移交给了 PC 端的 2D 视觉系统 (`flux_vision_2d_pc`)，本机则作为“手”和“大脑”的执行机构，通过低功耗蓝牙 (BLE) 接收来自 PC 的尺寸数据，进而控制分拣动作。

## 1. 核心需求与变更说明

与原 `esp32_sorter` 相比，本项目包含以下核心变更：

*   **移除本地硬件扫描仪**：不再通过 GPIO 读取 5 点激光扫描仪的电平状态。
*   **增加 BLE 蓝牙通信**：作为 BLE 外设 (Peripheral)，暴露特定的 GATT Service，接收 `flux_vision_2d_pc` (Central) 计算出的高精度 `length` (长度) 和 `diameter` (直径)。
*   **落料物理校验 (Physical Validation)**：提供一种机制（如通过光电开关或限位传感器），在确认芦笋已成功落入料斗/传送带后，通过 BLE Notification 向 PC 发送 ACK 回执。
*   **无缝对接旧有逻辑**：接收到的直径与长度数据直接“注入”到原有的 31 级环形队列 `TraySystem` 的对应槽位中，由现有的相位编码器中断驱动后续的分流出口 (Outlets) 与电磁铁动作。

## 2. 硬件架构 (Hardware Architecture)

保留了原有的核心传动系统，摒弃了扫描模块、人机交互模块以及不必要的控制接口。

*   **保留部分**：
    *   **主编码器 (Encoder)**：提供 0-199 相位中断，作为整个系统心跳。
    *   **出料口电磁铁 (Outlets)**：通过 3 级 74HC595 移位寄存器控制的 8 个 12V 供电的电磁铁，控制不同直径档位的物理分流。
*   **移除部分**：
    *   5 点激光扫描仪阵列（GPIO 36, 39, 34, 35, 15）。
    *   **上料器舵机 (Feeder Servos)**：本系统不再负责上料控制。
    *   **HMI 模块**：不再需要本地 OLED 显示屏和旋转编码器进行诊断与设置。
    *   **RS485 与电位器**：不再控制外部主传送带电机的速度。
*   **新增部分**：
    *   **落料传感器 (Drop Sensor)** (可能使用原有的某个输入 GPIO，待定)：用于在接收到 BLE 数据后，确认物理芦笋已真实掉落，触发对 PC 的 Notification ACK。

## 3. BLE 通信协议设计

本项目将启动一个 BLE Server。

*   **设备名称**：`flux_dealer`
*   **GATT Service UUID**：(待代码对齐时分配)
*   **Characteristic 1: 写入尺寸 (Write)**
    *   **用途**：PC 发送计算好的尺寸数据。
    *   **格式**：8 字节，小端序。包含两个 32-bit Float：`length_mm` 和 `diameter_mm`。(`struct.pack('<ff', length, diameter)`)
*   **Characteristic 2: 物理抓取通知 (Notify)**
    *   **用途**：当硬件传感器检测到芦笋落入系统，向 PC 发送确认事件，闭环 PC 端的抓取逻辑。

## 4. 软件架构 (Software Architecture)

代码整体依然基于 PlatformIO 和 Arduino 框架，软件组件更新如下：

*   `Sorter`: 主控制状态机。
*   `TraySystem`: 托盘队列管理器，原本由扫描仪写入数据的动作，现在改为由 BLE 回调函数在合适相位时将数据写入。
*   `BleServer` (新增): 负责初始化蓝牙堆栈，处理连接、接收数据解包（Float 小端序解析），并在硬件传感器触发时广播 Notification。
*   `Outlet` & `HC595`: 维持原有分级逻辑（如根据接收到的直径，将物料导向 6-8mm, 8-10mm 等不同出口）。
*   `Encoder`: 原样复用，提供系统相位中断。
*   `Feeder` / `RotaryInputSource`: 原有相关类及逻辑将被完全移除。

## 5. 开发路线图 (Roadmap)

本项目的代码将通过重构的方式从 `esp32_sorter` 引入，分阶段进行：

1.  **阶段 1**：创建空项目与配置文件 (PlatformIO)，引入原有的 `Encoder`、`TraySystem`、`Outlet` 驱动。
2.  **阶段 2**：引入 BLE 模块栈，建立 Server 并测试与 PC (Python bleak) 的 8 字节二进制收发。
3.  **阶段 3**：打通数据流，将 BLE 接收到的浮点数转换为系统所需的分类单位，存入 `TraySystem`。
4.  **阶段 4**：加入落料传感器检测逻辑与 BLE Notification 确认。

---
> 📝 **备注**：本文档为项目需求与架构对齐文档，待确认无误后将作为后续代码编写的依据。
