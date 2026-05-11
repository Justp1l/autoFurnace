#pragma once
#include "ArduinoModules.h"

//-------------------ПЕРЕЧИСЛЕНИЯ----------------------------------------
// Все стадии печи
enum InputStage {
  STAGE_START_SCREEN,
  STAGE_TEMPERATURE,
  STAGE_TIME,
  STAGE_COUNTDOWN,
  STAGE_END
};
// Все возможные временные ограничения
enum TimeState {
  MINUTES = 0,
  HOURS = 1
};
//-----------------------------------------------------------------------

//-------------------ПЕЧЬ------------------------------------------------
class Furnace {
private:
  //=================ПАРАМЕТРЫ===========================================
  // Максимальная температура нагрева печи
  unsigned int _maxTemperature;  // C
  // Максимальное время программы
  unsigned int _maxTime;  // min
  // Временной интервал
  long _timeInterval;  // ms
  // Обратный отсчёт от старта программы
  unsigned long _timer = 0;  // min
  // Состояние печи в текущий момент
  InputStage state; // STATE
  // Состояние прерывания программы
  bool _isPaused = false;
  //=====================================================================

public:
  //================КОНСТРУКТОР==========================================
  Furnace(unsigned int maxTemp, unsigned int maxTime, long timeInterval, unsigned long timer)
    : _maxTemperature(maxTemp), _maxTime(maxTime), _timeInterval(timeInterval), _timer(timer), state(InputStage::STAGE_START_SCREEN) {}
  Furnace()
    : _maxTemperature(1800), _maxTime(999), _timeInterval(1000), _timer(0), state(InputStage::STAGE_START_SCREEN) {}
  //=====================================================================
  //================СЕТТЕРЫ==============================================
  void setTimer(long time) { _timer = time; };
  //=====================================================================

  //================ГЕТТЕРЫ==============================================
  unsigned long getTimer() { return _timer; };
  //=====================================================================

  //================РАБОТА ПЕЧИ==========================================
  void start();
  void temperature();
  void time();
  void countdown();
  void temperatreLogic(); // increase / decrease
  void pause();

  //=====================================================================
};
//-----------------------------------------------------------------------
