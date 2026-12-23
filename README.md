# PersonalExpenseSystem

Sistema di gestione delle spese personali e del budget, a console, scritto in **C++** con database **SQLite**.

Permette di:

- creare categorie di spesa
- registrare le spese giornaliere
- definire un budget mensile per categoria
- visualizzare report (totale per categoria, spese vs budget, elenco spese per data)

## Struttura del repository

```
PersonalExpenseSystem/
├── src/
│   └── main.cpp          codice sorgente del programma
├── sql/
│   └── database.sql      creazione tabelle, vincoli e dati di esempio
├── demo/
│   └── demo_video.mp4    video dimostrativo
└── README.md
```

## Requisiti

- Un compilatore C++ (**g++ / MinGW**, versione 4.9 o successiva)
- La libreria **SQLite 3** (qualsiasi versione recente; il programma è stato provato con la 3.35.5)
- Librerie standard C++ utilizzate: `iostream`, `iomanip`, `fstream`, `sstream`, `string`, `cstdlib`

Il programma è stato sviluppato e provato con **Dev-C++ 5.11 (TDM-GCC 4.9.2, 64 bit)** su Windows, con SQLite **3.35.5**.

## Come compilare ed eseguire

### Passo 1: procurarsi SQLite

**Opzione A, consigliata (Windows e qualsiasi sistema): file sorgente di SQLite**

1. Scaricare l'archivio: <https://www.sqlite.org/2021/sqlite-amalgamation-3350500.zip>
2. Estrarre l'archivio e copiare i due file `sqlite3.c` e `sqlite3.h` nella cartella `src/`, accanto a `main.cpp`.

**Opzione B (Linux / macOS): libreria di sistema**

- Debian / Ubuntu: `sudo apt install libsqlite3-dev`
- macOS (Homebrew): `brew install sqlite`

### Passo 2: compilare

Aprire un terminale **nella cartella `src/`** ed eseguire.

**Con l'opzione A** (si compila prima SQLite come C, poi il programma):

```
gcc -c sqlite3.c -o sqlite3.o
g++ main.cpp sqlite3.o -o PersonalExpenseSystem
```

Su Linux / macOS aggiungere `-lpthread -ldl` alla seconda riga:

```
g++ main.cpp sqlite3.o -o PersonalExpenseSystem -lpthread -ldl
```

**Con l'opzione B:**

```
g++ main.cpp -o PersonalExpenseSystem -lsqlite3
```

### Passo 3: avviare

Sempre dalla cartella `src/`:

- Windows: `PersonalExpenseSystem.exe`
- Linux / macOS: `./PersonalExpenseSystem`

> **Importante:** il programma va avviato dalla cartella `src/`, perché cerca lo script del database in `../sql/database.sql`.

### Primo avvio

Alla prima esecuzione il programma crea il file `spese.db` leggendo `sql/database.sql` (tabelle, vincoli e dati di esempio) e mostra il messaggio `Database creato con i dati di esempio.`
Per ripartire da zero basta cancellare il file `spese.db`.

## Uso del programma

Menu principale:

```
1. Gestione Categorie
2. Inserisci Spesa
3. Definisci Budget Mensile
4. Visualizza Report
5. Esci
```

- Le date si scrivono nel formato `YYYY-MM-DD` (es. `2026-01-15`).
- I mesi nel formato `YYYY-MM` (es. `2026-01`).
- Gli importi vanno scritti con punto o virgola (`15.50` oppure `15,50`).

Menu dei report (voce 4):

```
1. Totale spese per categoria
2. Spese mensili vs budget
3. Elenco completo delle spese ordinate per data
4. Ritorna al menu principale
```

## Database

Tre tabelle: `categorie`, `spese`, `budget`.
Vincoli presenti nello script `sql/database.sql`: `PRIMARY KEY`, `FOREIGN KEY`, `CHECK`, `UNIQUE`, `NOT NULL`.
Il programma attiva le chiavi esterne con `PRAGMA foreign_keys = ON`.

## Demo

Il video dimostrativo si trova in `demo/demo_video.mp4`: mostra l'avvio, l'uso dei menu, l'inserimento di dati e i report.
