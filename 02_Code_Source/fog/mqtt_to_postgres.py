import json
import os
import sys
import time

import paho.mqtt.client as mqtt
import psycopg2


# -------------------- CONFIGURATION MQTT (OPTION C / E5) --------------------

MQTT_BROKER = os.getenv("MQTT_HOST", "broker.hivemq.com")
MQTT_PORT = int(os.getenv("MQTT_PORT", "1883"))
MQTT_TOPIC = os.getenv("MQTT_TOPIC", "thermoguard/edge/telemetry")
MQTT_USER = os.getenv("MQTT_USER", "").strip()
MQTT_PASSWORD = os.getenv("MQTT_PASSWORD", "")


# -------------------- CONFIGURATION POSTGRESQL --------------------

DB_HOST = os.getenv("PG_HOST") or os.getenv("DB_HOST", "127.0.0.1")
DB_PORT = int(os.getenv("PG_PORT") or os.getenv("DB_PORT", "5432"))
DB_NAME = os.getenv("PG_DB") or os.getenv("DB_NAME", "thermoguard")
DB_USER = os.getenv("PG_USER") or os.getenv("DB_USER", "thermoguard_user")
DB_PASSWORD = os.getenv("PG_PASSWORD") or os.getenv("DB_PASSWORD", "1234")


# -------------------- SCHEMA & REQUETE SQL --------------------

CREATE_TABLE_SQL = """
CREATE TABLE IF NOT EXISTS public.telemetry_logs (
    id SERIAL PRIMARY KEY,
    received_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    temp_room_c REAL NOT NULL,
    temp_cell_c REAL NOT NULL,
    humidity REAL NOT NULL,
    debit_air REAL,
    prediction INTEGER NOT NULL,
    state TEXT NOT NULL,
    inference_us BIGINT NOT NULL
);
"""

INSERT_SQL = """
INSERT INTO public.telemetry_logs (
    temp_room_c,
    temp_cell_c,
    humidity,
    debit_air,
    prediction,
    state,
    inference_us
) VALUES (%s, %s, %s, %s, %s, %s, %s);
"""


# -------------------- NORMALISATION DES DONNEES --------------------

def first(data, *keys, default=None):
    """Retourne la premiere valeur presente parmi les cles indiquees."""
    for key in keys:
        if key in data and data[key] is not None:
            return data[key]
    return default


def as_float(data, label, *keys, default=None, required=True):
    """Convertit un champ en float, avec gestion optionnelle d'une valeur par defaut."""
    value = first(data, *keys, default=default)
    if value is None:
        if required:
            raise ValueError(f"Champ manquant : {label}. Cles acceptees : {keys}")
        return None
    return float(value)


def as_int(data, label, *keys, default=None, required=True):
    """Convertit un champ en entier."""
    value = first(data, *keys, default=default)
    if value is None:
        if required:
            raise ValueError(f"Champ manquant : {label}. Cles acceptees : {keys}")
        return None
    return int(value)


def as_bool(value, default=False):
    """Convertit un booleen ou equivalent texte/numerique en bool."""
    if value is None:
        return default
    if isinstance(value, bool):
        return value
    if isinstance(value, (int, float)):
        return value != 0
    if isinstance(value, str):
        cleaned = value.strip().lower()
        if cleaned in ("true", "1", "on", "yes", "oui", "active", "actif", "anomalie", "anomaly"):
            return True
        if cleaned in ("false", "0", "off", "no", "non", "inactive", "inactif", "normal"):
            return False
    raise ValueError(f"Valeur booleenne invalide : {value!r}")


