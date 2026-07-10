import paho.mqtt.client as mqtt

def on_publish(client, userdata, mid, reason_code, properties):
    print(f"mid is {mid}")
    
message_input : str = ""
mqttc = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
mqttc.on_publish = on_publish
mqttc.username_pw_set("PC", password="123")
mqttc.connect("192.168.0.253")
mqttc.loop_start()
while message_input != "exit":
    message_input = input("Enter message to publish: ")
    if message_input == "exit":
        break
    msg_info = mqttc.publish("raspberry/furnace", message_input, qos=1)
    # msg_info2 = mqttc.publish("raspberry/furnace", "my message2", qos=1)       
    msg_info.wait_for_publish()
    # msg_info2.wait_for_publish()
mqttc.disconnect()
mqttc.loop_stop()