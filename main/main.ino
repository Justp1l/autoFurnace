#pragma once
#include "Furnace.h"

// № печи
int furnaceId = 1;

Furnace furnace(1);


// ------------------------------ПАРАМЕТРЫ ПЕЧИ------------------------------------------------------------------
// Максимальная температура нагрева печи
const unsigned int MAX_TEMPERATURE = 1800;  // C
// Максимальное время программы
const unsigned int MAX_TIME = 999;  // min
// Временной интервал
const long INTERVAL = 1000;  // ms
// Неблокирующий отсчёт времени
unsigned long timeMillisPrevious = 0;
unsigned long timeMillisCurrent = 0;
// Значение, на которое повышается температура
unsigned int TEMPERATURE_INCREASE = 100;
// Пороговое значение для передачи температуры на ЕSP32
unsigned int temperature_treshold_increase = 200;
unsigned int temperature_treshold = temperature_treshold_increase;
// Временной интервал отправки данных на ЕSP32
const long SENDING_INTERVAL = 5000;
// Временной интервал обновления температуры
const long TEMPERATURE_UPDATE_INTERVAL = 2500;
// Последнее обновление температуры
long previousTemperatureJumpAt = 0;
// Переменные для обратного отсчёта на 5 минут
unsigned long currentMillisSendingInterval = 0;
unsigned long previousMillisSendingInterval = 0;

// UART передача данных для ESP
SoftwareSerial espSerial(12, 13);
// --------------------------------------------------------------------------------------------------------------

// -------------------------------------------------НАСТРОЙКА----------------------------------------------------
void setup() {
  lcd.begin(16, 2);
  lcd.createChar(0, degreeSymbol);
  Serial.begin(9600);  // запускаем отладочный вывод в монитор порта
  //display = timeInterval[timeState];  // выставляем начальное обозначение времени
  lcd.init();
  lcd.backlight();  // Включаем подсветку дисплея

  espSerial.begin(9600);
  // ESP32
  Serial.println(timeFromStart(millis()) + ":" + String(furnaceId) + ":" + "Turn on");

  espSerial.println(String(furnaceId) + ",Turn_On");
}
// --------------------------------------------------------------------------------------------------------------

