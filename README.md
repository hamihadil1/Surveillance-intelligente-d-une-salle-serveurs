# ThermoGuard AIoT
## Surveillance et refroidissement intelligent d’une salle de serveurs

**Projet académique – Master**  
**Domaine :** Internet des objets (IoT), Intelligence artificielle et Informatique décisionnelle.

---

## 1. Présentation du projet

ThermoGuard AIoT est un système intelligent de surveillance environnementale et d'aide à la décision pour une salle de serveurs.

Le système collecte les données environnementales, exécute un modèle de Machine Learning directement sur un ESP32, estime une consigne de température et applique des règles de démonstration pour la commande du refroidissement et le déclenchement d'une alarme.

Les données sont ensuite transmises via MQTT à un programme Python, qui les enregistre dans une base de données PostgreSQL afin de permettre leur consultation et leur analyse.

Le projet est développé et évalué dans un environnement de simulation Wokwi.

## 2. Objectifs

- Surveiller la température intérieure et extérieure.
- Mesurer l'humidité relative intérieure.
- Utiliser une valeur virtuelle de débit d'air.
- Estimer une consigne de température à l'aide d'un modèle Random Forest.
- Exécuter l'inférence directement sur ESP32 (Edge AI).
- Simuler la commande du refroidissement et de l'alarme.
- Transmettre les données par MQTT.
- Stocker les mesures dans PostgreSQL.
- Évaluer les performances du modèle sur un jeu de test.

## 3. Architecture du système

Le système est organisé en quatre parties principales :

1. **Edge – ESP32 :** acquisition des capteurs, calcul de la consigne IA et gestion des sorties.
2. **Communication – MQTT :** transmission des données vers le programme Python.
3. **Fog – Python :** réception et traitement des messages MQTT.
4. **Stockage – PostgreSQL :** conservation des données pour les analyses et les statistiques.

### Flux de données

```text
DHT22 intérieur ─────┐
DHT22 extérieur ─────┤
Potentiomètre ───────┤
                     ▼
                  ESP32
             Acquisition des données
             Inférence Random Forest
             Cooling / Alarm
                     │
                     ▼
                  MQTT
                     │
                     ▼
              Programme Python
                     │
                     ▼
                PostgreSQL
                     │
                     ▼
              pgAdmin / SQL
```

## 4. Matériel et environnement de simulation

| Composant | Fonction |
|---|---|
| ESP32 DevKit | Unité Edge |
| DHT22 intérieur | Température et humidité intérieures |
| DHT22 extérieur | Température extérieure |
| Potentiomètre | Simulation du débit d'air |
| LED bleue | Indication du refroidissement |
| LED rouge | Indication de l'alarme |
| OLED SSD1306 | Affichage local |
| Wokwi | Simulation électronique |

### Affectation des broches ESP32

| Élément | GPIO |
|---|---:|
| DHT22 intérieur | 4 |
| DHT22 extérieur | 25 |
| Potentiomètre (SIG) | 36 |
| LED bleue | 2 |
| LED rouge | 5 |
| OLED SDA | 21 |
| OLED SCL | 22 |

**Remarque :** le débit d'air affiché est une estimation virtuelle calculée à partir de la position du potentiomètre. Il ne s'agit pas d'une mesure réalisée par un véritable capteur de débit.

## 5. Intelligence artificielle

### Modèle utilisé

Le modèle retenu est un `RandomForestRegressor` composé de 10 arbres de décision et exporté sous forme de fichier C++ pour son exécution sur ESP32.

Les quatre variables d'entrée sont :

1. `temperature_interieure_C`
2. `temperature_exterieure_C`
3. `humidite_interieure_pct`
4. `debit_air_m3_h`

La variable cible est :

`consigne_reference_C`

### Dataset

Le dataset synthétique contient 10 000 observations générées avec une méthode reproductible et une graine aléatoire de 42.

Répartition des données :

