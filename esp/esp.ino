#include "Program.h"
#include "MQClient.h"
#include "config.h"

HardwareSerial SerialESP32(2);
MQClient mqttClient(MQTT_IP, 1883, MQTT_USER, MQTT_PASS);
// Передача данных
struct Process {
  String process_fId;
  String process_state;
  String process_program_temperature, process_program_time;
  String process_actual_temperature, process_timer;

  Process()
    : process_fId(""), process_state("") {}

  Process(String _fId, String state, String _actual_temperature = "",
          String _program_temperature = "", String _actual_time = "", String _program_time = "")
    : process_fId(_fId), process_state(state), process_program_temperature(_program_temperature),
      process_program_time(_program_time), process_actual_temperature(_actual_temperature), process_timer(_actual_time) {}

  String toJson() {
    JsonDocument doc;
    if (doc["fId"] == "") {
      return "";
    }
    doc["fId"] = process_fId;
    doc["state"] = process_state;
    doc["actual_temperature"] = process_actual_temperature;
    doc["program_temperature"] = process_program_temperature;
    doc["timer"] = process_timer;
    doc["program_time"] = process_program_time;
    String jsonOutput;
    serializeJson(doc, jsonOutput);
    return jsonOutput;
  }

  static Process fromLine(const String& line) {
    Process p;
    std::vector<String> parts = splitByChar(line, ',');
    int count = parts.size();
    if (count < 2) {
      Serial.println("Line " + line + " is incorrect");
      return p;
    }

    p.process_fId = parts[0];
    p.process_state = parts[1];

    if (count >= 4) {
      p.process_actual_temperature = parts[2];
      p.process_program_temperature = parts[3];
    }

    if (count >= 4) {
      p.process_timer = parts[4];
      p.process_program_time = parts[5];
    }

    return p;
  }
};

struct ParsedTime {
  /*---------------------- Time ----------------------*/
  const char* NTPSERVER = "pool.ntp.org";  //ALT: 216.239.35.0
  const long DELAY_UTC = 3600 * 3;

  struct tm timeinfo;

  int current_year, current_month, current_day,
    current_hour, current_minute, current_second;
  /*--------------------------------------------------*/

  void setAndParseTime() {
    if (getLocalTime(&timeinfo)) {
      current_year = timeinfo.tm_year + 1900;
      current_month = timeinfo.tm_mon + 1;
      current_day = timeinfo.tm_mday;
      current_hour = timeinfo.tm_hour;
      current_minute = timeinfo.tm_min;
      current_second = timeinfo.tm_sec;
    }
  }

  String getCurrentTime() {
    char buffer[20];
    sprintf(buffer, "%04d-%02d-%02d %02d:%02d:%02d", current_year, current_month, current_day,
            current_hour, current_minute, current_second);
    return String(buffer);
  }
};
ParsedTime parsedTime;

void MQClient::handleMqttMessage(char* topic, String message) {
  if (String(topic) == "raspberry/furnace") {
    Serial.println("Received from Server: " + message);
    String commandToFurnace = this->parseServerInstructions(message);
    if (commandToFurnace != "CNF") {
      SerialESP32.println(commandToFurnace);
    }
  }
}

void setup() {
  delay(2500);
  Serial.begin(115200);
  SerialESP32.begin(9600, SERIAL_8N1, 16, 17);
  while (!Serial) {
    delay(10);
  }
  Serial.println("Start");
  initWiFi();
  //   Обычное время, летнее время, сервер, откуда берётся время
  configTime(ParsedTime().DELAY_UTC, 0, ParsedTime().NTPSERVER);
  mqttClient.connectToMqtt();
}

void loop() {

  mqttClient.reconnectToMqtt();
  mqttClient.loop();

  // ==============================TRANSMIT==============================
  if (Serial.available() > 0) {
    /* Обязательный формат данных: 
      F_Pause - Пауза
      F_Start:760:80 - Начало программы с Температурой 760 град и 80 минут
      F_End - Конец программы
      
      Для передачи на сервер:
      S_Command
    */
    String data = Serial.readStringUntil('\n');
    String token_data = data;
    char buf[data.length() + 1];
    data.toCharArray(buf, sizeof(buf));
    char* token = strtok(buf, "_");
    String line = data.substring(data.indexOf('_') + 1);
    Serial.println(String(token[0]) + " Transmit " + line + " to Furnace? " + String(token[0] == 'F'));
    if (token[0] == 'F') {
      // Отправка сообщеняи на печь или сервер с консоли Arduino IDE
      Serial.println("Transmit to Furnace: " + line);
      SerialESP32.println(line);

    } else if (token[0] == 'S') {
      // Отправка сообщения на сервер
      mqttClient.publishJsonTo("raspberry/furnace/esp32", data);
      Serial.println("Transmitting data: \n" + data);
    } else {
      Serial.println("Received token: " + String(token) + " is not recognized. Data: " + data);
    }
    Serial.println("Received from Serial: \n" + data);
  }

  // ==============================RECEIVE==============================
  /*Данные приходят в виде:
    1. id : SomeStage
    2. id : State : темп. печи / прог. темп , текущий отсчёт / время вып. прогр. !!! в State может быть пауза
    3. id : State : темп. печи / прог. темп 
<<<<<<< HEAD
    4. 
    
    TODO:
    1. Проблема с нагревом:

        отправлять данные в виде JSON, для этого сделать структуру Process, в котором будет:
        - id печи
        - состояние печи
        - программная температура
        - программное время
        - актуальные параметры
        - isActive
        - Опционально: id программы (можно вернуть из оригинальной db)

    2. Мисскоммуникация ардуино и ESP, в ардуинке много ненужных выводов 
=======
>>>>>>> 229535a (Added Readme.md)
  */
  if (SerialESP32.available()) {
    String data = SerialESP32.readStringUntil('\n');
    char buf[data.length() + 1];
    data.toCharArray(buf, sizeof(buf));
    // Проверка приходящей строки по UART
    // for (int i = 0; i < sizeof(buf); i++) {
    //   Serial.println("Buffer at " + String(i) + " is " + String(buf[i]) + " HEX- " + String(buf[i], HEX) + " and byte is " + String(byte(buf[i])));
    // }
    for (int i = 0; i < sizeof(buf); i++ ) {
      if (buf[i] == '\r') {
        buf[i] = '\0';
      }
    }
    if ((buf[0] - '0') > 0 && (unsigned char)buf[0] <= 126) {
      Serial.println("1: " + String(buf[0] - '0') + " " + String((buf[0] - '0') >= 0));
      Serial.println("2: " + String((int)buf[0]) + " " + String((int)buf[0] <= 126));
      String parsedCommand = Process::fromLine(String(buf)).toJson();
      if (parsedCommand != "{}" & parsedCommand != "") {
        parsedTime.setAndParseTime();
        mqttClient.publishJsonTo("raspberry/furnace/esp32", parsedTime.getCurrentTime() + " " + parsedCommand);
        Serial.println("Parsed and published furnace parameters: " + parsedCommand);
      }
      Serial.println("");
    }
  }
}

void initWiFi() {
  WiFi.mode(WIFI_MODE_STA);
  if (!WiFi.config(localIp, gateway, subnet, primaryDNS, secondaryDNS)) {
    Serial.println("Failed to configure");
  }
  WiFi.begin(SSID, WIFI_PASSWORD);
  Serial.println("Making connection with " + String(SSID));
  while (WiFi.status() != WL_CONNECTED) {
    Serial.println('.');
    delay(500);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Success!");
    Serial.print("Local ip is: ");
    Serial.println(WiFi.localIP());
  }
}
