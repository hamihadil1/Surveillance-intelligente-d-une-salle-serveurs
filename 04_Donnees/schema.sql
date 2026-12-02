CREATE DATABASE thermoguard;

\connect thermoguard;

CREATE TABLE IF NOT EXISTS telemetry_logs (
    id BIGSERIAL PRIMARY KEY,
    recorded_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    tier VARCHAR(20) NOT NULL DEFAULT 'edge',
    temp_room_c REAL NOT NULL,
    temp_cell_c REAL NOT NULL,
    t_meas_std REAL,
    t_cel_std REAL,
    prediction SMALLINT NOT NULL CHECK (prediction IN (0, 1)),
    state VARCHAR(20) NOT NULL CHECK (state IN ('NORMAL', 'ANOMALIE')),
    inference_us REAL NOT NULL
);

SELECT
    state,
    COUNT(*) AS nombre_enregistrements,
    ROUND(AVG(temp_room_c)::numeric, 2) AS avg_room_c,
    ROUND(AVG(temp_cell_c)::numeric, 2) AS avg_cell_c,
    ROUND(AVG(inference_us)::numeric, 2) AS avg_inference_us
FROM telemetry_logs
GROUP BY state
ORDER BY state;
