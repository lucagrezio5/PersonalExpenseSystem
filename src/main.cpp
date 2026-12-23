// ============================================================
//  SISTEMA DI GESTIONE DELLE SPESE PERSONALI E DEL BUDGET
//  Programma a console in C++ con database SQLite
//
//  Come e' organizzato il file:
//    1. Funzioni di supporto (leggere l'input, controllare i dati)
//    2. Funzioni per parlare con il database
//    3. I quattro moduli richiesti (categorie, spese, budget, report)
//    4. Il programma principale (main) con il menu
// ============================================================
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include "sqlite3.h"
using namespace std;


// ============================================================
//  1. FUNZIONI DI SUPPORTO
// ============================================================

// Toglie gli spazi all'inizio e alla fine di un testo.
string pulisci(string s) {
    while (!s.empty() && (s[0] == ' ' || s[0] == '\t')) {
        s.erase(0, 1);
    }
    while (!s.empty() && (s[s.size() - 1] == ' ' || s[s.size() - 1] == '\t' || s[s.size() - 1] == '\r')) {
        s.erase(s.size() - 1, 1);
    }
    return s;
}

// Legge una riga scritta dall'utente (senza spazi inutili ai lati).
string leggiRiga() {
    string riga;
    if (!getline(cin, riga)) {
        exit(0);   // se l'input finisce, il programma termina
    }
    return pulisci(riga);
}

// Legge una scelta di menu. Se l'utente scrive una lettera, atoi restituisce 0,
// che il menu tratta come "scelta non valida".
int leggiScelta() {
    string riga = leggiRiga();
    return atoi(riga.c_str());
}

// Legge un importo. Accetta sia 15.50 sia 15,50.
// Se il testo non e' un numero, restituisce 0.
double leggiImporto() {
    string testo = leggiRiga();
    for (unsigned int i = 0; i < testo.size(); i++) {
        if (testo[i] == ',') {
            testo[i] = '.';
        }
    }
    return atof(testo.c_str());
}

// Trasforma un numero decimale in testo con 2 decimali (serve per scrivere le query).
string numeroInTesto(double numero) {
    ostringstream flusso;
    flusso << fixed << setprecision(2) << numero;
    return flusso.str();
}

// Trasforma un numero intero in testo.
string interoInTesto(int numero) {
    ostringstream flusso;
    flusso << numero;
    return flusso.str();
}

// Se il testo contiene un apostrofo (es. "dell'ufficio") lo raddoppia,
// altrimenti la query SQL si romperebbe.
string proteggi(string s) {
    string risultato = "";
    for (unsigned int i = 0; i < s.size(); i++) {
        if (s[i] == '\'') {
            risultato += "''";
        } else {
            risultato += s[i];
        }
    }
    return risultato;
}

// Controlla che la data abbia la forma YYYY-MM-DD (es. 2026-01-15).
bool dataValida(string d) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') {
        return false;
    }
    for (unsigned int i = 0; i < d.size(); i++) {
        if (i == 4 || i == 7) continue;
        if (d[i] < '0' || d[i] > '9') {
            return false;
        }
    }
    return true;
}

// Controlla che il mese abbia la forma YYYY-MM (es. 2026-01).
bool meseValido(string m) {
    if (m.size() != 7 || m[4] != '-') {
        return false;
    }
    for (unsigned int i = 0; i < m.size(); i++) {
        if (i == 4) continue;
        if (m[i] < '0' || m[i] > '9') {
            return false;
        }
    }
    return true;
}


// ============================================================
//  2. FUNZIONI PER PARLARE CON IL DATABASE
// ============================================================

// Esegue una query che NON restituisce righe (INSERT, UPDATE...).
// Restituisce true se e' andata bene, false se c'e' stato un errore.
bool eseguiSQL(sqlite3* db, string sql) {
    char* errore = NULL;
    if (sqlite3_exec(db, sql.c_str(), NULL, NULL, &errore) != SQLITE_OK) {
        cout << "Errore SQL: " << errore << endl;
        sqlite3_free(errore);
        return false;
    }
    return true;
}

// SELECT: cerca una categoria per nome.
// Restituisce il suo id, oppure -1 se la categoria non esiste.
int cercaCategoria(sqlite3* db, string nome) {
    string sql = "SELECT id_categoria FROM categorie WHERE nome = '"
               + proteggi(nome) + "' COLLATE NOCASE;";
    sqlite3_stmt* stmt;
    int id = -1;

    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL);   // 1) preparo la query
    if (sqlite3_step(stmt) == SQLITE_ROW) {                 // 2) la eseguo: c'e' una riga?
        id = sqlite3_column_int(stmt, 0);                   // 3) leggo la colonna 0
    }
    sqlite3_finalize(stmt);                                 // 4) chiudo la query
    return id;
}

