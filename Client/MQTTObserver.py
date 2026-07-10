import json
import paho.mqtt.client as mqtt
from Parameters import Parameters

def on_message(client, userdata, msg) :
    text = msg.payload.decode('utf-8')
    print(f"{msg.topic} {text}")
    userdata.parseLine(text)

def on_connect(client, userdata, flags, reason_code, properties) :
    print(f"Connected to mqtt with result code {reason_code}")
    client.subscribe("raspberry/furnace/esp32")
    

class MQTTObserver:
    def __init__(self, db_connection):
        self.furnaces = {}
        self.db_conn = db_connection
        pass
    
    def subscribe(self) :
        mqttc = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, userdata=self)
        mqttc.username_pw_set("PC", "123")
        mqttc.on_connect = on_connect
        mqttc.on_message = on_message

        mqttc.connect("192.168.0.253", 1883, 60)
        mqttc.subscribe("raspberry/furnace/esp32")
        mqttc.loop_forever()
    
    def parseLine(self, line:str) :
        #raspberry/furnace/esp32 2026-06-21 19:41:37 {"fId":"1","state":"Countdown","actual_temperature":"780","program_temperature":"780","timer":"57","program_time":"60"}
        try: 
            if line.__contains__("message"):
                return
            
            parts = line.split(" ", 3)
            date_str = parts[0]
            time_str = parts[1]
            full_date = f"{date_str} {time_str}"
            print(f"full_date is {full_date}")
            # full_date = 2026-06-21 19:41:37
            json_str = parts[2]
            print(json_str)
            raw_data = json.loads(json_str)
            #{"fId":"1","state":"Countdown","actual_temperature":"780","program_temperature":"780","timer":"57","program_time":"60"}
            f_id = raw_data["fId"]
            state = raw_data["state"]
            
            def cleanLine(value) :
                if value is None or value == "" :
                    return None
                return int(value)
            act_temp =  cleanLine(raw_data["actual_temperature"])
            prog_temp = cleanLine(raw_data["program_temperature"])
            timer =     cleanLine(raw_data["timer"])
            prog_time = cleanLine(raw_data["program_time"])
            
            if (f_id not in self.furnaces) :
                self.furnaces[f_id] = Parameters(
                    dateTime = full_date, fId = f_id, state = state, 
                    actual_temperature = act_temp, program_temperature = prog_temp,
                    timer = timer, program_time = prog_time
                )
            else :
                self.furnaces[f_id].updateParameters(
                    full_date, state, act_temp, prog_temp, timer, prog_time
                )
            
            furnace = self.furnaces[f_id]
            cursor = self.db_conn.cursor()

            furnace.insertIntoStateTable(cursor)
            
            if state == "EOP" :
                furnace.program_id = None
            elif state == "Countdown" :
                print (f"[OBSERVER] countdown is {state == "Countdown"}")
                if furnace.program_id is None :
                    furnace.createNewProgram(cursor)        
                furnace.insertProgramIntoData(cursor)
            
            self.db_conn.commit()
            cursor.close()
        except Exception as e :
            print(f"ERROR: {e}")
            self.db_conn.rollback()
        
    def createParameters(line : str):
        #raspberry/furnace/esp32 2026-06-21 19:41:42 {"fId":"1","state":"Countdown","actual_temperature":"780","program_temperature":"780","timer":"52","program_time":"60"}
        brakets = line.split(" ", 3)[3]
        state = brakets.split(",", 2)[1]
        state_value = state.split(":")[1].replace("\"", "")
        if state_value == "START" :
            pars : Parameters 
        