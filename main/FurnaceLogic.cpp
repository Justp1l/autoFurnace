#pragma once
#include "WString.h"
#include "HardwareSerial.h"
#include "Furnace.h"

void Furnace::pause() { // НА ТЕКУЩИЙ МОМЕНТ ПАУЗА НЕ СОХРАНЯЕТ ВРЕМЯ, В КОТОРОЕ ОНА НАЧАЛАСЬ ИЗ-ЗА ЭТОГО ПРИ ДВОЙНОМ НАЖАТИИ НА ПАУЗУ ВРЕМЯ НАЧИНАЕТСЯ СО СЛЕДУЮЩЕЙ МИНУТЫ
  _isPaused = !_isPaused;
  if (_state != InputStage::STAGE_PAUSE) {
    _state = InputStage(STAGE_PAUSE);
  } else {
    if (actual_temperature < program_temperature) {
      _state = InputStage(STAGE_HEATING);
    } else {
      _state = InputStage(STAGE_COUNTDOWN);
    }
  }
}

String stateToString(InputStage state) {
  switch (state) {
    case InputStage::STAGE_START_SCREEN:
      return F("State: start screen ");
      break;
    case InputStage::STAGE_TEMPERATURE:
      return F("State: temperature setting ");
      break;
    case InputStage::STAGE_TIME:
      return F("State: time setting ");
      break;
    case InputStage::STAGE_HEATING:
      return F("State: heating ");
      break;
    case InputStage::STAGE_COUNTDOWN:
      return F("State: countdown ");
      break;
    case InputStage::STAGE_PAUSE:
      return F("State: program on pause ");
      break;
    default:
      return F("State is not found ");
  }
}

String stateOf(InputStage state) {
  switch (state) {
    case InputStage::STAGE_START_SCREEN:
      return F("Start_screen");
      break;
    case InputStage::STAGE_TEMPERATURE:
      return F("Temperature_setting ");
      break;
    case InputStage::STAGE_TIME:
      return F("Time_setting ");
      break;
    case InputStage::STAGE_HEATING:
      return F("Heating");
      break;
    case InputStage::STAGE_COUNTDOWN:
      return F("Countdown");
      break;
    case InputStage::STAGE_PAUSE:
      return F("Pause");
      break;
    default:
      return F("ERROR STATE_NOT_FOUND! REBOOT THE FURNACE");
  }
}


void Furnace::parseEspLine(String data) {
  data.trim();
  char separator = ':';
  int temperature = 0;
  String furnace_time = "";
  int pos = 0;
  if ((pos = data.indexOf(separator)) != -1 ) {
    temperature = data.substring(0, pos).toInt();
    furnace_time = data.substring(pos + 1); 
    program_temperature = temperature;
    program_time = furnace_time;
    _timer = furnace_time.toInt();
    Serial.println("Temp: " + String(program_temperature) +" Time: " + program_time);
    prepareLCD();
    lcd.setCursor(0,0);
    lcd.print(program_temperature);
    lcd.setCursor(0,1);
    lcd.print(program_time);
    startProgram();
  } else if (data == "EOP") {
    endProgram();
  } else if (data == "PAUSE") {
    pause();
  } else {
   Serial.println("Unkmown command"); 
  }
}

void Furnace::endProgram() {
  _state = InputStage(STAGE_START_SCREEN); 
  _startScreenIsReady = false;
  // Сброс температуры  
  program_temperature = 0;
  actual_temperature = 0;
  // Сброс времени
  program_time = "";
  _timer = 0;
  espSerial.println(String(_furnaceId) + "," + "EOP");
}

void Furnace::startProgram() {
  _state = InputStage(STAGE_HEATING); 
  Serial.println("Starting with: " + String(program_temperature) + ":" + program_time);
  espSerial.println(String(_furnaceId) + "," + "START");
}