//-------------------------------ОБРАБОТКА ДЕЙСТВИЙ--------------------------------------------------------------
void loop() {
  if (furnace.getCurrentState() == InputStage::STAGE_START_SCREEN & !furnace.startScreenIsReady()) {
    lcd.clear();
    lcd.print("Enter parametrs");
    lcd.setCursor(2, 1);
    lcd.print("(temp, time)");
    furnace.setStartScreen(true);
  }
  char customKey = customKeypad.getKey();  // записывем нажатый символ

  if (customKey) {
    Serial.println("\"" + String(customKey) + "\" is pressed" + " Buffer is \"" + inputBuffer + "\" State is " + stateToString(furnace.getCurrentState()));
    //=============ВХОД В ЭКРАН НАСТРОЕК=============
    if (furnace.getCurrentState() == InputStage::STAGE_START_SCREEN) {
      prepareLCD();
      furnace.startTemperatureSet();
      // ESP32
      espSerial.println(String(furnaceId) + ",Temperature_SET");
      Serial.print("temperature stage setted successfully");
    }
    //=============ИЗМЕНЕНИЕ ВРЕМЕННОГО ИНТЕРВАЛА=============
    if (furnace.getCurrentState() != InputStage::STAGE_START_SCREEN) {
      if (customKey == '^') {
        String settedTime = furnace.getTime();  // Установленное время для программы, в т.ч. буфер
        Serial.println(settedTime + "- установленное ранее время");
        if (timeState == 1) {  // hr
          lcd.setCursor(13, 1);
          timeState = TimeStates::MINUTES;
          lcd.print(TIME_INTERVALS[timeState]);  // min/hr в зависимости от установленного интервала
          lcd.setCursor(0, 1);
          if (settedTime == "") {
            lcd.print("        ");
          } else {
            Serial.println(settedTime + " -to Minutes> " + transferToMinutes(settedTime));
            settedTime = transferToMinutes(settedTime);  // Может быть баг с перерисовкой (settedTime / furnaceState.)
            furnace.setTime(settedTime);
            lcd.print(settedTime + "    ");
          }
        } else {  // min
          lcd.setCursor(13, 1);
          timeState = TimeStates::HOURS;
          lcd.print(TIME_INTERVALS[timeState]);  // min/hr в зависимости от установленного интервала
          lcd.setCursor(0, 1);
          if (settedTime == "") {
            lcd.print("00:00 ");
          } else {
            Serial.println(settedTime + " -to Hours> " + transferToHours(settedTime));
            settedTime = transferToHours(settedTime);
            furnace.setTime(settedTime);
            lcd.print(settedTime + "    ");
          }
        }
      } else if (customKey == '|') {
        if (timeState == 0) {
          lcd.setCursor(13, 1);
          timeState = TimeStates::HOURS;
          lcd.print(TIME_INTERVALS[(int)furnace.getCurrentState()]);  // min/hr в зависимости от установленного интервала
        } else {
          lcd.setCursor(13, 1);
          timeState = TimeStates::MINUTES;
          lcd.print(TIME_INTERVALS[(int)furnace.getCurrentState()]);  // min/hr в зависимости от установленного интервала
        }
      }
    }

    // Обработка событий для температуры
    // Если что-то нажато, но это не Enter и у нас не задано состояние 1 строки
    if (furnace.getCurrentState() == InputStage::STAGE_TEMPERATURE) {
      Serial.println("It's temperature stage");
      unsigned int temperatureState = furnace.getTemperature();
      temperatureSetting(furnace.getTemperature(), customKey);
    }

    // отображение времени
    if (furnace.getCurrentState() == InputStage::STAGE_TIME) {
      Serial.println("Time editing: state is " + String(TIME_INTERVALS[timeState]) + " key is \"" + String(customKey) + "\" int is " + String(customKey).toInt());
      lcd.setCursor(0, 1);
      timeSetting(timeState, customKey);
    }

    if (customKey == 'D') {
      if (furnace.getCurrentState() == InputStage::STAGE_PAUSE) {
        furnace.pause();
        Serial.println("CONTINUE PROGRAM");
      } else if (furnace.getCurrentState() == InputStage::STAGE_HEATING || furnace.getCurrentState() == InputStage::STAGE_COUNTDOWN) {
        furnace.pause();
        Serial.println("PAUSE PROGRAM");
        //ESP32
        espSerial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + "," + String(furnace.getActualTemperature()) + "," + String(furnace.getTemperature()) + "," + String(furnace.getTimer()) + "," + furnace.getTime());
      }
    }
  }

  // ------------------------TEMPERATURE INCREASE-----------------------------
  if (furnace.getCurrentState() == InputStage::STAGE_HEATING) {
    temperatureIncrease();
    currentMillisSendingInterval = millis();
    if (currentMillisSendingInterval - previousMillisSendingInterval >= SENDING_INTERVAL) {
      previousMillisSendingInterval = currentMillisSendingInterval;
      espSerial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + "," + String(furnace.getActualTemperature()) + "," + String(furnace.getTemperature()));
    }
  }
  //--------------------------------------------------------------------------

  // Обратный отсчёт
  if (furnace.getCurrentState() == InputStage::STAGE_COUNTDOWN) {
    countdown();
  }

  if (espSerial.available() > 0) {
    Serial.print("From ESP: ");
    String data = espSerial.readStringUntil('\n');
    Serial.println(data);
    furnace.parseEspLine(data);
    // Serial.println(data);
  }
}

//--------------------------------------------------------------------------------------------------------------

String switcher(char customKey) {
  inputBuffer += customKey;
  return inputBuffer;
}

void displayTime(int timeState, char customKey) {
  switch (timeState) {
    case 0:  // min
      furnace.setTime(inputBuffer);
      if (inputBuffer.toInt() < MAX_TIME) {
        lcd.print(furnace.getTime());
      } else {
        inputBuffer = "";
        furnace.setTime("");
        lcd.print("0      ");
        lcd.setCursor(0, 1);
      }
      break;
    case 1:  //hr
      lcd.setCursor(hrCursorColumn, 1);
      String hoursTime = furnace.getTime();  // extra buffer
      if (inputBuffer.length() < 3) {
        lcd.print(hoursTime);
        hrCursorColumn--;
      } else {
        if (hoursTime.length() == 3) {
          hrCursorColumn--;
          hoursTime = inputBuffer.substring(0, 1) + ":" + inputBuffer.substring(1, 3);
        }
        if (hoursTime.length() == 4) {
          hoursTime = inputBuffer.substring(0, 2) + ":" + inputBuffer.substring(2, 4);
        }
        lcd.setCursor(hrCursorColumn, 1);
        hrCursorColumn--;
        lcd.print(hoursTime);
      }
      furnace.setTime(transferToMinutes(inputBuffer));
      break;
  }
}

void timeSetting(int timeState, char key) {
  switch (key) {
    // ПУСТО :
    case '^':
    case '|':
      break;
    // ПУСТО
    case 'D':
      inputBuffer = "";
      furnace.setTime("");
      hrCursorColumn = 4;
      lcd.setCursor(0, 1);
      if (timeState == 0) {
        lcd.print("0      ");
      } else {
        lcd.print("00:00  ");
      }
      Serial.println("Buffer is cleared");
      break;
    case 'E':
      if (furnace.getTime() != "") {
        if ((int)furnace.getCurrentState() == 0) {  // min
          furnace.setTimer(inputBuffer.toInt());
        } else {  // hr
          furnace.setTimer(transferToMinutes(inputBuffer).toInt());
        }
        Serial.println("Timer was setted at " + String(furnace.getTimer()));
        //ESP32
        // ?? идёт ли вообще ??
        furnace.startProgram();
        break;
        default:
          switcher(key);
          displayTime(timeState, key);
      }
  }
}