// SELECT: esiste gia' un budget per quel mese e quella categoria?
bool budgetEsiste(sqlite3* db, string mese, int idCategoria) {
    string sql = "SELECT 1 FROM budget WHERE mese = '" + proteggi(mese)
               + "' AND id_categoria = " + interoInTesto(idCategoria) + ";";
    sqlite3_stmt* stmt;
    bool esiste = false;

    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        esiste = true;
    }
    sqlite3_finalize(stmt);
    return esiste;
}

// Legge un intero file di testo e lo restituisce come stringa
// (serve per leggere database.sql).
string leggiFile(string percorso) {
    ifstream file(percorso.c_str());
    string testo = "";
    string riga;
    while (getline(file, riga)) {
        testo += riga + "\n";
    }
    return testo;   // se il file non esiste, il testo resta vuoto
}

// Apre il database. Se e' la prima volta, lo crea eseguendo database.sql.
sqlite3* apriDatabase() {
    sqlite3* db = NULL;

    if (sqlite3_open("spese.db", &db) != SQLITE_OK) {
        cout << "Errore: impossibile aprire il database." << endl;
        return NULL;
    }

    // Controllo se la tabella "categorie" esiste gia'
    sqlite3_stmt* stmt;
    bool esiste = false;
    sqlite3_prepare_v2(db,
        "SELECT name FROM sqlite_master WHERE type = 'table' AND name = 'categorie';",
        -1, &stmt, NULL);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        esiste = true;
    }
    sqlite3_finalize(stmt);

    // Se non esiste, il database e' nuovo: lo creo leggendo database.sql
    if (!esiste) {
        string script = leggiFile("../sql/database.sql");
        if (script.empty()) {
            script = leggiFile("sql/database.sql");
        }
        if (script.empty()) {
            cout << "Errore: file database.sql non trovato." << endl;
            sqlite3_close(db);
            return NULL;
        }
        if (!eseguiSQL(db, script)) {
            sqlite3_close(db);
            return NULL;
        }
        cout << "Database creato con i dati di esempio." << endl;
    }

    // Attivo i controlli sulle chiavi esterne
    eseguiSQL(db, "PRAGMA foreign_keys = ON;");
    return db;
}


// ============================================================
//  3. I MODULI
// ============================================================

// ------------------------------------------------------------
//  MODULO 1: GESTIONE DELLE CATEGORIE
// ------------------------------------------------------------
void gestioneCategorie(sqlite3* db) {
    // 1) Lettura del nome
    cout << "Nome della nuova categoria: ";
    string nome = leggiRiga();

    // 2) Il nome non deve essere vuoto
    if (nome.empty()) {
        cout << "Errore: il nome non puo' essere vuoto." << endl;
        return;
    }

    // 3) Controllo se esiste gia' (SELECT)
    if (cercaCategoria(db, nome) != -1) {
        cout << "La categoria esiste gia'." << endl;
        return;
    }

    // 4) Inserimento (INSERT)
    string sql = "INSERT INTO categorie (nome) VALUES ('" + proteggi(nome) + "');";
    if (eseguiSQL(db, sql)) {
        cout << "Categoria inserita correttamente." << endl;
    }
}

// ------------------------------------------------------------
//  MODULO 2: INSERIMENTO DI UNA SPESA
// ------------------------------------------------------------
void inserisciSpesa(sqlite3* db) {
    // 1) Acquisizione di tutti gli input
    cout << "Data (YYYY-MM-DD): ";
    string data = leggiRiga();

    cout << "Importo: ";
    double importo = leggiImporto();

    cout << "Nome della categoria: ";
    string nomeCategoria = leggiRiga();

    cout << "Descrizione (facoltativa, Invio per saltare): ";
    string descrizione = leggiRiga();

    // 2) Validazione dei dati
    if (!dataValida(data)) {
        cout << "Errore: data non valida. Usa il formato YYYY-MM-DD." << endl;
        return;
    }
    if (importo <= 0) {
        cout << "Errore: l'importo deve essere maggiore di zero." << endl;
        return;
    }

    // 3) La categoria esiste? (SELECT)
    int idCategoria = cercaCategoria(db, nomeCategoria);
    if (idCategoria == -1) {
        cout << "Errore: la categoria non esiste." << endl;
        return;
    }

    // 4) Inserimento della spesa (INSERT con chiave esterna id_categoria)
    string testoDescrizione = "NULL";   // se la descrizione e' vuota, salvo NULL
    if (!descrizione.empty()) {
        testoDescrizione = "'" + proteggi(descrizione) + "'";
    }
    string sql = "INSERT INTO spese (data, importo, descrizione, id_categoria) VALUES ('"
               + proteggi(data) + "', " + numeroInTesto(importo) + ", "
               + testoDescrizione + ", " + interoInTesto(idCategoria) + ");";
    if (eseguiSQL(db, sql)) {
        cout << "Spesa inserita correttamente." << endl;
    }
}

