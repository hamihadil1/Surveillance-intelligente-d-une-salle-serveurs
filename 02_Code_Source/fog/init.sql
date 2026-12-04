CREATE TABLE IF NOT EXISTS telemetry_logs (
    id BIGSERIAL PRIMARY KEY,
    recorded_at TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    tier VARCHAR(20) NOT NULL DEFAULT 'edge',
    temp_room_c REAL NOT NULL,
    temp_cell_c REAL NOT NULL,
    humidity REAL,
    t_meas_std REAL,
    t_cel_std REAL,
    prediction SMALLINT NOT NULL CHECK (prediction IN (0, 1)),
    state VARCHAR(20) NOT NULL CHECK (state IN ('NORMAL', 'ANOMALIE')),
    inference_us REAL NOT NULL
);