#include "MQClient.h"

std::vector<String> splitByChar(String s, char c) {
  int pos = 0;
  std::vector<String> parts;
  while ((pos = s.indexOf(c)) != -1) {
    parts.push_back(s.substring(0, pos));
    s = s.substring(pos + 1);
  }
  parts.push_back(s);
  return parts;
}



String MQClient::parseServerInstructions(String data) {
  std::vector<String> parts = splitByChar(data, ':');
  String commandType = parts[0];
//   Serial.println("Message is " + data + " and command type is " + commandType);
  if (commandType == "Start") {
    //Trans Arduino
    return parts[1] + ":" + parts[2];
  } else if (commandType == "End") {
    //Trans Arduino
    return "EOP";
  } else if (commandType == "Pause") {
    //Trans Arduino
    return "PAUSE";
  } else {
    //Trans to Server
    Serial.println("!!!!!!!!!!!!!!!Command not found!!!!!!!!!!!!!!!!!!!");
    return "CNF";
  }
}


void MQClient::connectToMqtt() {
  _pubSubClient.setServer(_mqttIp, _mqttPort);
  _pubSubClient.setCallback([this](char* topic, byte* payload, unsigned int length) {
    String message;
    for (int i = 0; i < length; i++) {
      message += (char)payload[i];
    }
    this->handleMqttMessage(topic, message);
  });
  _pubSubClient.connect("1", _mqttUser, _mqttPass);
  if (_pubSubClient.connected()) {
    Serial.println("Connected to MQTT broker");
    publishJsonTo("raspberry/furnace/esp32", "{\"message\": \"ESP32 connected to MQTT broker\"}");
    _pubSubClient.subscribe("raspberry/furnace");
  } else {
    Serial.println("Failed to connect to MQTT broker");
  }
}

void MQClient::reconnectToMqtt() {
  if (!_pubSubClient.connected()) {
    if (_pubSubClient.connect("1", _mqttUser, _mqttPass)) {
      Serial.println("Connected to MQTT broker");
      _pubSubClient.subscribe("raspberry/furnace");
    } else {
      Serial.println("Failed to connect to MQTT broker");
    }
  }
}

void MQClient::publishJsonTo(String topic, String line) {
  if (_pubSubClient.connected()) {
    _pubSubClient.publish(topic.c_str(), line.c_str());
  } else {
    Serial.println("MQTT client not connected. Unable to publish message.");
  }
}

void MQClient::loop() {
  _pubSubClient.loop();
}