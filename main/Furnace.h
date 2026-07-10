#pragma once
#include "src/ArduinoModules.h"
#include "SoftwareSerial.h"

extern SoftwareSerial espSerial;

//-------------------ПЕРЕЧИСЛЕНИЯ----------------------------------------
// Все стадии печи
enum InputStage {
  STAGE_START_SCREEN,
  STAGE_TEMPERATURE,
  STAGE_TIME,
  STAGE_HEATING,
  STAGE_COUNTDOWN,
  STAGE_PAUSE
};
String stateToString(InputStage state);
String stateOf(InputStage state);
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
  int _furnaceId;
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
  //  Нарисован ли старторый экран
  bool _startScreenIsReady = false;

  //=====================================================================

public:
  //================КОНСТРУКТОР==========================================
  Furnace(int fId, unsigned int maxTemp, unsigned int maxTime, long timeInterval, unsigned long timer)
    : _furnaceId(fId), _maxTemperature(maxTemp), _maxTime(maxTime), _timeInterval(timeInterval), _timer(timer), _state(InputStage::STAGE_START_SCREEN) {}
  Furnace(int fId)
    : _furnaceId(fId), _maxTemperature(1800), _maxTime(999), _timeInterval(1000), _timer(0), _state(InputStage::STAGE_START_SCREEN) {}
  //=====================================================================
  //================СЕТТЕРЫ==============================================
  void setTimer(long time)            { _timer = time; }
  void setStartScreen(bool isReady)   { _startScreenIsReady = isReady; }
  void setTemperature(long t)         { program_temperature = t; }
  void setTime(String t)              { program_time = t; }
  void updateTemperature(int t)       { actual_temperature = t; }

  void startTemperatureSet() { _state = InputStage(STAGE_TEMPERATURE); }
  void startTimeSet()        { _state = InputStage(STAGE_TIME); }
  void startProgram();
  void startCountdown()      { _state = InputStage(STAGE_COUNTDOWN); }
  void endProgram();
  //=====================================================================

  //================ГЕТТЕРЫ==============================================
  int getId()                           { return _furnaceId; }
  unsigned long getTimer()              { return _timer; }
  unsigned int getTemperature()         { return program_temperature; }
  unsigned int getActualTemperature()   { return actual_temperature; }
  String getTime()                      { return program_time; }
  InputStage getCurrentState()          { return _state; }
  bool startScreenIsReady()             { return _startScreenIsReady;}
  //=====================================================================

  //================РАБОТА ПЕЧИ==========================================
  void temperatureIncrease();
  void countdown();
  void temperatreLogic(); // increase / decrease
  void pause();
  void parseEspLine(String data);
  //=====================================================================
};
//-----------------------------------------------------------------------
