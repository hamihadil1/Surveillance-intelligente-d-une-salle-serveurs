# Dataset et Traitement des Données (E3 & E7)

## 1. Source des données
Le jeu de données utilisé est basé sur des données réelles de capteurs d'un Data Center (source : Kaggle - Data Centre Warm Channel Temperature prediction).
- **Fichier brut :** `final_dataset_std.csv` (43 variables, 27 013 échantillons).
- **Fichier nettoyé :** `clean_dataset.csv` (après suppression des valeurs NULL et des doublons).

## 2. Variables sélectionnées pour l'Edge (4 variables)
Pour respecter les contraintes mémoire de l'ESP32 (TinyML), nous avons sélectionné 4 variables essentielles :
- `T_MEAS-0` : Température mesurée de la salle.
- `T_celCC-0` : Température de la cellule de serveur.
- `P_ac-0` : Puissance de la climatisation (simule le flux d'air).
- `T_out-0` : Température extérieure.

## 3. Création de la variable cible (Label)
La variable cible `Anomaly` a été créée selon la règle métier suivante :
- **Anomalie (1) :** Si `T_MEAS-0 > 1.2` OU (`T_celCC-0 > 1.2` ET `P_ac-0 < 0.0`).
- **Normal (0) :** Sinon.
Répartition : 82.47% Normal, 17.52% Anomalie.

## 4. Prétraitement (Normalisation)
Les données ont été normalisées en utilisant `StandardScaler` (moyenne = 0, écart-type = 1) pour correspondre aux paramètres intégrés dans le firmware C++.