void temperatureSetting(unsigned int temperature, char key) {
  switch (key) {
    // ПУСТО :
    case '^':
    case '|':
      break;
      // ПУСТО

    case 'D':
      inputBuffer = "";
      lcd.setCursor(0, 0);
      lcd.print("     ");
      hrCursorColumn = 4;
      break;
    case 'E':
      Serial.println("Temp is " + String(furnace.getTemperature()));
      // ESP32
      espSerial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + ":" + String(furnace.getTemperature()));
      inputBuffer = "";
      lcd.setCursor(0, 1);
      lcd.print("0");
      furnace.startTimeSet();
      //ESP32
      espSerial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()));

      break;
    default:
      if (temperature >= MAX_TEMPERATURE) {  // Если значение больше, то оно стирается и на его месте появляется "0     "
        inputBuffer = "";
        temperature = 0;
        furnace.setTemperature(temperature);
      } else {
        lcd.setCursor(0, 0);
        temperature = switcher(key).toInt();
        furnace.setTemperature(temperature);
        lcd.print(temperature);
      }
  }
}

void temperatureIncrease() {
  unsigned int setted_temperature = furnace.getTemperature();
  unsigned int actual_temperature = furnace.getActualTemperature();

  timeMillisCurrent = millis();

  if (actual_temperature <= setted_temperature - TEMPERATURE_INCREASE) {
    if (timeMillisCurrent - timeMillisPrevious >= INTERVAL) {
      actual_temperature += TEMPERATURE_INCREASE;
      timeMillisPrevious = timeMillisCurrent;
    }
  } else if (actual_temperature <= setted_temperature) {
    if (timeMillisCurrent - timeMillisPrevious >= (setted_temperature - actual_temperature) * INTERVAL / TEMPERATURE_INCREASE) {
      unsigned int smth = ((setted_temperature - actual_temperature) * INTERVAL / TEMPERATURE_INCREASE);
      Serial.println("Starts in " + String(smth) + " ms");
      actual_temperature += setted_temperature - actual_temperature;
      timeMillisPrevious = timeMillisCurrent;
      //ESP32
      Serial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + "," + actual_temperature + "," + setted_temperature);
      espSerial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + "," + actual_temperature + "," + setted_temperature);
      furnace.startCountdown();
    }
  }
  furnace.updateTemperature(actual_temperature);
  lcd.setCursor(6, 0);
  lcd.print(actual_temperature);

  if (actual_temperature >= temperature_treshold) {
    //ESP32
    Serial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + "," + actual_temperature + "," + setted_temperature);
    espSerial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + "," + actual_temperature + "," + setted_temperature);
    temperature_treshold += temperature_treshold_increase;
  }
}

void countdown() {

  long timer = furnace.getTimer();
  timeMillisCurrent = millis();

  if (timer == 0) {
    furnace.endProgram();
    return;
  }

  bool isTimerChanged = false;

  if (timeMillisCurrent - timeMillisPrevious >= INTERVAL) {
    timeMillisPrevious = timeMillisCurrent;
    timer--;
    furnace.setTimer(timer);
    isTimerChanged = true;
    if (timer == 0) {
      furnace.endProgram();
    }
  }

  if (isTimerChanged) {
    lcd.setCursor(6, 1);
    if ((int)furnace.getCurrentState() == 0) {
      lcd.print(String(timer) + "   ");
    } else {
      lcd.print(transferToHours(String(timer)));
    }
  }

  if (timeMillisCurrent - previousMillisSendingInterval >= SENDING_INTERVAL) {
    previousMillisSendingInterval = timeMillisCurrent;
    //ESP32
    espSerial.println(String(furnaceId) + "," + stateOf(furnace.getCurrentState()) + "," + furnace.getActualTemperature() + "," + furnace.getTemperature() + "," + furnace.getTimer() + "," + furnace.getTime());
  } else if (timeMillisCurrent - previousTemperatureJumpAt >= TEMPERATURE_UPDATE_INTERVAL) {
      previousTemperatureJumpAt = timeMillisCurrent;
      unsigned int c_temperature = furnace.getActualTemperature();
      unsigned int new_temp = temperatureJump(c_temperature);
      furnace.updateTemperature(new_temp);
      lcd.setCursor(6, 0);
      lcd.print(String(new_temp) + "   ");
  }
}

unsigned int temperatureJump(unsigned int t) {
  int sign = (random(0, 2) == 1) ? 1 : -1;
  int diff = random(0,8);
  return t + (diff * sign);
}