| Ensemble | Nombre d'observations |
|---|---:|
| Train | 7 000 |
| Validation | 1 500 |
| Test | 1 500 |
| **Total** | **10 000** |

La séparation est effectuée selon une répartition 70 % / 15 % / 15 %, avec `random_state=42`.

### Comparaison des modèles

Résultats obtenus pendant l'entraînement :

| Modèle | MAE validation | RMSE validation | R² validation |
|---|---:|---:|---:|
| Linear Regression | 0.4231 °C | 0.5161 °C | 0.8921 |
| Random Forest | 0.1117 °C | 0.1408 °C | 0.9920 |

Résultats du Random Forest sur le jeu de test :

- MAE : 0.1146 °C
- RMSE : 0.1434 °C
- R² : 0.9919

Ces résultats évaluent l'apprentissage de la politique de référence synthétique. Ils ne démontrent pas que la consigne prédite représente une température optimale validée expérimentalement pour une salle de serveurs réelle.

## 6. Exécution sur Edge

Le modèle est intégré dans :

`03_Simulation/thermoguard_model.h`

Le jeu de test destiné à l'évaluation locale est intégré dans :

`03_Simulation/test_data.h`

Le programme ESP32 exécute les prédictions localement, sans envoyer les données à un service Cloud pour réaliser l'inférence.

Pour lancer l'évaluation Edge :

1. Démarrer la simulation Wokwi.
2. Ouvrir le Serial Monitor.
3. Envoyer la lettre `T`.
4. Consulter les résultats MAE, RMSE et la latence moyenne affichés.

## 7. Communication MQTT

Le protocole MQTT est utilisé pour transmettre les mesures de l'ESP32 vers le programme Python.

Paramètres de communication :

| Paramètre | Valeur |
|---|---|
| Broker | broker.hivemq.com |
| Port | 1883 |
| Topic | `thermoguard/edge/telemetry` |
| Protocole | MQTT |

Exemple de message JSON :

```json
{
  "temp_room_c": 24.0,
  "temp_cell_c": 18.0,
  "rh_pct": 50.0,
  "airflow_m3h": 100.0,
  "predicted_setpoint": 23.95,
  "cooling": false,
  "alarm": false
}
```

Le broker public est utilisé dans le cadre de la démonstration. Il ne doit pas être considéré comme une infrastructure sécurisée pour un déploiement industriel.

## 8. Stockage PostgreSQL

Les données reçues par Python sont enregistrées dans la base :

`thermoguard`

Table principale :

`public.sensor_data`

Structure utilisée :

| Colonne | Type | Description |
|---|---|---|
| id | bigint | Identifiant |
| timestamp | timestamp | Date et heure |
| temperature_interieure | double precision | Température intérieure |
| temperature_exterieure | double precision | Température extérieure |
| humidite_interieure | double precision | Humidité intérieure |
| debit_air | double precision | Débit d'air virtuel |
| consigne_ia | double precision | Consigne prédite |
| cooling | boolean | État du refroidissement |
| alarm | boolean | État de l'alarme |

### Exemple de requête SQL

Afficher les dernières mesures :

```sql
SELECT *
FROM public.sensor_data
ORDER BY id DESC
LIMIT 20;
```

Compter les états du refroidissement :

```sql
SELECT
    cooling,
    COUNT(*) AS nombre
FROM public.sensor_data
GROUP BY cooling;
```

Compter les états de l'alarme :

```sql
SELECT
    alarm,
    COUNT(*) AS nombre
FROM public.sensor_data
GROUP BY alarm;
```

## 9. Installation et lancement

### Prérequis

- Python 3
- PostgreSQL
- pgAdmin 4
- Wokwi
- Arduino IDE ou environnement de développement compatible ESP32
- Git

### Étape 1 – Préparer PostgreSQL

Créer une base de données nommée :

`thermoguard`

Vérifier que la table `public.sensor_data` existe et que sa structure correspond à celle décrite dans la section précédente.

