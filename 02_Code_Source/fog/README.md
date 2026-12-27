# Couche Fog — ThermoGuard (Option C + Exigence E5)

## Composants
- **Mosquitto (`eclipse-mosquitto:2`)** : broker MQTT local sécurisé par authentification (`passwd`) et règles d'accès (`acl`).
- **Tunnel TCP (ex. `ngrok tcp 1883`)** : expose le port `1883` du broker local vers Wokwi (Option C).
- **`mqtt_to_postgres.py`** : consomme `thermoguard/edge/telemetry` et insère les mesures dans `thermoguard.telemetry_logs`.
- **PostgreSQL (`postgres:16-alpine`)** : stockage local des logs de télémétrie.
- **Grafana (`grafana/grafana:latest`)** : tableau de bord local (`http://localhost:3000`) et surveillance du seuil d'humidité (`85 %`).

## Démarrage rapide
1. Copier `.env.example` vers `.env` et renseigner les mots de passe.
2. Générer `mosquitto/config/passwd` avec `mosquitto_passwd` pour `edge_node` et `fog_bridge`.
3. Lancer la pile : `docker compose up -d --build`.
4. Ouvrir le tunnel TCP vers le port `1883` et renseigner l'hôte/port obtenus dans le firmware ESP32.