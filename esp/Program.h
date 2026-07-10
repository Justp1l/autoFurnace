#pragma once

#include "WString.h"
#include <Arduino.h>
#include <HardwareSerial.h>
#include <vector>
#include <WiFi.h>
#include <WiFiClient.h>
#include <PubSubClient.h>
#include <time.h>
#include <ArduinoJson.h>

void parseServerInstructions();

class Program {
private:
  int _furnaceId;
  String _programStart = "";
  String _programEnd = "";
  String _programTemperature, _programTime = "";
  String _actualTemperature, _actualTime = "";
  bool _isActive = false;
  String state = "IDLE";
public:
  Program(int fId)
    : _furnaceId(fId) {}
  void updateProgram();
  void calculateProgramEnd(String minutesUntilEnd);
  String getProgram();
};