### Étape 2 – Installer les dépendances Python

Dans PowerShell :

```powershell
py -m pip install paho-mqtt psycopg2-binary
```

### Étape 3 – Configurer la connexion

Vérifier les paramètres de connexion PostgreSQL dans :

`02_Code_Source/fog/mqtt_to_postgres.py`

Configurer les paramètres locaux de la base de données sans publier de mot de passe ou de donnée confidentielle dans GitHub.

### Étape 4 – Démarrer le programme Python

Depuis la racine du projet :

```powershell
cd 02_Code_Source/fog
py mqtt_to_postgres.py
```

Le programme doit établir la connexion PostgreSQL, se connecter au broker MQTT et s'abonner au topic :

`thermoguard/edge/telemetry`

### Étape 5 – Démarrer Wokwi

1. Ouvrir le projet ESP32 dans Wokwi.
2. Vérifier les connexions des capteurs et des sorties.
3. Démarrer la simulation.
4. Vérifier le statut MQTT dans le Serial Monitor.

### Étape 6 – Vérifier l'enregistrement

Lorsque les messages sont reçus, le programme Python affiche :

```text
[POSTGRES] Donnees enregistrees
```

Ouvrir pgAdmin et exécuter les requêtes SQL de la section précédente pour vérifier les enregistrements.

## 10. Organisation du dépôt

```text
Surveillance-intelligente-d-une-salle-serveurs/
│
├── README.md
│
├── 01_Rapport/
│   └── captures_e6/
│
├── 02_Code_Source/
│   ├── fog/
│   │   └── mqtt_to_postgres.py
│   │
│   └── ia/
│       └── ThermoGuard_Entrainement_Comparaison_Modeles.ipynb
│
├── 03_Simulation/
│   ├── diagram.json
│   ├── sketch_ThermoGuard_complet.ino
│   ├── thermoguard_model.h
│   └── test_data.h
│
└── 04_Donnees/
    ├── ThermoGuard_generation_dataset.py
    ├── ThermoGuard_dataset_synthetique_10000.csv
    ├── ThermoGuard_Preparation_Dataset.ipynb
    ├── train.csv
    ├── validation.csv
    └── test.csv
```

## 11. Limites et perspectives

### Limites

- Les essais sont réalisés en simulation Wokwi.
- Le débit d'air est représenté par une valeur virtuelle issue d'un potentiomètre.
- Le dataset est synthétique et ne représente pas un historique expérimental réel.
- La cible de référence est générée par une politique mathématique simulée.
- Les performances en dehors des plages de données d'entraînement ne sont pas garanties.
- Le broker MQTT public ne fournit pas, dans cette configuration de démonstration, une sécurité adaptée à un usage industriel.

### Perspectives

- Intégrer un véritable capteur de débit d'air.
- Tester le système sur un prototype physique.
- Collecter des données réelles provenant d'une salle de serveurs.
- Étudier la robustesse du modèle dans des conditions environnementales variées.
- Ajouter un Dashboard de supervision en temps réel.
- Comparer plus largement les placements Cloud, Fog et Edge.
- Étudier la consommation énergétique et les contraintes de ressources de l'ESP32.

## 12. Conclusion

ThermoGuard AIoT propose une architecture intégrée associant capteurs IoT, intelligence artificielle embarquée, communication MQTT et stockage PostgreSQL.

Le projet démontre la faisabilité technique d'une chaîne de surveillance et d'inférence locale dans un environnement simulé. Il constitue une base de travail pour une future expérimentation sur une installation physique.

---

## Informations du dépôt

**Nom du projet :** ThermoGuard AIoT  
**Dépôt GitHub :** https://github.com/hamihadil1/Surveillance-intelligente-d-une-salle-serveurs

**Mots-clés :** IoT, AIoT, ESP32, Edge AI, Random Forest, MQTT, PostgreSQL, Wokwi, Machine Learning, Smart Cooling.