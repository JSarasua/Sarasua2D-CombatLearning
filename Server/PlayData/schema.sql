-- One row per finished run. The whole report is kept as JSON so new fields need no
-- migration; the columns pulled out are the ones most worth filtering and grouping by.
CREATE TABLE IF NOT EXISTS runs (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    received_at TEXT NOT NULL DEFAULT (datetime('now')),
    game_version TEXT NOT NULL,
    platform TEXT NOT NULL,
    mode TEXT NOT NULL,
    combat_style TEXT NOT NULL,
    starting_weapon TEXT NOT NULL,
    outcome TEXT NOT NULL,
    seconds REAL NOT NULL,
    kills INTEGER NOT NULL,
    report TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS runs_by_version ON runs (game_version);
