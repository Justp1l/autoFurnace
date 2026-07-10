#include <sys/_locale.h>
#include "Program.h"

void Program::calculateProgramEnd(String minutesUntilEnd) {
  struct tm end_time;
  if (!getLocalTime(&end_time)) {
    Serial.println("ERROR: Unable to get current END_time");
    return;
  }
  int min = minutesUntilEnd.toInt();

  time_t end_unix = mktime(&end_time) + min * 60;
  localtime_r(&end_unix, &end_time);
  int end_year = end_time.tm_year + 1900;
  int end_month = end_time.tm_mon + 1;
  int end_day = end_time.tm_mday;
  int end_hour = end_time.tm_hour;
  int end_minute = end_time.tm_min;
  int end_second = end_time.tm_sec;
  char buffer[32];
  snprintf(buffer, sizeof(buffer), "%04d.%02d.%02d %02d:%02d:%02d",
           end_year,
           end_month,
           end_day,
           end_hour,
           end_minute,
           end_second);
  _programEnd = String(buffer);
}

String Program::getProgram() {
  char buffer[60];
  snprintf(buffer, sizeof(buffer), "%d||%s||%s||%d||%d||%b",
           _furnaceId,
           _programStart,
           _programEnd,
           _programTemperature,
           _programTime,
           _isActive);
  return String(buffer);
}