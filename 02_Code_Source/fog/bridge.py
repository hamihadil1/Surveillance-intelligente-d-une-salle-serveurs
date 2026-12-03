import json
import paho.mqtt.client as mqtt
import psycopg2

# Connexion PostgreSQL
conn = psycopg2.connect(
    host="127.0.0.1",
    database="datacenter_db",
    user="admin_iot",
    password="password123"
)
cursor = conn.cursor()

def on_connect(client, userdata, flags, rc):
    print("Connecté au Broker MQTT avec le code :", rc)
    client.subscribe("datacenter/rack1/sensors")

def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode())
        print("Reçu :", payload)
        
        query = """
            INSERT INTO mesures_serveurs (node_id, temperature, humidite, debit_air,
            alerte_tinyml)
            VALUES (%s, %s, %s, %s, %s)
        """
        cursor.execute(query, (
            payload.get("node_id", "esp32_01"),
            payload["temperature"],
            payload["humidite"],
            payload["debit_air"],
            payload.get("alerte", 0)
        ))
        conn.commit()
    except Exception as e:
        print("Erreur d'insertion :", e)

client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

client.connect("localhost", 1883, 60)
client.loop_forever()