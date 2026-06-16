# Water Monitor - 水域监测系统

基于 STM32F103C8T6 的裸机水域监测设备，集成多种水质传感器与云端数据上传。

## 硬件平台

- **MCU**: STM32F103C8T6 (Cortex-M3, 72MHz)
- **开发环境**: Keil MDK 5 (ARMCC)
- **标准外设库**: STM32F10x Standard Peripheral Library

## 功能特性

### 传感器采集
| 参数 | 传感器/接口 | 说明 |
|------|------------|------|
| pH 值 | ADC | 酸碱度检测 |
| ORP | ADC | 氧化还原电位（支持正负值） |
| TDS | ADC | 溶解性总固体 |
| 浊度 | ADC | 水质浑浊度 (NTU) |
| 光照 | ADC | 环境光照 (lux) |
| 温度 | DHT11 | 环境温度 |
| 湿度 | DHT11 | 环境湿度 |

### 显示交互
- **OLED 显示屏**：双页切换显示
  - 第 0 页：pH / ORP / 温度 / WiFi 状态
  - 第 1 页：TDS / 浊度 / 光照 / 湿度
- **按键切换**：按下按键在两个页面间切换

### 网络通信
- **ESP8266 WiFi 模组**：串口 AT 指令驱动
- **OneNet 物联网平台**：MQTT 协议接入
- **非阻塞连接**：WiFi 4 步渐进连接 + MQTT 重试机制
- **冷却重连**：连续失败后自动冷却等待，避免频繁重连
- **云端下发**：支持平台心跳保活与命令下发

## 项目结构

\\\
water/
├── Hardware/          # 外设驱动
│   ├── ADC.c/h        # ADC 传感器采集（pH/ORP/TDS/浊度/光照）
│   ├── DHT11.c/h      # DHT11 温湿度传感器
│   ├── DS18B20.c/h    # DS18B20 温度传感器
│   ├── ESP8266.c/h    # ESP8266 WiFi 模块
│   ├── Key.c/h         # 按键驱动
│   ├── LED.c/h         # LED 驱动
│   ├── Mqttkit.c/h     # MQTT 协议栈
│   ├── OLED.c/h        # OLED 显示屏驱动
│   ├── OLED_Font.h     # OLED 字库
│   ├── onenet.c/h      # OneNet 平台对接
│   └── USART.c/h       # 串口驱动
├── Library/           # STM32F10x 标准外设库
├── Start/             # 启动文件 (startup) 与系统配置
├── System/            # 系统延时 (Delay)
├── User/              # 用户代码
│   ├── main.c         # 主程序
│   ├── stm32f10x_conf.h
│   └── stm32f10x_it.c/h  # 中断服务
├── Project.uvprojx    # Keil 工程文件
└── .gitignore
\\\

## 构建与烧录

1. 使用 Keil MDK 5 打开 \Project.uvprojx\
2. 选择目标 \STM32F103C8\
3. 编译 (F7)，生成 \Objects/Project.hex\
4. 通过串口 / SWD 烧录到目标板

## 使用说明

1. 上电后 OLED 自动显示传感器实时数据
2. ESP8266 后台渐进连接 WiFi + OneNet MQTT
3. 连接成功后自动定时上传传感器数据到云端
4. 按按键切换 OLED 显示页面
