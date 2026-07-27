<<<<<<< HEAD
#include "WString.h"
#pragma once
#include "Arduino.h"
#include "params.h"
#include "ArduinoJson.h"

//-------------------ПАРАМЕТРЫ ДАТЧИКОВ И УСТРОЙСТВ В PARAMS.H----------------------------------------
/* 
ЧТО ИСПЛЬЗУЕТСЯ В ПРОЕКТЕ? 
  ---------->ЭКРАН 1602А<--------------
  ----->КЛАВИАТУРА МАТРИЧНАЯ 4x4 <-----
  ------------->ESP32<-----------------
*/
=======
#pragma once
#include "WString.h"
#include "Arduino.h"
#include "params.h"

//-------------------ПАРАМЕТРЫ ДАТЧИКОВ И УСТРОЙСТВ В PARAMS.H----------------------------------------
>>>>>>> 229535a (Added Readme.md)
extern void prepareLCD();
//----------------------------------------------------------------------------------------------------

//-------------------ОБРАБОТКА ВВОДА-----------------------------------
// Набор времени печи. Отрисовка (min/h) зависит от timeState,
void timeSetupByKeyboard(int timeState, char customKey);
// Буфер данных
extern String inputBuffer;
//---------------------------------------------------------------------

//-------------------ПЕРЕВОД ВРЕМЕНИ-----------------------------------
// Перевод часов в минуты
extern String transferToMinutes(String hours);
// Перевод минут в часы
extern String transferToHours(String minutes);
// Перевод для общения с ESP32:
// Время с начала работы программы
extern String timeFromStart(unsigned long ms);
// ПОД ДОРАБОТКУ ИЛИ НА УДАЛЕНИЕ
extern unsigned long transferToMillis(unsigned int time);
//---------------------------------------------------------------------