#include <LiquidCrystal_I2C.h>

#include <Keypad.h>  // подключаем библиотеку для управление клавиатурой

const byte ROWS = 4;           // число строк у нашей клавиатуры
const byte COLS = 4;           // число столбцов у нашей клавиатуры
char hexaKeys[ROWS][COLS] = {  // здесь мы располагаем названия наших клавиш, как на клавиатуре,для удобства пользования
  { ' ', '1', '2', '3' },
  { '^', '4', '5', '6' },
  { '|', '7', '8', '9' },
  { ' ', 'D', '0', 'E' }
};

// создаём собственный символ градуса
byte degreeSymbol[] = { B00111, B00101, B00111, B00000, B00000, B00000, B00000, B00000 };

byte rowPins[ROWS] = { 5, 4, 3, 2 };  //к каким выводам подключаем управление строками
byte colPins[COLS] = { 6, 7, 8, 9 };  //к каким выводам подключаем управление столбцами

// передаем все эти данные библиотеке:
Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);

// ------------------------------ПАРАМЕТРЫ ПЕЧИ------------------------------------------------------------------
// Максимальная температура нагрева печи
const unsigned int MAX_TEMPERATURE = 1800;  // C
// Максимальное время программы
const unsigned int MAX_TIME = 999;  // min
// Временной интервал
const long INTERVAL = 1000;  // ms
// --------------------------------------------------------------------------------------------------------------
// ------------------------------ПЕРЕЧИСЛЕНИЯ--------------------------------------------------------------------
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
// --------------------------------------------------------------------------------------------------------------
// ------------------------------СОСТОЯНИЕ ПЕЧИ------------------------------------------------------------------
struct FurnaceState {
  InputStage stage = STAGE_START_SCREEN;
  TimeState timeState = MINUTES;
  bool isEditingStarted = false;

  // Температура печи в текущий момент
  unsigned int temperature = 0;
  String timeInput = "";
  long timeMinutes = 0;
  long timer = 0;

  int hrCursorColumn = 4;  // для красивого отображения часов

  bool isPaused = false;
};
// --------------------------------------------------------------------------------------------------------------

// // Вывод строки
String inputBuffer = "";

// Обознаечние для часов и минут пойдут в отображение
const String TIME_INTERVALS[] = { "min", " hr" };

// Неблокирующий отсчёт времени
unsigned long timeMillisPrevious = 0;
unsigned long timeMillisCurrent = 0;
// const long interval = 1000;