// ------------------------------------------------------------
//  MODULO 3: DEFINIZIONE DEL BUDGET MENSILE
// ------------------------------------------------------------
void definisciBudget(sqlite3* db) {
    // Acquisizione degli input
    cout << "Mese (YYYY-MM): ";
    string mese = leggiRiga();

    cout << "Nome della categoria: ";
    string nomeCategoria = leggiRiga();

    cout << "Importo del budget: ";
    double importo = leggiImporto();

    // 1) Il budget deve essere maggiore di zero
    if (!meseValido(mese)) {
        cout << "Errore: mese non valido. Usa il formato YYYY-MM." << endl;
        return;
    }
    if (importo <= 0) {
        cout << "Errore: il budget deve essere maggiore di zero." << endl;
        return;
    }

    // 2) La categoria esiste?
    int idCategoria = cercaCategoria(db, nomeCategoria);
    if (idCategoria == -1) {
        cout << "Errore: la categoria non esiste." << endl;
        return;
    }

    // 3) Inserimento oppure aggiornamento
    string sql;
    if (budgetEsiste(db, mese, idCategoria)) {
        // c'e' gia' un budget per quel mese e quella categoria: lo aggiorno
        sql = "UPDATE budget SET importo = " + numeroInTesto(importo)
            + " WHERE mese = '" + proteggi(mese)
            + "' AND id_categoria = " + interoInTesto(idCategoria) + ";";
    } else {
        // non c'e': lo inserisco
        sql = "INSERT INTO budget (mese, importo, id_categoria) VALUES ('"
            + proteggi(mese) + "', " + numeroInTesto(importo) + ", "
            + interoInTesto(idCategoria) + ");";
    }
    if (eseguiSQL(db, sql)) {
        cout << "Budget mensile salvato correttamente." << endl;
    }
}

// ------------------------------------------------------------
//  MODULO 4: REPORT
// ------------------------------------------------------------

// REPORT 1: totale delle spese per categoria
void report1(sqlite3* db) {
    // SUM somma gli importi, GROUP BY li raggruppa per categoria.
    // LEFT JOIN fa comparire anche le categorie senza spese (totale 0).
    string sql = "SELECT c.nome, IFNULL(SUM(s.importo), 0) "
                 "FROM categorie c LEFT JOIN spese s ON s.id_categoria = c.id_categoria "
                 "GROUP BY c.id_categoria, c.nome "
                 "ORDER BY c.nome;";
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL);

    cout << endl << "Categoria........Totale Speso" << endl;
    while (sqlite3_step(stmt) == SQLITE_ROW) {          // una volta per ogni riga
        string nome = (const char*)sqlite3_column_text(stmt, 0);
        double totale = sqlite3_column_double(stmt, 1);

        // riempio di puntini fino a 16 caratteri, per allineare i numeri
        while (nome.size() < 16) {
            nome += ".";
        }
        cout << nome << totale << endl;
    }
    sqlite3_finalize(stmt);
}

// REPORT 2: spese mensili confrontate con il budget
void report2(sqlite3* db) {
    // Per ogni budget calcolo il totale speso in quel mese e in quella categoria.
    // substr(data, 1, 7) prende solo "YYYY-MM" dalla data.
    string sql = "SELECT b.mese, c.nome, b.importo, IFNULL(SUM(s.importo), 0) "
                 "FROM budget b "
                 "JOIN categorie c ON c.id_categoria = b.id_categoria "
                 "LEFT JOIN spese s ON s.id_categoria = b.id_categoria "
                 "                 AND substr(s.data, 1, 7) = b.mese "
                 "GROUP BY b.id_budget, b.mese, c.nome, b.importo "
                 "ORDER BY b.mese, c.nome;";
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL);

    bool trovato = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        trovato = true;
        string mese = (const char*)sqlite3_column_text(stmt, 0);
        string categoria = (const char*)sqlite3_column_text(stmt, 1);
        double budget = sqlite3_column_double(stmt, 2);
        double speso = sqlite3_column_double(stmt, 3);

        cout << endl;
        cout << "Mese: " << mese << endl;
        cout << "Categoria: " << categoria << endl;
        cout << "Budget: " << budget << endl;
        cout << "Speso: " << speso << endl;

        // Confronto con il budget
        if (speso > budget) {
            cout << "Stato: SUPERAMENTO BUDGET" << endl;
        } else {
            cout << "Stato: NEL BUDGET" << endl;
        }
    }
    sqlite3_finalize(stmt);

    if (!trovato) {
        cout << "Nessun budget definito." << endl;
    }
}

