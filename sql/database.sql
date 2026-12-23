PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS categorie (
    id_categoria INTEGER PRIMARY KEY AUTOINCREMENT,
    nome         TEXT NOT NULL UNIQUE CHECK (length(trim(nome)) > 0)
);

CREATE TABLE IF NOT EXISTS spese (
    id_spesa     INTEGER PRIMARY KEY AUTOINCREMENT,
    data         TEXT NOT NULL CHECK (data GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]'),
    importo      REAL NOT NULL CHECK (importo > 0),
    descrizione  TEXT,
    id_categoria INTEGER NOT NULL,
    FOREIGN KEY (id_categoria) REFERENCES categorie(id_categoria)
);

CREATE TABLE IF NOT EXISTS budget (
    id_budget    INTEGER PRIMARY KEY AUTOINCREMENT,
    mese         TEXT NOT NULL CHECK (mese GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]'),
    importo      REAL NOT NULL CHECK (importo > 0),
    id_categoria INTEGER NOT NULL,
    UNIQUE (mese, id_categoria),
    FOREIGN KEY (id_categoria) REFERENCES categorie(id_categoria)
);
INSERT INTO categorie (nome) VALUES ('Alimentari');
INSERT INTO categorie (nome) VALUES ('Trasporti');
INSERT INTO categorie (nome) VALUES ('Svago');

INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES ('2026-01-05', 45.50, 'Spesa settimanale', 1);
INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES ('2026-01-12', 25.00, 'Pranzo', 1);
INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES ('2026-01-20', 250.00, 'Spesa grande', 1);
INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES ('2026-01-08', 60.00, 'Abbonamento bus', 2);
INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES ('2026-01-18', 40.00, 'Benzina', 2);
INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES ('2026-01-25', 30.00, 'Cinema', 3);

INSERT INTO budget (mese, importo, id_categoria) VALUES ('2026-01', 300.00, 1);
INSERT INTO budget (mese, importo, id_categoria) VALUES ('2026-01', 150.00, 2);
INSERT INTO budget (mese, importo, id_categoria) VALUES ('2026-01', 50.00, 3);