def normalize(payload):
    """Normalise le JSON recu de l'ESP32 vers les colonnes de telemetry_logs."""
    if not isinstance(payload, dict):
        raise ValueError("Le message MQTT doit etre un objet JSON.")

    if isinstance(payload.get("data"), dict):
        payload = payload["data"]

    temp_room_c = as_float(
        payload,
        "temp_room_c",
        "temp_room_c",
        "temperature_interieure",
        "tin",
        "temperature_inside",
    )
    temp_cell_c = as_float(
        payload,
        "temp_cell_c",
        "temp_cell_c",
        "temperature_exterieure",
        "tout",
        "temperature_outside",
    )
    humidity = as_float(
        payload,
        "humidity",
        "humidity",
        "humidite_interieure",
        "rh",
        "rh_pct",
        "humidite",
    )

    # Optionnel : reste compatible si un flux envoie un debit d'air
    debit_air = as_float(
        payload,
        "debit_air",
        "debit_air",
        "airflow",
        "airflow_m3h",
        "air_m3h",
        "air",
        default=None,
        required=False,
    )

    # Prediction TinyML (0 ou 1)
    pred_raw = first(payload, "prediction", "pred", "consigne_ia", "consigne")
    if pred_raw is not None:
        prediction = int(pred_raw)
    else:
        prediction = 1 if as_bool(first(payload, "anomaly", "alarme", default=False)) else 0

    # Etat metier (NORMAL / ANOMALIE) : respecte aussi la regle prediction==1 OR humidity>=85%
    state_raw = first(payload, "state", "etat", "status")
    if state_raw is not None and str(state_raw).strip():
        state = str(state_raw).strip().upper()
    else:
        is_anomaly = (prediction == 1) or (humidity >= 85.0)
        state = "ANOMALIE" if is_anomaly else "NORMAL"

    # Temps d'inference en microsecondes (0 par defaut si absent)
    inference_us = as_int(
        payload,
        "inference_us",
        "inference_us",
        "latency_us",
        default=0,
        required=False,
    )

    return (
        temp_room_c,
        temp_cell_c,
        humidity,
        debit_air,
        prediction,
        state,
        inference_us,
    )


# -------------------- GESTION POSTGRESQL --------------------

class PostgresStore:
    """Maintient une connexion PostgreSQL active avec reconnexion automatique."""

    def __init__(self):
        self.conn = None

    def connect(self):
        while True:
            try:
                self.close()
                self.conn = psycopg2.connect(
                    host=DB_HOST,
                    port=DB_PORT,
                    dbname=DB_NAME,
                    user=DB_USER,
                    password=DB_PASSWORD,
                    connect_timeout=5,
                )
                self.conn.autocommit = False
                with self.conn.cursor() as cur:
                    cur.execute(CREATE_TABLE_SQL)
                self.conn.commit()
                print(
                    f"[POSTGRES] Connecte a {DB_HOST}:{DB_PORT}/{DB_NAME} ; table telemetry_logs prete.",
                    flush=True,
                )
                return
            except Exception as exc:
                print(f"[POSTGRES] Connexion impossible ({exc}). Nouvelle tentative dans 3s...", flush=True)
                time.sleep(3)

    def insert(self, values):
        for attempt in range(2):
            if self.conn is None or self.conn.closed:
                self.connect()
            try:
                with self.conn.cursor() as cur:
                    cur.execute(INSERT_SQL, values)
                self.conn.commit()
                return
            except psycopg2.Error as exc:
                try:
                    if self.conn and not self.conn.closed:
                        self.conn.rollback()
                except Exception:
                    pass
                print(f"[POSTGRES] Erreur insertion (tentative {attempt + 1}/2) : {exc}", flush=True)
                if attempt == 0:
                    self.connect()
                else:
                    raise

    def close(self):
        if self.conn is not None and not self.conn.closed:
            try:
                self.conn.close()
            except Exception:
                pass
        self.conn = None


store = PostgresStore()


# -------------------- CALLBACKS MQTT --------------------

