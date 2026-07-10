def parseTime(line:str):
        #line example: 2026-06-21 19:41:42
        time = line.replace(" ", "T")
        return time + "+03:00"
    
class Parameters:
    
    def __init__(self, dateTime, fId, state, actual_temperature, program_temperature, timer, program_time):
        self.dateTime = parseTime(dateTime)
        self.fId = fId
        self.state = state
        self.actual_temperature = actual_temperature
        self.program_temperature = program_temperature
        self.timer = timer
        self.program_time = program_time
        self.program_id = None
        
    def __str__(self):        return f"{self.dateTime}: Furnace {self.fId} State={self.state}, Actual Temp={self.actual_temperature}, Program Temp={self.program_temperature}, Timer={self.timer}, Program Time={self.program_time}"

    def updateParameters(self, dateTime, state, actual_temperature = None, program_temperature = None, timer = None, program_time = None):
        self.dateTime = parseTime(dateTime)
        self.state = state
        if actual_temperature is not None:
            self.actual_temperature = actual_temperature   
        if program_temperature is not None:
            self.program_temperature = program_temperature 
        if timer is not None:
            self.timer = timer 
        if program_time is not None:
            self.program_time = program_time

    
    def insertIntoStateTable(self, cursor):
        try:
            cursor.execute("""INSERT INTO state (furnace_id, current_temperature, current_status, received_at) 
                                   VALUES                 (%s, %s, %s, %s);""", (self.fId, self.actual_temperature, self.state, self.dateTime))
        except Exception as e:
            print("Error inserting into state:", e)

    def createNewProgram(self, cursor):
        try :
            cursor.execute("""INSERT INTO programs (furnace_id, time_end, program_time, program_temperature)
                                VALUES                 (%s, %s, %s, %s)
                                RETURNING id;""", (self.fId, self.dateTime, self.program_time, self.program_temperature))
            self.program_id = cursor.fetchone()[0]
            print(f"Successfully inserted into programs. Id is {self.program_id}")
        except Exception as e:
            print("Error creating new Program and insetr it into programs: ", e)
    def endprogram(self, cursor) :
        if self.program_id is None :
            print(f"[PARAMETERS] : program_id is NONE")
            return
        try :
            cursor.execute("""UPDATE programs
                            SET time_end = %s
                            WHERE id = %s                            
                           """, (self.dateTime, self.program_id))
            print("programm Successfuly ended")
        except Exception as e:
            print("Error inserting into programs: ", e)
    def insertProgramIntoData(self, cursor):
        if self.program_id is None :
            print(f"[PARAMETERS] : program_id is NONE")
            return
        try: 
            cursor.execute("""INSERT INTO data (program_id, timer, temperature, current_status, received_at)
                            VALUES                 (%s, %s, %s, %s, %s);""", 
                    (self.program_id, self.timer, self.actual_temperature, self.state, self.dateTime))
            print("Successfully inserted into data")  
        except Exception as e:
            print("Error inserting into data: ", e)
            