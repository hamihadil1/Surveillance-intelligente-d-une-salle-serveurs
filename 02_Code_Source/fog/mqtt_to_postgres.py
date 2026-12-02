import json
import os
import psycopg2
import paho.mqtt.client as mqtt

MQTT_BROKER = os.getenv("MQTT_BROKER", "broker.hivemq.com")
MQTT_PORT = int(os.getenv("MQTT_PORT", "1883"))
MQTT_TOPIC = os.getenv("MQTT_TOPIC", "thermoguard/edge/telemetry")

DB_HOST = os.getenv("DB_HOST", "localhost")
DB_PORT = os.getenv("DB_PORT", "5432")
DB_NAME = os.getenv("DB_NAME", "thermoguard")
DB_USER = os.getenv("DB_USER", "postgres")
DB_PASSWORD = os.getenv("DB_PASSWORD", "1234")


def insert_telemetry(data: dict):
    query = """
        INSERT INTO telemetry_logs (
            tier, temp_room_c, temp_cell_c, t_meas_std, t_cel_std,
            prediction, state, inference_us
        )
        VALUES (%s, %s, %s, %s, %s, %s, %s, %s)
    """
    values = (
        data.get("tier", "edge"),
        float(data["temp_room_c"]),
        float(data["temp_cell_c"]),
        data.get("t_meas_std"),
        data.get("t_cel_std"),
        int(data["prediction"]),
        str(data["state"]),
        float(data["inference_us"]),
    )
    with psycopg2.connect(
        host=DB_HOST,
        port=DB_PORT,
        dbname=DB_NAME,
        user=DB_USER,
        password=DB_PASSWORD,
    ) as conn:
        with conn.cursor() as cur:
            cur.execute(query, values)
        conn.commit()


def on_connect(client, userdata, flags, reason_code, properties=None):
    print(f"Connecté au broker ({reason_code}) sur {MQTT_TOPIC}", flush=True)
    client.subscribe(MQTT_TOPIC)


def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode("utf-8"))
        insert_telemetry(payload)
        print(
            f"Enregistré -> État: {payload.get('state')} | Salle: {payload.get('temp_room_c')}°C | Cellule: {payload.get('temp_cell_c')}°C",
            flush=True,
        )
    except Exception as exc:
        print(f"Erreur: {exc}", flush=True)


def main():
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(MQTT_BROKER, MQTT_PORT, keepalive=60)
    client.loop_forever()


if __name__ == "__main__":
    main()
