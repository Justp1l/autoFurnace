#include "ArduinoModules.h"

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
