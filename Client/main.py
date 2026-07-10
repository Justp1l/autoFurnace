import psycopg
import sys
from MQTTObserver import MQTTObserver 

def main() :
    connection = None
    try :
        print("[System] Инициализация подключения к базе данных...")
        connection = psycopg.connect(
            host = "localhost",
            dbname = "diplom",
            user = "oven_user",
            password = "123",
            port = 5432
        )
        print("[System] Успешное подключение к PostgreSQL.")
        observer  = MQTTObserver(connection)
        observer.subscribe()
    except psycopg.OperationalError as db_err:
        print(f"[Critical Error] Не удалось подключиться к базе данных: {db_err}")
        sys.exit(1)
        
    except KeyboardInterrupt:
        print("\n[System] Программа остановлена пользователем (Ctrl+C).")
        
    except Exception as e:
        print(f"[Critical Error] Непредвиденная ошибка в главном цикле: {e}")
        
    finally:
        # Важно: корректно закрываем соединение с БД при выходе из программы
        if connection is not None:
            connection.close()
            print("[System] Соединение с базой данных безопасно закрыто.")
            
if __name__ == "__main__":
    main()