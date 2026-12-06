

import json
import os
import sys

import paho.mqtt.client as mqtt
import psycopg2


# -------------------- CONFIGURATION MQTT --------------------

MQTT_BROKER = os.getenv("MQTT_BROKER", "broker.hivemq.com")
MQTT_PORT = int(os.getenv("MQTT_PORT", "1883"))
MQTT_TOPIC = os.getenv("MQTT_TOPIC", "thermoguard/edge/telemetry")

# -------------------- CONFIGURATION POSTGRESQL --------------------

DB_HOST = os.getenv("DB_HOST", "localhost")
DB_PORT = int(os.getenv("DB_PORT", "5432"))
DB_NAME = os.getenv("DB_NAME", "thermoguard")
DB_USER = os.getenv("DB_USER", "postgres")
DB_PASSWORD = os.getenv("DB_PASSWORD", "1234")  # Remplacez si necessaire


# -------------------- REQUETE SQL --------------------

INSERT_SQL = """
INSERT INTO public.sensor_data (
    temperature_interieure,
    temperature_exterieure,
    humidite_interieure,
    debit_air,
    consigne_ia,
    cooling,
    alarm
) VALUES (%s, %s, %s, %s, %s, %s, %s)
"""


# -------------------- NORMALISATION DES DONNEES --------------------

def first(data, *keys, default=None):
    """Retourne la premiere valeur presente parmi les cles indiquees."""
    for key in keys:
        if key in data and data[key] is not None:
            return data[key]
    return default


def as_float(data, label, *keys):
    value = first(data, *keys)
    if value is None:
        raise ValueError(
            f"Champ manquant : {label}. Cles acceptees : {keys}"
        )
    return float(value)


def as_bool(value):
    if value is None:
        return False
    if isinstance(value, bool):
        return value
    if isinstance(value, (int, float)):
        return value != 0
    if isinstance(value, str):
        value = value.strip().lower()
        if value in ("true", "1", "on", "yes", "oui", "active", "actif"):
            return True
        if value in ("false", "0", "off", "no", "non", "inactive", "inactif"):
            return False
    raise ValueError(f"Valeur booleenne invalide : {value!r}")


def normalize(payload):
    """Convertit le JSON ESP32 en valeurs correspondant aux colonnes SQL."""
    if not isinstance(payload, dict):
        raise ValueError("Le message MQTT doit etre un objet JSON.")

    if isinstance(payload.get("data"), dict):
        payload = payload["data"]

    tin = as_float(
        payload, "temperature_interieure",
        "temperature_interieure", "temp_room_c", "tin", "temperature_inside"
    )
    tout = as_float(
        payload, "temperature_exterieure",
        "temperature_exterieure", "temp_cell_c", "tout", "temperature_outside"
    )
    humidity = as_float(
        payload, "humidite_interieure",
        "humidite_interieure", "humidity", "rh", "rh_pct", "humidite"
    )
    airflow = as_float(
        payload, "debit_air",
        "debit_air", "airflow", "airflow_m3h", "air_m3h", "air"
    )

    setpoint_raw = first(
        payload, "consigne_ia", "consigne", "prediction",
        "predicted_setpoint", "setpoint"
    )
    setpoint = None if setpoint_raw is None else float(setpoint_raw)

    cooling = as_bool(first(
        payload, "cooling", "refroidissement", default=False
    ))
    alarm = as_bool(first(
        payload, "alarm", "alarme", default=False
    ))

    return tin, tout, humidity, airflow, setpoint, cooling, alarm


# -------------------- INSERTION POSTGRESQL --------------------

def insert_telemetry(payload):
    values = normalize(payload)

    with psycopg2.connect(
        host=DB_HOST,
        port=DB_PORT,
        dbname=DB_NAME,
        user=DB_USER,
        password=DB_PASSWORD,
        connect_timeout=5
    ) as conn:
        with conn.cursor() as cur:
            cur.execute(INSERT_SQL, values)

    return values


# -------------------- CALLBACK MQTT --------------------

