# (EN) Project Overview

This automated furnace emulation is a student thesis project created to explore IoT processes.

## Features

An Arduino Uno implements the furnace logic as a finite state machine. States:
- Program setup
- Heating (LCD displays generated temperature and time values)
- Hold (time countdown)
- End of program (set a new program)

On each state transition, the corresponding temperature and time values are sent to the ESP32 over UART.

The ESP32 retrieves the current time from an NTP server, wraps the received data and timestamp into a JSON string, connects to an MQTT broker over the local network, and publishes the data to the topic *raspberry/furnace/esp32*. To avoid flooding the topic with messages, incoming commands are read from the topic *raspberry/furnace*, parsed, and forwarded back to the Arduino over UART.

A Raspberry Pi runs the MOSQUITTO broker and is connected to the local network. Node-RED is also installed on the board to visualize data received via MQTT.

The client connects to the broker and subscribes to the topic *raspberry/furnace/esp32*. The received JSON is parsed using Python's standard `json` library and stored in a PostgreSQL database.

## Hardware

- PC (client)
- Raspberry Pi Zero 2W (MQTT broker)
- ESP32 (WiFi module)
- Arduino Uno (furnace emulation)
- LCD1602A with I2C (display)
- 4×4 keyboard

### Navigating the Project

There are 3 folders, each corresponding to a piece of hardware:

| Folder name | Hardware                        | Entry point          |
| ----------- | ------------------------------- | -------------------- |
| Client      | PC                              | main.py, mqtt_pub.py |
| esp         | ESP32 or compatible WiFi module | esp.ino              |
| main        | Arduino Uno or compatible board | main.ino             |

## Libraries Used

1. **Arduino (C++):**
   - Keypad.h
   - LiquidCrystal_I2C.h
   - SoftwareSerial.h
   - WString.h

2. **ESP32 (C++):**
   - Arduino.h
   - HardwareSerial.h
   - vector
   - WiFi.h & WiFiClient.h
   - PubSubClient.h
   - time.h
   - ArduinoJson.h

3. **Python:**
   - psycopg
   - json
   - paho-mqtt
  

# (RU)Информация о проекте
Эмуляция автоматизированной печи является дипломным проектом студента и создана для ознакомления с процессами IoT. 

Функционал  
Плата Arduino Uno воспроизводит логику работы печи в виде автомата состояний. Состояния:
- Установка программы
- Нагрев (отображение на LCD сгенерированных значений температуры и времени)
- Выдержка (изменение времени)
- Конец программы (установка новой программы)

При изменении состояния по UART на ESP32 передаются соответствующие значения температуры и времени. 
На ESP32 происходит получение времени с NTP-сервера, обёртка полученных данных и времени в JSON строку, подключение к MQTT-брокеру по локальной сети и передача данных в ветку *raspberry/furnace/esp32*, для того, чтобы не забивать топик сообщениями было принято считывать ответные команды с топика *raspberry/furnace*. Обработка полученных команд ведётся посредством парсинга полученных строк и обратной передачей по UART.

На raspberry pi установлен брокер MOSQUITTO. Плата подключена к локальной сети. Также на плате находится Node-Red для отображения полученных по MQTT данных.

Клиент подключается к брокеру и начинает отслеживать изменения в топике *raspberry/furnace/esp32*, полученный JSON парсится посредством стандартной библиотеке json в Python и добавляется в базу данных с СУБД postgressql. 
## Используемое железо
- PC (client)
- Raspberry Pi Zero 2W (MQTT broker)
- ESP32 (WiFi module)
- Arduino Uno (Furnace emulation)
- LCD1602A with I2C (screen)
- Keyboard 4x4
### Как ориентироваться в проекте?
Есть 3 папки, соответствующие каждому железу:
| Название папки | Соответствие железу             | Файл запуска|
| -----------    | -----------                     | ------------|
| Client         | PC                              | main.py, mqtt_pub.py|
| esp            | ESP32 or analog with WiFi module| esp.ino     |
| main           | Arduino Uno or analog           | main.ino    |
## Используемые библиотеки

1. Arduino (C++):
   - Keypad.h,
   - LiquidCrystal_I2C.h,
   - SoftwareSerial.h,
   - WString.h
2. ESP32 (C++):
   - Arduino.h,
   - HardwareSerial.h,
   - vector,
   - WiFi.h & WiFiClient.h,
   - PubSubClient.h,
   - time.h,
   - ArduinoJson.h
3. Python:
   - psycopg
   - json
   - paho MQTT.