#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <PubSubClient.h>

extern std::vector<String> splitByChar(String s, char c);

class MQClient {
private:
  WiFiClient _client;
  PubSubClient _pubSubClient;

  const char* _mqttIp;
  int _mqttPort;
  const char* _mqttUser;
  const char* _mqttPass;

public:
  // Constructor
  MQClient(const char* mqttIp, int mqttPort, const char* mqttUser, const char* mqttPass)
    : _mqttIp(mqttIp), _mqttPort(mqttPort), _mqttUser(mqttUser), _mqttPass(mqttPass), _pubSubClient(_client){};

  void connectToMqtt();
  void reconnectToMqtt();
  void handleMqttMessage(char* topic, String message);
  void publishJsonTo(String topic, String line);
  static String parseServerInstructions(String data);
  void loop();
};