// -------------------------------------------------НАСТРОЙКА-----------------------------------------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);  // устанавливаем дисплей
FurnaceState furnaceState;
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
    Serial.println("\"" + String(customKey) + "\" is pressed");
    Serial.println("Buffer is \"" + inputBuffer + "\"");
    if (furnaceState.isEditingStarted == false) {
      lcd.clear();
      lcd.setCursor(14, 0);
      lcd.write(0);
      lcd.print("C");
      lcd.setCursor(13, 1);
      lcd.print(TIME_INTERVALS[(int)furnaceState.timeState]);  // min/hr в зависимости от установленного интервала
      furnaceState.stage = STAGE_TEMPERATURE;
      Serial.print("temperature stage setted successfully");
      furnaceState.isEditingStarted = true;
    }
    if (customKey == '^') {
      String stateTime = furnaceState.timeInput;  // Временная переменная температуры, показывающая на текущее состояние печи
      if ((int) furnaceState.timeState == 1) {     //hr
        lcd.setCursor(13, 1);
        furnaceState.timeState = 0;
        lcd.print(TIME_INTERVALS[(int)furnaceState.timeState]);  // min/hr в зависимости от установленного интервала
        lcd.setCursor(0, 1);
        if (stateTime == "") {
          lcd.print("        ");
        } else {
          Serial.println(stateTime + " -to Minutes> " + transferToMinutes(stateTime));
          stateTime = transferToMinutes(stateTime);  // Может быть баг с перерисовкой (stateTime / furnaceState.)
          furnaceState.timeInput = stateTime;
          lcd.print(stateTime + "        ");
        }
      } else {  // min
        lcd.setCursor(13, 1);
        furnaceState.timeState = 1;
        lcd.print(TIME_INTERVALS[(int)furnaceState.timeState]);  // min/hr в зависимости от установленного интервала
        lcd.setCursor(0, 1);
        if (stateTime == "") {
          lcd.print("00:00 ");
        } else {
          Serial.println(stateTime + " -to Hours> " + transferToHours(stateTime));
          stateTime = transferToHours(stateTime);
          furnaceState.timeInput = stateTime;
          lcd.print(stateTime + "    ");
        }
      }
    } else if (customKey == '|') {
      if ((int)furnaceState.timeState == 0) {
        lcd.setCursor(13, 1);
        furnaceState.timeState = 1;
        lcd.print(TIME_INTERVALS[(int)furnaceState.timeState]);  // min/hr в зависимости от установленного интервала
      } else {
        lcd.setCursor(13, 1);
        furnaceState.timeState = 0;
        lcd.print(TIME_INTERVALS[(int)furnaceState.timeState]);  // min/hr в зависимости от установленного интервала
      }
    }
  }

  // Обработка событий для температуры
  // Если что-то нажато, но это не Enter и у нас не задано состояние 1 строки
  if (customKey && customKey != 'E' && customKey != 'D' && customKey != '^' && customKey != '|' && furnaceState.stage == STAGE_TEMPERATURE) {
    Serial.println("It's temperature stage");
    unsigned int temperatureState = furnaceState.temperature;
    if (temperatureState == 0) {
      lcd.setCursor(0, 0);
      temperatureState = switcher(customKey).toInt();
      furnaceState.temperature = temperatureState;
      lcd.print(temperatureState);
    } else if (temperatureState > MAX_TEMPERATURE) {
      inputBuffer = "";
      temperatureState = 0;
      furnaceState.temperature = temperatureState;
    } else if (temperatureState < MAX_TEMPERATURE) {
      lcd.setCursor(0, 0);
      temperatureState = switcher(customKey).toInt();
      furnaceState.temperature = temperatureState;
      lcd.print(temperatureState);
    }
  } else if (customKey == 'E' && furnaceState.temperature > 0 && furnaceState.temperature < MAX_TEMPERATURE && furnaceState.stage == STAGE_TEMPERATURE) {
    Serial.println("Temp is " + String(furnaceState.temperature));
    furnaceState.stage = STAGE_TIME;
    inputBuffer = "";
    lcd.setCursor(0, 1);
    lcd.print("0");
  } else if (customKey == 'D' && furnaceState.stage == STAGE_TEMPERATURE) {
    inputBuffer = "";
    lcd.setCursor(0, 0);
    lcd.print("     ");
    furnaceState.hrCursorColumn = 4;
  }

  // отображение времени
  if (customKey && customKey != 'E' && customKey != '^' && customKey != '|' && furnaceState.stage == STAGE_TIME) {
    Serial.println("Time editing: state is " + String(furnaceState.stage) + " key is \"" + String(customKey) + "\" int is " + String(customKey).toInt());
    lcd.setCursor(0, 1);
    switcher(customKey);
    displayTime(furnaceState.timeMinutes, customKey);
  } else if (customKey == 'E' && furnaceState.stage == STAGE_TIME && furnaceState.timeInput != "") {
    int minutes = 0;
    if ((int)furnaceState.timeState == 0) {  // min
      furnaceState.timeMinutes = furnaceState.timeInput.toInt();
    } else {  // hr
      furnaceState.timeMinutes = transferToMinutes(furnaceState.timeInput).toInt();
    }
    furnaceState.timer = furnaceState.timeMinutes;
    Serial.println("time is " + String(furnaceState.timeMinutes));
    furnaceState.stage = STAGE_COUNTDOWN;
  }

  // Обратный отсчёт

  if (furnaceState.stage == STAGE_COUNTDOWN && furnaceState.timeInput != "") {
    lcd.setCursor(6, 1);
    long timer = furnaceState.timer;
    timeMillisCurrent = millis();
    if (timer > 0) {
      if (timeMillisCurrent - timeMillisPrevious >= INTERVAL) {
        timer--;
        timeMillisPrevious = timeMillisCurrent;
      }
    }
    if ((int)furnaceState.timeState == 0) {
      lcd.print(String(timer) + "   ");
    } else {
      lcd.print(transferToHours(String(timer)));
    }
    furnaceState.timer = timer;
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
      if (customKey != 'D') {
        furnaceState.timeInput += customKey;
        if (inputBuffer.toInt() < 1000) {
          lcd.print(inputBuffer);
        } else {
          inputBuffer = "";
          furnaceState.timeInput = "";
          lcd.print("0      ");
          lcd.setCursor(0, 1);
        }
      } else if (customKey == 'D' && furnaceState.stage == STAGE_TEMPERATURE) {
        //Serial.print("TIME:" + transferToHours(time));
        inputBuffer = "";
        furnaceState.timeInput = "";
        furnaceState.hrCursorColumn = 4;
        lcd.setCursor(0, 1);
        lcd.print("0      ");
      }
      break;
    case 1:  //hr
      lcd.setCursor(furnaceState.hrCursorColumn, 1);
      String timeInput = furnaceState.timeInput;
      if (customKey != 'D') {
        if (timeInput == "") {
          timeInput += customKey;
          lcd.print(customKey);
          furnaceState.hrCursorColumn--;
        } else {
          timeInput += customKey;
          if (timeInput.length() == 3) {
            furnaceState.hrCursorColumn--;
            inputBuffer = timeInput.substring(0, 1) + ":" + timeInput.substring(1, 3);
          }
          if (timeInput.length() == 4) {
            inputBuffer = timeInput.substring(0, 2) + ":" + timeInput.substring(2, 4);
          }
          lcd.setCursor(furnaceState.hrCursorColumn, 1);
          furnaceState.hrCursorColumn--;
          lcd.print(inputBuffer);
        }
        furnaceState.timeInput = timeInput;
      } else if (customKey == 'D' && furnaceState.stage == STAGE_TEMPERATURE) {
        inputBuffer = "";
        furnaceState.timeInput = "";
        furnaceState.hrCursorColumn = 4;
        lcd.setCursor(0, 1);
        lcd.print("00:00  ");
        lcd.setCursor(0, 1);
      }
      break;
  }
}

