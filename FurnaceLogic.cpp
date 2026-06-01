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
      return "State: start screen ";
      break;
    case InputStage::STAGE_TEMPERATURE:
      return "State: temperature setting ";
      break;
    case InputStage::STAGE_TIME:
      return "State: time setting ";
      break;
    case InputStage::STAGE_HEATING:
      return "State: heating ";
      break;
    case InputStage::STAGE_COUNTDOWN:
      return "State: countdown ";
      break;
    case InputStage::STAGE_END:
      return "State: end of program ";
      break;
    case InputStage::STAGE_PAUSE:
      return "State: program on pause ";
      break;
    default:
      return "State is not found ";
  }
}