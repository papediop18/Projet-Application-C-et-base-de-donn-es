#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <string>
#include <ocilib.hpp> // OCILIB - Oracle C Library

using namespace std;
using namespace ocilib;

void dropTables(Connection& conn) {
    Statement stmt(conn);
    vector<string> tables = {
        "EchelleNotes",
        "Notes",
        "Evaluations",
        "Inscriptions",
        "CoursOfferts",
        "Etudiants",
        "CoursExiges",
        "Repertoire",
        "Programmes"
    };

    for (const auto& table : tables) {
        try {
            stmt.Execute("DROP TABLE " + table + " CASCADE CONSTRAINTS");
            cout << "Table supprimée : " << table << endl;
        }
        catch (exception& ex) {
            cerr << "Impossible de supprimer la table " << table << " : " << ex.what() << endl;
        }
    }
}

void createTables(Connection& conn) {
    Statement stmt(conn);
    try {
        stmt.Execute(R"(
            CREATE TABLE Programmes(
                ID NUMERIC(3),
                Titre VARCHAR2(128),
                Credits NUMERIC(3),
                PRIMARY KEY(ID)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE Repertoire(
                Sigle CHAR(8),
                Titre VARCHAR2(128),
                Credits NUMERIC(2),
                PRIMARY KEY(Sigle)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE CoursExiges(
                ID NUMERIC(3),
                Sigle CHAR(8),
                PRIMARY KEY(ID, Sigle),
                FOREIGN KEY(ID) REFERENCES Programmes(ID),
                FOREIGN KEY(Sigle) REFERENCES Repertoire(Sigle)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE Etudiants(
                NI CHAR(9),
                Nom CHAR(128),
                ID NUMERIC(3),
                PRIMARY KEY(NI),
                FOREIGN KEY(ID) REFERENCES Programmes(ID)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE CoursOfferts(
                Semestre CHAR(3),
                Sigle CHAR(8),
                PRIMARY KEY(Semestre, Sigle)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE Inscriptions(
                NI CHAR(9),
                Semestre CHAR(3),
                Sigle CHAR(8),
                PRIMARY KEY(NI, Semestre, Sigle),
                FOREIGN KEY(NI) REFERENCES Etudiants(NI),
                FOREIGN KEY(Semestre, Sigle) REFERENCES CoursOfferts(Semestre, Sigle)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE Evaluations(
                Sigle CHAR(8),
                NomEval VARCHAR2(128),
                Poids NUMERIC(3),
                PRIMARY KEY(Sigle, NomEval),
                FOREIGN KEY(Sigle) REFERENCES Repertoire(Sigle)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE Notes(
                NI CHAR(9),
                Semestre CHAR(3),
                Sigle CHAR(8),
                NomEval VARCHAR2(128),
                Points NUMERIC(3),
                PRIMARY KEY(NI, Semestre, Sigle, NomEval),
                FOREIGN KEY(NI) REFERENCES Etudiants(NI),
                FOREIGN KEY(Semestre, Sigle) REFERENCES CoursOfferts(Semestre, Sigle),
                FOREIGN KEY(Sigle, NomEval) REFERENCES Evaluations(Sigle, NomEval)
            )
        )");

        stmt.Execute(R"(
            CREATE TABLE EchelleNotes(
                Points NUMERIC(3),
                Lettre VARCHAR2(2),
                Note NUMERIC(3,2),
                PRIMARY KEY(Points)
            )
        )");

        cout << "Toutes les tables ont été créées avec succès." << endl;
    }
    catch (exception& ex) {
        cerr << "Erreur lors de la création des tables : " << ex.what() << endl;
    }
}

// Fonction pour tokeniser une ligne CSV

vector<string> tokenize(const string& line, char delimiter) {
    vector<string> tokens;
    stringstream ss(line);
    string token;
    while (getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

// Fonction pour insérer les données dans la base de données
void insertIntoDatabase(const vector<string>& data, const string& tableName, Connection& conn) {
    try {
        Statement stmt(conn);
        string sql;

        if (tableName == "Programmes") {
            sql = "INSERT INTO Programmes(ID, Titre, Credits) VALUES ('" + data[0] + "', '" + data[1] + "', '" + data[2] + "')";
        }
        else if (tableName == "Repertoire") {
            sql = "INSERT INTO Repertoire(Sigle, Titre, Credits) VALUES ('" + data[0] + "', '" + data[1] + "', '" + data[2] + "')";
        }
        else if (tableName == "EchelleNotes") {
            sql = "INSERT INTO EchelleNotes(Points, Lettre, Note) VALUES ('" + data[0] + "', '" + data[1] + "', '" + data[2] + "')";
        }
        else if (tableName == "Evaluations") {
            sql = "INSERT INTO Evaluations(Sigle, NomEval, Poids) VALUES ('" + data[0] + "', '" + data[1] + "', '" + data[2] + "')";
        }

        stmt.Execute(sql);

    }
    catch (exception& ex) {
        cerr << "Erreur lors de l'insertion dans la table " << tableName << " : " << ex.what() << endl;
    }
}

 // Fonction pour échapper les apostrophes dans les chaînes
 string escapeApostrophes(const string& str){
    string result;
    for (char c : str) {
        if (c == '\'') {
            result += "''";  // Double l'apostrophe pour l'échapper
        } else {
            result += c;
        }
    }
    return result;}


// Fonction pour lire un fichier CSV et insérer les données dans la base de données
void processCSVFile(const string& fileName, const string& tableName, Connection& conn) {
    ifstream file(fileName);
    if (!file.is_open()) {
        
        cerr << "Impossible d'ouvrir le fichier : " << fileName << endl;
        return;

    }

    string line;
    bool firstLine = true; 

    while (getline(file, line)) {
        if (line.empty()) continue;

        if (firstLine) {
            firstLine = false;
            continue;
        }

        if(tableName == "Programmes" || tableName == "EchelleNotes"){
            vector<string> data = tokenize(line, ';');
            insertIntoDatabase(data, tableName, conn);
        }    
        else if (tableName == "Repertoire") {
        vector<string> parts = tokenize(line, ';');

        if (parts.size() < 5) {
            cerr << "Ligne invalide dans Repertoire.csv : " << line << endl;
            continue;
        }

        string sigle = parts[1];
        string titre = parts[2];
        string credits = parts[3];
        string semestresStr = parts[4];

        // Échapper les apostrophes dans le titre
        titre = escapeApostrophes(titre);

        // Insertion dans Repertoire
        string sqlRepertoire = "INSERT INTO Repertoire(Sigle, Titre, Credits) VALUES ('" + sigle + "', '" + titre + "', '" + credits + "')";
        
        try {
            Statement stmt(conn);
            stmt.Execute(sqlRepertoire);
        } catch (exception& ex) {
            cerr << "Erreur lors de l'insertion dans la table Repertoire : " << ex.what() << endl;
        }

        // Insertion dans CoursOfferts pour chaque semestre
        vector<string> semestres = tokenize(semestresStr, ',');

        for (const auto& semestre : semestres) {
            // Assure-toi que le semestre est correctement échappé
            string sqlCoursOffert = "INSERT INTO CoursOfferts(Semestre, Sigle) VALUES ('" + semestre + "', '" + sigle + "')";
            
            try {
                Statement stmt(conn);
                stmt.Execute(sqlCoursOffert);
            } catch (exception& ex) {
                cerr << "Erreur lors de l'insertion dans CoursOfferts : " << ex.what() << endl;
            }
        }
    }
     else if (tableName == "Evaluations") {
            vector<string> parts = tokenize(line, ';');
            if (parts.size() < 2) {
                cerr << "Ligne invalide pour Evaluations : " << line << endl;
                continue;
            }
        
            string sigle = parts[0];
            vector<string> evals = tokenize(parts[1], ',');
        
            if (evals.size() % 2 != 0) {
                cerr << "Erreur : nombre impair d'éléments dans les évaluations pour " << sigle << endl;
                continue;
            }
        
            for (size_t i = 0; i < evals.size(); i += 2) {
                string nomEval = evals[i];
                string poids = evals[i + 1];
        
                vector<string> data = { sigle, nomEval, poids };
                insertIntoDatabase(data, "Evaluations", conn);
            }
        }
        
        
    }

    file.close();
    cout << "Fichier traité : " << fileName << endl;
}

int main() {
    try {
        Environment::Initialize();

        // Connexion à Oracle (adapter avec ton mot de passe si nécessaire)
        Connection conn("localhost:1521/xe", "epd8028", "INFO4030_H25");
        cout << "Connexion réussie." << endl;
        dropTables(conn);
        createTables(conn);

        // Traitement des fichiers
        processCSVFile("programmes.csv", "Programmes", conn);
        processCSVFile("repertoire.csv", "Repertoire", conn);
        processCSVFile("echelle.csv", "EchelleNotes", conn);
        processCSVFile("evaluations.csv", "Evaluations", conn);

        conn.Commit();
      //  dropTables(conn);
        conn.Close();

        cout << "Importation terminée avec succès." << endl;
        
    }
    catch (exception& ex) {
        cerr << "Exception principale : " << ex.what() << endl;
    }

    Environment::Cleanup();
    return EXIT_SUCCESS;
}
