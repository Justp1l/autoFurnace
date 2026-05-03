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

byte rowPins[ROWS] = { 5, 4, 3, 2 };  //к каким выводам подключаем управление строками
byte colPins[COLS] = { 6, 7, 8, 9 };  //к каким выводам подключаем управление столбцами

// передаем все эти данные библиотеке:
Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);
// создаём собственный символ градуса
byte degreeSymbol[] = { B00111, B00101, B00111, B00000, B00000, B00000, B00000, B00000 };

// Вывод строки
String str = "";

// Обознаечние для часов и минут пойдут в отображение
String timeInterval[] = { "min", " hr" };
String display = "";  // можно удалять?
// Переменная, которая указывает на текущее состояние времени (1 - hr, 0 - min). Ссылка на timeInterval[]
int iter = 0;

// state of temperature (0) and time (1). If one of parameters is specified state of it in array is true
bool tStates[] = { false, false };

// state of degrees and time
bool hideState = false;

//pause
bool isPaused = false;

// Внешнее поле температуры и времени
// Время
String time = "";
int tIter = 4;
long timer = 0;

// Неблокирующий отсчёт времени
unsigned long timeMillisPrevious = 0;
unsigned long timeMillisCurrent = 0;
const long interval = 1000;

// Температура
unsigned int temperature = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);  // устанавливаем дисплей

void setup() {
  lcd.begin(16, 2);
  lcd.createChar(0, degreeSymbol);
  Serial.begin(9600);  // запускаем отладочный вывод в монитор порта
  //display = timeInterval[iter];  // выставляем начальное обозначение времени
  lcd.init();
  lcd.backlight();  // Включаем подсветку дисплея
  lcd.print("Enter parametrs");
  lcd.setCursor(2, 1);
  lcd.print("(temp, time)");
}

void loop() {
  char customKey = customKeypad.getKey();  //записывем нажатый символ
  if (customKey) {
    Serial.println("\"" + String(customKey) + "\" is pressed");
    if (hideState == false) {
      lcd.clear();
      lcd.setCursor(14, 0);
      lcd.write(0);
      lcd.print("C");
      lcd.setCursor(13, 1);
      lcd.print(timeInterval[iter]);
      hideState = true;
    }
    if (customKey == '^') {
      if (iter == 1) {  //hr
        lcd.setCursor(13, 1);
        iter = 0;
        lcd.print(timeInterval[iter]);
        lcd.setCursor(0, 1);
        if (time == "") {
          lcd.print("        ");
        } else {
          Serial.println(time + " -to Minutes> " + transferToMinutes(time));
          time = transferToMinutes(time);
          lcd.print(time + "        ");
        }
      } else {  // min
        lcd.setCursor(13, 1);
        iter = 1;
        lcd.print(timeInterval[iter]);
        lcd.setCursor(0, 1);
        if (time == "") {
          lcd.print("00:00 ");
        } else {
          Serial.println(time + " -to Hours> " + transferToHours(time));
          time = transferToHours(time);
          lcd.print(time + "    ");
        }
      }
    } else if (customKey == '|') {
      if (iter == 0) {
        lcd.setCursor(13, 1);
        iter = 1;
        lcd.print(timeInterval[iter]);
      } else {
        lcd.setCursor(13, 1);
        iter = 0;
        lcd.print(timeInterval[iter]);
      }
    }
  }

  // Обработка событий для температуры
  // Если что-то нажато, но это не Enter и у нас не задано состояние 1 строки
  if (customKey && customKey != 'E' && customKey != 'D' && customKey != '^' && customKey != '|' && tStates[0] == false) {
    Serial.println("Rabotaem states = " + String(tStates[0]));
    if (temperature == 0) {
      lcd.setCursor(0, 0);
      temperature = switcher(customKey).toInt();
      lcd.print(temperature);
    } else if (temperature > 1800) {
      str = "";
      temperature = 0;
    } else if (temperature < 1800) {
      lcd.setCursor(0, 0);
      temperature = switcher(customKey).toInt();
      lcd.print(temperature);
    }
  } else if (customKey == 'E' && temperature > 0 && temperature < 1500 && tStates[0] == false) {
    Serial.println("Temp is " + String(temperature));
    tStates[0] = true;
    str = "";
    lcd.setCursor(0, 1);
    lcd.print("0");
  } else if (customKey == 'D' && tStates[0] == false) {
    str = "";
    lcd.setCursor(0, 0);
    lcd.print("     ");
    tIter = 4;
  }

  // отображение времени
  if (customKey && customKey != 'E' && customKey != '^' && customKey != '|' && tStates[0] == true && tStates[1] == false) {
    //Serial.println("Time editing: " + "state is " + String(tStates[1]) + " key is \"" + String(customKey) + "\" int is " + String(customKey).toInt());
    lcd.setCursor(0, 1);
    switcher(customKey);
    displayTime(iter, customKey);
  } else if (customKey == 'E' && tStates[0] == true && time != "") {
    int minutes = 0;
    if (iter == 0) { // min
     minutes = time.toInt();
    } else { // hr
    minutes = transferToMinutes(time).toInt();
    }
    Serial.println("time is " + String(minutes));
    if (iter == 0) {  // min
      //timer = time.toInt() * 60*1000 // ms
      timer = minutes;
    } else {
      timer = transferToMinutes(time).toInt();
    }
    tStates[1] = true;
  }

  // Обратный отсчёт

  if (tStates[0] == true && tStates[1] == true && time != "") {
    lcd.setCursor(6, 1);
    timeMillisCurrent = millis();
    if (timer > 0) {
      if (timeMillisCurrent - timeMillisPrevious >= interval) {
        timer--;
        timeMillisPrevious = timeMillisCurrent;
      }
    }
    if (iter == 0) {
      lcd.print(String(timer) + "   ");
    } else {
      lcd.print(transferToHours(String(timer)));
    }
  }
}

String switcher(char customKey) {
  str += customKey;
  return str;
}

void displayTime(int iter, char customKey) {
  switch (iter) {
    case 0:  // min
      if (customKey != 'D') {
        time += customKey;
        if (str.toInt() < 1000) {
          lcd.print(str);
        } else {
          str = "";
          time = "";
          lcd.print("0      ");
          lcd.setCursor(0, 1);
        }
      } else if (customKey == 'D' && !tStates[1]) {
        //Serial.print("TIME:" + transferToHours(time));
        str = "";
        time = "";
        tIter = 4;
        lcd.setCursor(0, 1);
        lcd.print("0      ");
      }
      break;
    case 1:  //hr
      lcd.setCursor(tIter, 1);
      if (customKey != 'D') {
        if (time == "") {
          time += customKey;
          lcd.print(customKey);
          tIter--;
        } else {
          time += customKey;
          if (time.length() == 3) {
            Serial.println("WWWW");
            tIter--;
            str = time.substring(0, 1) + ":" + time.substring(1, 3);
          }
          if (time.length() == 4) {
            str = time.substring(0, 2) + ":" + time.substring(2, 4);
          }
          lcd.setCursor(tIter, 1);
          tIter--;
          lcd.print(str);
        }
      } else if (customKey == 'D' && !tStates[1]) {
        str = "";
        time = "";
        tIter = 4;
        lcd.setCursor(0, 1);
        lcd.print("00:00  ");
        lcd.setCursor(0, 1);
      }
      break;
  }
}

unsigned long transferToMillis(unsigned int time) {
  if (iter == 0) {
    return time * (long(60) * long(1000));
  } else if (iter == 1) {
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

String invert(String str) {
  String answ = "";
  for (char a : str) {
    answ += a;
  }
  return answ;
}