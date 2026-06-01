#pragma once
#include "ArduinoModules.h"

//-------------------ПЕРЕЧИСЛЕНИЯ----------------------------------------
// Все стадии печи
enum InputStage {
  STAGE_START_SCREEN,
  STAGE_TEMPERATURE,
  STAGE_TIME,
  STAGE_HEATING,
  STAGE_COUNTDOWN,
  STAGE_PAUSE,
  STAGE_END
};
String stateToString(InputStage state);
//-----------------------------------------------------------------------

//-------------------ПЕЧЬ------------------------------------------------
class Furnace {
private:
  //=================ПАРАМЕТРЫ===========================================

  /*                                Основные параметры                                  */
  // Температура заданная программой             
  unsigned int program_temperature = 0; 
  // Время заданное программой         
  String program_time = "";
  // Текущая температура в печи                  
  unsigned int actual_temperature = 0; 
  // Обратный отсчёт от старта программы          
  unsigned long _timer = 0;  /* min */ 
  // Работает ли печь
  bool isHeating;
  /*                                    Ограничения                                     */
  // Максимальная температура нагрева печи       
  unsigned int _maxTemperature;  /* C */
  // Максимальное время программы 
  unsigned int _maxTime;   /* min */   

  /*                                Дополнительные параметры                            */
  // Временной интервал
  long _timeInterval;  // ms
  // Состояние печи в текущий момент
  InputStage _state; // STATE
  // Состояние прерывания программы
  bool _isPaused = false;

  //=====================================================================

public:
  //================КОНСТРУКТОР==========================================
  Furnace(unsigned int maxTemp, unsigned int maxTime, long timeInterval, unsigned long timer)
    : _maxTemperature(maxTemp), _maxTime(maxTime), _timeInterval(timeInterval), _timer(timer), _state(InputStage::STAGE_START_SCREEN) {}
  Furnace()
    : _maxTemperature(1800), _maxTime(999), _timeInterval(1000), _timer(0), _state(InputStage::STAGE_START_SCREEN) {}
  //=====================================================================
  //================СЕТТЕРЫ==============================================
  void setTimer(long time) { _timer = time; }
  
  void setTemperature(long t)   { program_temperature = t; }
  void setTime(String t)        { program_time = t; }
  void updateTemperature(int t) { actual_temperature = t; }

  void startTemperatureSet() { _state = InputStage(STAGE_TEMPERATURE); }
  void startTimeSet()        { _state = InputStage(STAGE_TIME); }
  void startProgram()        { _state = InputStage(STAGE_HEATING); }
  void startCountdown()      { _state = InputStage(STAGE_COUNTDOWN); }
  void endProgram()          { _state = InputStage(STAGE_END); }
  //=====================================================================

  //================ГЕТТЕРЫ==============================================
  unsigned long getTimer()              { return _timer; }
  unsigned int getTemperature()         { return program_temperature; }
  unsigned int getActualTemperature()   { return actual_temperature; }
  String getTime()                      { return program_time; }
  InputStage getCurrentState()          { return _state; }
  //=====================================================================

  //================РАБОТА ПЕЧИ==========================================
  void temperatureIncrease();
  void countdown();
  void temperatreLogic(); // increase / decrease
  void pause();

  //=====================================================================
};
//-----------------------------------------------------------------------
