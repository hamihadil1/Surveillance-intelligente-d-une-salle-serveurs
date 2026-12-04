
import json
import os
import paho.mqtt.client as mqtt
import psycopg2

MQTT_BROKER = os.getenv("MQTT_BROKER", "broker.hivemq.com")
MQTT_PORT = int(os.getenv("MQTT_PORT", "1883"))
MQTT_TOPIC = os.getenv("MQTT_TOPIC", "thermoguard/edge/telemetry")

DB_HOST = os.getenv("DB_HOST", "127.0.0.1")
DB_PORT = os.getenv("DB_PORT", "5432")
DB_NAME = os.getenv("DB_NAME", "thermoguard")
DB_USER = os.getenv("DB_USER", "postgres")
DB_PASSWORD = os.getenv("DB_PASSWORD", "1234")

conn = psycopg2.connect(
    host=DB_HOST,
    port=DB_PORT,
    dbname=DB_NAME,
    user=DB_USER,
    password=DB_PASSWORD,
)
cursor = conn.cursor()


def on_connect(client, userdata, flags, reason_code, properties=None):
    print(f"Connecté au Broker MQTT ({reason_code}) sur {MQTT_TOPIC}", flush=True)
    client.subscribe(MQTT_TOPIC)


def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode("utf-8"))
        print("Reçu :", payload, flush=True)

        humidity_val = payload.get("humidity")
        humidity_param = float(humidity_val) if humidity_val is not None else None

        query = """
            INSERT INTO telemetry_logs (
                tier, temp_room_c, temp_cell_c, humidity, t_meas_std, t_cel_std,
                prediction, state, inference_us
            )
            VALUES (%s, %s, %s, %s, %s, %s, %s, %s, %s)
        """
        cursor.execute(
            query,
            (
                payload.get("tier", "edge"),
                float(payload["temp_room_c"]),
                float(payload["temp_cell_c"]),
                humidity_param,
                payload.get("t_meas_std"),
                payload.get("t_cel_std"),
                int(payload["prediction"]),
                str(payload["state"]),
                float(payload["inference_us"]),
            ),
        )
        conn.commit()
    except Exception as e:
        conn.rollback()
        print("Erreur d'insertion :", e, flush=True)

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.on_connect = on_connect
client.on_message = on_message

client.connect(MQTT_BROKER, MQTT_PORT, keepalive=60)
client.loop_forever()