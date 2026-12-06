from pathlib import Path
import numpy as np
import pandas as pd


N_SAMPLES = 10_000
rng = np.random.default_rng(SEED)

# Variables d'entree simulees
# Temperatures en degres C, humidite en %, debit d'air virtuel en m3/h.
temperature_interieure = rng.uniform(18.0, 40.0, N_SAMPLES)
temperature_exterieure = rng.uniform(-5.0, 45.0, N_SAMPLES)
humidite_interieure = rng.uniform(20.0, 90.0, N_SAMPLES)
debit_air = rng.uniform(100.0, 1000.0, N_SAMPLES)


consigne = (
    24.5
    - 0.32 * np.maximum(temperature_interieure - 26.0, 0.0)
    - 0.055 * np.maximum(temperature_exterieure - 25.0, 0.0)
    - 0.018 * np.maximum(humidite_interieure - 60.0, 0.0)
    + 0.0015 * (debit_air - 500.0)
)
# Bruit faible pour simuler une variabilite de mesure/commande.
consigne += rng.normal(0.0, 0.12, N_SAMPLES)
consigne = np.clip(consigne, 18.0, 25.5)

# Arrondi des variables pour un CSV lisible.
df = pd.DataFrame({
    "temperature_interieure_C": temperature_interieure,
    "temperature_exterieure_C": temperature_exterieure,
    "humidite_interieure_pct": humidite_interieure,
    "debit_air_m3_h": debit_air,
    "consigne_reference_C": consigne,
})
df = df.round({
    "temperature_interieure_C": 2,
    "temperature_exterieure_C": 2,
    "humidite_interieure_pct": 2,
    "debit_air_m3_h": 1,
    "consigne_reference_C": 2,
})

out = Path('/mnt/data')
out.mkdir(parents=True, exist_ok=True)
csv_path = out / 'ThermoGuard_dataset_synthetique_10000.csv'
script_path = out / 'ThermoGuard_generation_dataset.py'
df.to_csv(csv_path, index=False, encoding='utf-8-sig')

# Copie autonome du script dans le dossier de livraison.
script_text = Path('/tmp/create_thermoguard.py').read_text(encoding='utf-8')
script_path.write_text(script_text, encoding='utf-8')

# Controle qualite simple
print(f'CSV: {csv_path}')
print(f'Script: {script_path}')
print('Dimensions:', df.shape)
print('Valeurs manquantes:', int(df.isna().sum().sum()))
print('Lignes dupliquees:', int(df.duplicated().sum()))
print('\nStatistiques descriptives:')
print(df.describe().round(2).to_string())