def on_connect(client, userdata, flags, reason_code, properties):
    """Appelee lorsque le client Python se connecte au broker MQTT."""
    if reason_code == 0:
        print(
            f"[MQTT] Connexion reussie : {MQTT_BROKER}:{MQTT_PORT}",
            flush=True
        )
        result, _ = client.subscribe(MQTT_TOPIC)
        if result == mqtt.MQTT_ERR_SUCCESS:
            print(f"[MQTT] Abonne au topic : {MQTT_TOPIC}", flush=True)
        else:
            print(f"[MQTT] Echec abonnement, code : {result}", flush=True)
    else:
        print(f"[MQTT] Echec connexion, code : {reason_code}", flush=True)


def on_message(client, userdata, msg):
    """Appelee a chaque message publie sur le topic souscrit."""
    raw_message = msg.payload.decode("utf-8", errors="replace")

    try:
        payload = json.loads(raw_message)
        values = insert_telemetry(payload)

        print(
            "[POSTGRES] Donnees enregistrees | "
            f"Tin={values[0]:.1f} C | "
            f"Tout={values[1]:.1f} C | "
            f"RH={values[2]:.1f} % | "
            f"Air={values[3]:.0f} m3/h | "
            f"Consigne={values[4]} | "
            f"Cooling={values[5]} | Alarm={values[6]}",
            flush=True
        )

    except json.JSONDecodeError as exc:
        print(f"[ERREUR JSON] {exc}", flush=True)
        print(f"[DEBUG] Message recu : {raw_message}", flush=True)

    except (ValueError, TypeError, KeyError) as exc:
        print(f"[ERREUR FORMAT MQTT] {exc}", flush=True)
        print(f"[DEBUG] Message recu : {raw_message}", flush=True)

    except psycopg2.Error as exc:
        print(f"[ERREUR POSTGRESQL] {exc}", flush=True)

    except Exception as exc:
        print(f"[ERREUR] {type(exc).__name__} : {exc}", flush=True)


# -------------------- PROGRAMME PRINCIPAL --------------------

def main():
    print("=== ThermoGuard AIoT : MQTT -> PostgreSQL ===", flush=True)
    print(
        f"[CONFIG] Broker={MQTT_BROKER}:{MQTT_PORT} | Topic={MQTT_TOPIC}",
        flush=True
    )
    print(
        f"[CONFIG] Database={DB_HOST}:{DB_PORT}/{DB_NAME}",
        flush=True
    )

    if "equipeXX" in MQTT_TOPIC:
        print(
            "[ATTENTION] equipeXX est encore un placeholder. "
            "Remplacez-le par le topic exact utilise par l'ESP32.",
            flush=True
        )

    # Verifier PostgreSQL et la presence de la table
    try:
        with psycopg2.connect(
            host=DB_HOST,
            port=DB_PORT,
            dbname=DB_NAME,
            user=DB_USER,
            password=DB_PASSWORD,
            connect_timeout=5
        ) as conn:
            with conn.cursor() as cur:
                cur.execute("SELECT to_regclass('public.sensor_data')")
                table_name = cur.fetchone()[0]

                if table_name is None:
                    raise RuntimeError(
                        "La table public.sensor_data est introuvable."
                    )

        print(
            "[POSTGRES] Connexion reussie ; table sensor_data trouvee.",
            flush=True
        )

    except Exception as exc:
        print(f"[ERREUR POSTGRESQL] {exc}", flush=True)
        print(
            "Verifiez DB_NAME, DB_USER, DB_PASSWORD, PostgreSQL "
            "et la table sensor_data.",
            flush=True
        )
        return

    # Creer le client MQTT Paho 2.x
    client = mqtt.Client(
        callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
        client_id="ThermoGuardPythonSubscriber",
        protocol=mqtt.MQTTv311
    )

    # Les callbacks sont definis plus haut dans le fichier
    client.on_connect = on_connect
    client.on_message = on_message
    client.reconnect_delay_set(min_delay=1, max_delay=30)

    try:
        print("[MQTT] Connexion au broker...", flush=True)
        client.connect(MQTT_BROKER, MQTT_PORT, keepalive=60)
        print(
            "[SYSTEME] En attente des messages MQTT. "
            "Appuyez sur Ctrl+C pour arreter.",
            flush=True
        )
        client.loop_forever()

    except KeyboardInterrupt:
        print("\n[SYSTEME] Arret demande par utilisateur.", flush=True)

    except Exception as exc:
        print(f"[ERREUR MQTT] {type(exc).__name__} : {exc}", flush=True)

    finally:
        client.disconnect()


if __name__ == "__main__":
    main()