unsigned long transferToMillis(unsigned int time) {
  if ((int) furnaceState.timeState == 0) {
    return time * (long(60) * long(1000));
  } else if ((int) furnaceState.timeState == 1) {
    return time * long(60) * long(60) * long(1000);
  }
}

String transferToHours(String minutes) {
  int _minutes = minutes.toInt();
  int _hours = _minutes / 60;
  String hours = "";
  _minutes = _minutes - _hours * 60;
  if (_minutes < 10) {
    minutes = "0" + String(_minutes);
  } else {
    minutes = String(_minutes);
  }
  if (_hours < 10) {
    hours = "0" + String(_hours);
  } else {
    hours = String(_hours);
  }
  return hours + ":" + minutes;
}

String transferToMinutes(String hours) {
  int _hours = 0;
  int _minutes = hours.toInt();
  if (hours.length() > 2) {

    _hours = hours.substring(0, hours.length() - 2).toInt();
    //Serial.println("STROKE = " + hours);
    _minutes = hours.substring(hours.length() - 2).toInt();
  }
  //Serial.println("Hrs = " + String(_hours) + "; Min = " + String(_minutes));
  _minutes = _hours * 60 + _minutes;
  return String(_minutes);
}

String invert(String inputBuffer) {
  String answ = "";
  for (char a : inputBuffer) {
    answ += a;
  }
  return answ;
}