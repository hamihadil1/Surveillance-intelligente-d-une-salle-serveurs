import json
import random
import time
import paho.mqtt.client as mqtt

BROKER_HOST = "localhost"
BROKER_PORT = 1883
MQTT_USER = "edge_node"
MQTT_PASS = "edge_node" # match your Mosquitto passwordfile
TOPIC = "thermoguard/edge/telemetry"

SCENARIOS = [
    ("NORMAL",  0, 4.2,  2.8,  78.0, 12.5),
    ("COOLING", 1, 8.5,  6.9,  82.0, 18.0),
    ("ALARM",   2, 14.0, 12.4, 89.0, 4.5),
]

def on_connect(client, userdata, flags, reason_code, properties):
    print(f"[MQTT] on_connect rc={reason_code}")

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="wokwi_emu_edge_node")
client.username_pw_set(MQTT_USER, MQTT_PASS)
client.on_connect = on_connect          # <-- attach here, before connect()
client.connect(BROKER_HOST, BROKER_PORT, keepalive=60)
client.loop_start()

try:
    i = 0
    while True:
        state, pred, t_room, t_cell, hum, debit = SCENARIOS[i % len(SCENARIOS)]
        payload = {
            "temp_room_c": round(t_room + random.uniform(-0.4, 0.4), 2),
            "temp_cell_c": round(t_cell + random.uniform(-0.3, 0.3), 2),
            "humidity": round(hum + random.uniform(-1.5, 1.5), 1),
            "debit_air": round(debit + random.uniform(-0.8, 0.8), 2),
            "prediction": pred,
            "state": state,
            "inference_us": random.randint(180, 650),
        }
        info = client.publish(TOPIC, json.dumps(payload), qos=1)
        info.wait_for_publish()
        print(f"[PUBLISHED] {state} -> {payload}")
        i += 1
        time.sleep(3)
except KeyboardInterrupt:
    print("\nStopping emulator...")
finally:
    client.loop_stop()
    client.disconnect()