def on_connect(client, userdata, flags, reason_code, properties):
    """Appelee lors de la connexion au broker Mosquitto."""
    if reason_code == 0:
        print(f"[MQTT] Connecte a {MQTT_BROKER}:{MQTT_PORT} (user='{MQTT_USER or 'anonymous'}').", flush=True)
        result, _ = client.subscribe(MQTT_TOPIC, qos=1)
        if result == mqtt.MQTT_ERR_SUCCESS:
            print(f"[MQTT] Abonne au topic '{MQTT_TOPIC}' (QoS 1).", flush=True)
        else:
            print(f"[MQTT] Echec d'abonnement (code={result}).", flush=True)
    else:
        print(f"[MQTT] Echec de connexion au broker (reason_code={reason_code}).", flush=True)


def on_disconnect(client, userdata, disconnect_flags, reason_code, properties):
    """Log la deconnexion MQTT ; Paho gere la reconnexion automatique."""
    if reason_code != 0:
        print(f"[MQTT] Deconnexion inattendue (reason_code={reason_code}). Reconnexion en cours...", flush=True)


def on_message(client, userdata, msg):
    """Traite chaque message recu et l'enregistre dans PostgreSQL."""
    raw_message = msg.payload.decode("utf-8", errors="replace")

    try:
        payload = json.loads(raw_message)
        values = normalize(payload)
        store.insert(values)

        print(
            "[POSTGRES] Enregistre | "
            f"Room={values[0]:.2f}C | "
            f"Cell={values[1]:.2f}C | "
            f"Hum={values[2]:.2f}% | "
            f"Air={values[3] if values[3] is not None else '-'} | "
            f"Pred={values[4]} | "
            f"State={values[5]} | "
            f"Inf={values[6]}us",
            flush=True,
        )

    except json.JSONDecodeError as exc:
        print(f"[ERREUR JSON] {exc} | Payload brut : {raw_message}", flush=True)

    except (ValueError, TypeError, KeyError) as exc:
        print(f"[ERREUR PAYLOAD] {exc} | Payload brut : {raw_message}", flush=True)

    except Exception as exc:
        print(f"[ERREUR TRAITEMENT] {type(exc).__name__} : {exc}", flush=True)


# -------------------- PROGRAMME PRINCIPAL --------------------

def validate_env():
    """Verifie la presence des secrets critiques en production."""
    if not DB_PASSWORD:
        print("[ERREUR CONFIG] La variable d'environnement DB_PASSWORD est obligatoire.", flush=True)
        sys.exit(1)
    if not MQTT_USER or not MQTT_PASSWORD:
        print("[ATTENTION] MQTT_USER ou MQTT_PASSWORD est vide (requis si allow_anonymous=false sur Mosquitto).", flush=True)


def main():
    validate_env()

    print("=== ThermoGuard Fog : MQTT -> PostgreSQL ===", flush=True)
    print(f"[CONFIG] Broker={MQTT_BROKER}:{MQTT_PORT} | Topic={MQTT_TOPIC}", flush=True)
    print(f"[CONFIG] DB={DB_HOST}:{DB_PORT}/{DB_NAME} (user={DB_USER})", flush=True)

    store.connect()

    client = mqtt.Client(
        callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
        client_id="thermoguard-fog-bridge",
        protocol=mqtt.MQTTv311,
    )

    if MQTT_USER:
        client.username_pw_set(MQTT_USER, MQTT_PASSWORD)

    client.on_connect = on_connect
    client.on_disconnect = on_disconnect
    client.on_message = on_message
    client.reconnect_delay_set(min_delay=1, max_delay=30)

    try:
        client.connect(MQTT_BROKER, MQTT_PORT, keepalive=60)
        print("[SYSTEME] En attente des messages MQTT (Ctrl+C pour arreter)...", flush=True)
        client.loop_forever()
    except KeyboardInterrupt:
        print("\n[SYSTEME] Arret demande par l'utilisateur.", flush=True)
    except Exception as exc:
        print(f"[ERREUR MQTT] {type(exc).__name__} : {exc}", flush=True)
    finally:
        try:
            client.disconnect()
        except Exception:
            pass
        store.close()


if __name__ == "__main__":
    main()