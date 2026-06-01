#include "Furnace.h"

Furnace furnace;  // Стандартная печь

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
// --------------------------------------------------------------------------------------------------------------

// -------------------------------------------------НАСТРОЙКА----------------------------------------------------
void setup() {
  lcd.begin(16, 2);
  lcd.createChar(0, degreeSymbol);
  Serial.begin(9600);  // запускаем отладочный вывод в монитор порта
  //display = timeInterval[timeState];  // выставляем начальное обозначение времени
  lcd.init();
  lcd.backlight();  // Включаем подсветку дисплея
  lcd.print("Enter parametrs");
  lcd.setCursor(2, 1);
  lcd.print("(temp, time)");
}
// --------------------------------------------------------------------------------------------------------------

//-------------------------------ОБРАБОТКА ДЕЙСТВИЙ--------------------------------------------------------------
void loop() {
  char customKey = customKeypad.getKey();  // записывем нажатый символ

  if (customKey) {
    Serial.println("\"" + String(customKey) + "\" is pressed" + " Buffer is \"" + inputBuffer + "\" State is " + stateToString(furnace.getCurrentState()));
    //=============ВХОД В ЭКРАН НАСТРОЕК=============
    if (furnace.getCurrentState() == InputStage::STAGE_START_SCREEN) {
      lcd.clear();
      lcd.setCursor(14, 0);
      lcd.write(0);
      lcd.print("C");
      lcd.setCursor(13, 1);
      lcd.print(TIME_INTERVALS[timeState]);  // min/hr в зависимости от установленного интервала
      furnace.startTemperatureSet();
      Serial.print("temperature stage setted successfully");
    }
    //=============ИЗМЕНЕНИЕ ВРЕМЕННОГО ИНТЕРВАЛА=============
    if (furnace.getCurrentState() != InputStage::STAGE_START_SCREEN && furnace.getCurrentState() != InputStage::STAGE_END) {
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
        Serial.println(stateToString(furnace.getCurrentState()) + " Temp: " + furnace.getActualTemperature() + " Untill end: " + furnace.getTimer());
      } else if (furnace.getCurrentState() == InputStage::STAGE_HEATING || furnace.getCurrentState() == InputStage::STAGE_COUNTDOWN) {
        furnace.pause();
        Serial.println("PAUSE PROGRAM");
        Serial.println(stateToString(furnace.getCurrentState()) + " Temp: " + furnace.getActualTemperature() + " Untill end: " + furnace.getTimer());
      }
    }
  }

  // ------------------------TEMPERATURE INCREASE-----------------------------
  if (furnace.getCurrentState() == InputStage::STAGE_HEATING) {
    temperatureIncrease();
  }
  //--------------------------------------------------------------------------

  // Обратный отсчёт
  if (furnace.getCurrentState() == InputStage::STAGE_COUNTDOWN) {
    lcd.setCursor(6, 1);
    long timer = furnace.getTimer();
    timeMillisCurrent = millis();
    if (timer > 0) {
      if (timeMillisCurrent - timeMillisPrevious >= INTERVAL) {
        timer--;
        timeMillisPrevious = timeMillisCurrent;
      }
    }
    if ((int)furnace.getCurrentState() == 0) {
      lcd.print(String(timer) + "   ");
    } else {
      lcd.print(transferToHours(String(timer)));
    }
    furnace.setTimer(timer);
    if (timer == 0) {
      furnace.endProgram();
    }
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
      inputBuffer = "";
      lcd.setCursor(0, 1);
      lcd.print("0");
      furnace.startTimeSet();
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
  } else if (actual_temperature < setted_temperature) {
    unsigned int smth = ((setted_temperature - actual_temperature) * INTERVAL / TEMPERATURE_INCREASE);
    Serial.println("Starts in " + String(smth) + " ms");
    if (timeMillisCurrent - timeMillisPrevious >= (setted_temperature - actual_temperature) * INTERVAL / TEMPERATURE_INCREASE) {
      actual_temperature += setted_temperature - actual_temperature;
      timeMillisPrevious = timeMillisCurrent;
      furnace.startCountdown();
    }
  }
  furnace.updateTemperature(actual_temperature);
  lcd.setCursor(6, 0);
  lcd.print(actual_temperature);
}