// REPORT 3: elenco completo delle spese ordinate per data
void report3(sqlite3* db) {
    // IFNULL sostituisce la descrizione mancante con un testo vuoto
    string sql = "SELECT s.data, c.nome, s.importo, IFNULL(s.descrizione, '') "
                 "FROM spese s JOIN categorie c ON c.id_categoria = s.id_categoria "
                 "ORDER BY s.data, s.id_spesa;";
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, NULL);

    cout << endl;
    cout << left << setw(12) << "Data" << setw(16) << "Categoria"
         << setw(10) << "Importo" << "Descrizione" << endl;
    cout << "--------------------------------------------------------------" << endl;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        string data = (const char*)sqlite3_column_text(stmt, 0);
        string categoria = (const char*)sqlite3_column_text(stmt, 1);
        double importo = sqlite3_column_double(stmt, 2);
        string descrizione = (const char*)sqlite3_column_text(stmt, 3);

        cout << left << setw(12) << data << setw(16) << categoria
             << setw(10) << importo << descrizione << endl;
    }
    sqlite3_finalize(stmt);
}

// Sottomenu dei report
void menuReport(sqlite3* db) {
    int scelta;
    do {
        cout << "-------------------------" << endl;
        cout << "MENU REPORT" << endl;
        cout << "-------------------------" << endl;
        cout << "1. Totale spese per categoria" << endl;
        cout << "2. Spese mensili vs budget" << endl;
        cout << "3. Elenco completo delle spese ordinate per data" << endl;
        cout << "4. Ritorna al menu principale" << endl;
        cout << "-------------------------" << endl;
        cout << "Inserisci la tua scelta: ";
        scelta = leggiScelta();

        switch (scelta) {
            case 1:
                report1(db);
                break;
            case 2:
                report2(db);
                break;
            case 3:
                report3(db);
                break;
            case 4:
                break;   // non fa nulla: il ciclo finisce e si torna al menu principale
            default:
                cout << "Scelta non valida. Riprovare." << endl;
        }
        cout << endl;
    } while (scelta != 4);
}


// ============================================================
//  4. PROGRAMMA PRINCIPALE
// ============================================================
int main() {
    int scelta;

    // Tutti i numeri decimali verranno stampati con 2 cifre dopo la virgola
    cout << fixed << setprecision(2);

    // Messaggio di benvenuto
    cout << "Benvenuto nel Sistema di Gestione delle Spese Personali!" << endl;

    // Apro il database
    sqlite3* db = apriDatabase();
    if (db == NULL) {
        cout << "Il programma non puo' continuare." << endl;
        return 1;
    }

    // Menu principale: si ripete finche' l'utente non sceglie 5
    do {
        cout << "-------------------------" << endl;
        cout << "SISTEMA SPESE PERSONALI" << endl;
        cout << "-------------------------" << endl;
        cout << "1. Gestione Categorie" << endl;
        cout << "2. Inserisci Spesa" << endl;
        cout << "3. Definisci Budget Mensile" << endl;
        cout << "4. Visualizza Report" << endl;
        cout << "5. Esci" << endl;
        cout << "-------------------------" << endl;
        cout << "Inserisci la tua scelta: ";
        scelta = leggiScelta();

        switch (scelta) {
            case 1:
                gestioneCategorie(db);
                break;
            case 2:
                inserisciSpesa(db);
                break;
            case 3:
                definisciBudget(db);
                break;
            case 4:
                menuReport(db);
                break;
            case 5:
                cout << "Arrivederci!" << endl;
                break;
            default:
                cout << "Scelta non valida. Riprovare." << endl;
        }
        cout << endl;

    } while (scelta != 5);

    sqlite3_close(db);
    return 0;
}
