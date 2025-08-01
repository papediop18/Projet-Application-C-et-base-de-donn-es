#include <iostream>
#include <iomanip>
#include <ocilib.hpp>
#include <cmath>

using namespace std;
using namespace ocilib;

// Prototypes des fonctions
void afficherMenuPrincipal();
void gererProgrammes(Connection &conn);
void gererCours(Connection &conn);
void gererInscriptionCours(Connection &conn);
void gererNotes(Connection &conn);
void gererInscriptionProgramme(Connection &conn);
void CalculerNotesFinals(Connection &conn);
void calculerMoyenneCummulatif(Connection& conn);

int main()
{
    try
    {
        // Initialisation de l'environnement OCILIB
        Environment::Initialize(Environment::Default | Environment::Threaded);

        // Connexion à la base de données
        Connection conn("localhost:1521/xe", "epd8028", "INFO4030_H25");
        cout << "Connexion à la base de données établie avec succès!\n\n";

        // Menu principal
        char choix;
        do {
            afficherMenuPrincipal();
            cin >> choix;
            cin.ignore();

            switch(toupper(choix)) {
                case 'P': gererProgrammes(conn); break;
                case 'C': gererCours(conn); break;
                case 'E': gererInscriptionProgramme(conn);break;
                case 'I': gererInscriptionCours(conn); break;
                case 'N': gererNotes(conn); break;
                case 'F': CalculerNotesFinals(conn); break;
                case 'M': calculerMoyenneCummulatif(conn); break;
                case 'Q': cout << "Au revoir!\n"; break;
                default: cout << "Option invalide!\n";
            }
        } while(toupper(choix) != 'Q');

        // Fermeture de la connexion
        conn.Close();
    }
    catch(Exception &ex)
    {
        cout << "Erreur OCILIB: " << ex.what() << endl;
    }

    Environment::Cleanup();
    return EXIT_SUCCESS;
}

// Fonction pour afficher le menu principal
void afficherMenuPrincipal()
{
    cout << "\n=== Menu Principal ===\n"
         << "(P) Afficher la liste des programmes\n"
         << "(C) Afficher la liste des cours par session\n"
         << "(E) Gérer les inscriptions aux programmes\n"
         << "(I) Gérer les inscriptions aux cours\n"
         << "(N) Gérer les notes\n"
         << "(F) Calculer les notes finales\n"
         << "(M) Calculer les moyennes cumulatives\n"
         << "(Q) Quitter\n"
         << "Choix: ";
}

// Fonction pour gérer l'affichage des programmes
void gererProgrammes(Connection &conn)
{
    try 
    {
        Statement stmt(conn);
        stmt.Execute("SELECT ID, Titre, Credits FROM Programmes ORDER BY Titre");
        
        Resultset rs = stmt.GetResultset();
        cout << "\n=== Liste des Programmes ===\n";
        cout << left << setw(5) << "ID" << setw(50) << "Titre" << "Crédits\n";
        cout << string(70, '-') << endl;

        while(rs.Next())
        {
            cout << setw(5) << rs.Get<int>(1)
                 << setw(50) << rs.Get<string>(2)
                 << rs.Get<int>(3) << endl;
        }
    }
    catch(Exception &ex)
    {
        cout << "Erreur: " << ex.what() << endl;
    }
}

// Fonction pour gérer l'affichage des cours par session
void gererCours(Connection &conn)
{
    try
    {
        string session;
        cout << "Entrez la session (ex: H25): ";
        cin >> session;

        Statement stmt(conn);
        string sql = "SELECT r.Sigle, r.Titre, r.Credits "
                     "FROM Repertoire r "
                     "JOIN CoursOfferts c ON r.Sigle = c.Sigle "
                     "WHERE c.Semestre = '" + session + "' "
                     "ORDER BY r.Sigle";
        stmt.Execute(sql);
        
        Resultset rs = stmt.GetResultset();
        cout << "\n=== Cours offerts en session " << session << " ===\n";
        cout << left << setw(10) << "Sigle" << setw(50) << "Titre" << "Crédits\n";
        cout << string(70, '-') << endl;

        while(rs.Next())
        {
            cout << setw(10) << rs.Get<string>(1)
                 << setw(50) << rs.Get<string>(2)
                 << rs.Get<int>(3) << endl;
        }
    }
    catch(Exception &ex)
    {
        cout << "Erreur: " << ex.what() << endl;
    }
}



// Fonction pour gérer les inscriptions (à implémenter)
void gererInscriptionCours(Connection& conn) 
{
    cout << "\n=== Gestion des Inscriptions ===" << endl;
    cout << "(I) Inscrire un étudiant à un cours" << endl;
    cout << "(D) Désinscrire un étudiant d'un cours" << endl;
    cout << "Choix: ";
    char choix;
    cin >> choix;
    choix = toupper(choix);

    string numEtudiant, sigle, semestre;
    cout << "Numéro d'étudiant: ";
    cin >> numEtudiant;
    cout << "Sigle du cours: ";
    cin >> sigle;
    cout << "Semestre (ex: H25): ";
    cin >> semestre;

    try {
        Statement st(conn);

        // Vérifier si l'étudiant existe
        st.Execute("SELECT COUNT(*) FROM Etudiants WHERE NI = '" + numEtudiant + "'");
        Resultset rs = st.GetResultset();
        if (rs.Next() && rs.Get<int>(1) == 0) {
            cout << "Erreur : l'étudiant " << numEtudiant << " n'existe pas. Veuillez l'inscrire d'abord à un programme.\n";
            return;
        }

        if (choix == 'I') {
            // Vérifier si le cours est offert
            st.Execute("SELECT COUNT(*) FROM CoursOfferts WHERE Sigle = '" + sigle + "' AND Semestre = '" + semestre + "'");
            rs = st.GetResultset();
            if (rs.Next() && rs.Get<int>(1) == 0) {
                cout << "Erreur : le cours " << sigle << " n'est pas offert au semestre " << semestre << ".\n";
                return;
            }

            // Tenter d'inscrire
            string insert = "INSERT INTO Inscriptions VALUES ('" + numEtudiant + "', '" + semestre + "', '" + sigle + "')";
            st.Execute(insert.c_str());
            cout << "Inscription réussie.\n";
        }
        else if (choix == 'D') {
            string del = "DELETE FROM Inscriptions WHERE NI = '" + numEtudiant + "' AND Sigle = '" + sigle + "' AND Semestre = '" + semestre + "'";
            st.Execute(del.c_str());
            cout << "Désinscription réussie.\n";
        }
        else {
            cout << "Choix invalide.\n";
        }
    }
    catch (const ocilib::Exception& ex) {
        cerr << "Erreur Oracle: " << ex.what() << endl;
        if (string(ex.what()).find("ORA-00001") != string::npos) {
            cerr << "Erreur : Cet étudiant est déjà inscrit à ce cours.\n";
        }
        else if (string(ex.what()).find("ORA-02291") != string::npos) {
            cerr << "Erreur : Violation de contrainte d'intégrité - vérifiez que le cours existe bien pour ce semestre.\n";
        }
    }
}

// Fonction pour gérer les notes (à implémenter)
void gererNotes(Connection &conn)
{
    string numEtudiant, sigleCours, session;

    cout << "\n=== Gestion des Notes ===\n";
    cout << "Numéro d'étudiant: ";
    getline(cin, numEtudiant);
    cout << "Sigle du cours: ";
    getline(cin, sigleCours);
    cout << "Session (ex: H25): ";
    getline(cin, session);

    try {
        Statement st(conn);

        // Vérifier que l'étudiant est inscrit
        string verifInscription =
            "SELECT COUNT(*) FROM Inscriptions "
            "WHERE NI = '" + numEtudiant +
            "' AND Sigle = '" + sigleCours +
            "' AND Semestre = '" + session + "'";
        st.Execute(verifInscription.c_str());

        Resultset rs = st.GetResultset();
        if (rs.Next() && rs.Get<int>(1) == 0) {
            cout << "Erreur : l'étudiant n'est pas inscrit à ce cours dans cette session.\n";
            return;
        }

        // Afficher les évaluations disponibles
        string reqEvaluations =
            "SELECT NomEval, Poids FROM Evaluations WHERE Sigle = '" + sigleCours + "'";
        st.Execute(reqEvaluations.c_str());

        rs = st.GetResultset();
        cout << "\nÉvaluations pour " << sigleCours << ":\n";
        while (rs.Next()) {
            cout << "- " << rs.Get<string>(1) << " (Poids: " << rs.Get<int>(2) << "%)" << endl;
        }

        // Choix de l'action
        cout << "\n(A)jouter ou (M)odifier une note, (S)upprimer une note: ";
        string choix;
        getline(cin, choix);

        string nomEvaluation;
        cout << "Nom de l'évaluation: ";
        getline(cin, nomEvaluation);

        if (choix == "A" || choix == "a" || choix == "M" || choix == "m") {
            string points;
            cout << "Points obtenus: ";
            getline(cin, points);

            string upsert =
                "MERGE INTO Notes n USING ("
                "SELECT '" + numEtudiant + "' AS NI, '" + sigleCours + "' AS Sigle, '" +
                session + "' AS Semestre, '" + nomEvaluation + "' AS NomEval FROM dual"
                ") src ON (n.NI = src.NI AND n.Sigle = src.Sigle AND n.Semestre = src.Semestre AND n.NomEval = src.NomEval) "
                "WHEN MATCHED THEN UPDATE SET n.Points = " + points + " "
                "WHEN NOT MATCHED THEN INSERT (NI, Sigle, Semestre, NomEval, Points) VALUES ('" +
                numEtudiant + "', '" + sigleCours + "', '" + session + "', '" + nomEvaluation + "', " + points + ")";

            st.Execute(upsert.c_str());
            cout << "Note enregistrée avec succès.\n";

        } else if (choix == "S" || choix == "s") {
            string deleteNote =
                "DELETE FROM Notes WHERE NI = '" + numEtudiant +
                "' AND Sigle = '" + sigleCours +
                "' AND Semestre = '" + session +
                "' AND NomEval = '" + nomEvaluation + "'";

            st.Execute(deleteNote.c_str());
            cout << "Note supprimée avec succès.\n";

        } else {
            cout << "Choix invalide.\n";
        }

    } catch (const Exception &ex) {
        cout << "Erreur: " << ex.what() << endl;
    }
}



void gererInscriptionProgramme(Connection& conn)
{
    string ni, idProgramme;
    cout << "\n=== Inscription à un Programme ===\n";
    cout << "Numéro d'étudiant (NI) : ";
    getline(cin, ni);
    cout << "ID du programme : ";
    getline(cin, idProgramme);

    try {
        Statement st(conn);

        // Vérifier si le programme existe
        st.Execute("SELECT COUNT(*) FROM Programmes WHERE ID = " + idProgramme);
        Resultset rs = st.GetResultset();
        if (rs.Next() && rs.Get<int>(1) == 0) {
            cout << "Erreur : le programme ID " << idProgramme << " n'existe pas.\n";
            return;
        }

        // Vérifier si l'étudiant existe
        st.Execute("SELECT COUNT(*) FROM Etudiants WHERE NI = '" + ni + "'");
        rs = st.GetResultset();
        bool etudiantExiste = false;
        if (rs.Next()) etudiantExiste = rs.Get<int>(1) > 0;

        if (!etudiantExiste) {
            string nomTemporaire = "Nouvel Étudiant";
            string insertEtudiant = "INSERT INTO Etudiants (NI, Nom, ID) VALUES ('" + ni + "', '" + nomTemporaire + "', " + idProgramme + ")";
            st.Execute(insertEtudiant.c_str());
            cout << "Étudiant " << ni << " créé automatiquement et inscrit au programme " << idProgramme << ".\n";
        } else {
            string update = "UPDATE Etudiants SET ID = " + idProgramme + " WHERE NI = '" + ni + "'";
            st.Execute(update.c_str());
            cout << "L'étudiant " << ni << " est maintenant inscrit au programme ID " << idProgramme << ".\n";
        }
    }
    catch (const Exception& ex) {
        cout << "Erreur: " << ex.what() << endl;
    }
}



void CalculerNotesFinals(Connection &conn)
{
    string ni, sigle, semestre;
    cout << "\n=== Calcul de la Note Finale ===\n";
    cout << "Numéro d’étudiant (NI): ";
    getline(cin, ni);
    cout << "Sigle du cours: ";
    getline(cin, sigle);
    cout << "Session (ex: H25): ";
    getline(cin, semestre);

    try {
        Statement st(conn);

        // 1. Calculer la note finale
        string query = "SELECT n.Points "
                       "FROM Notes n "
                       "JOIN Evaluations e ON n.Sigle = e.Sigle AND n.NomEval = e.NomEval "
                       "WHERE n.NI = '" + ni + "' AND n.Sigle = '" + sigle + "' AND n.Semestre = '" + semestre + "'";

        st.Execute(query.c_str());
        Resultset rs = st.GetResultset();

        double total = 0.0;

        while (rs.Next()) {
            double points = rs.Get<double>(1);
            total += points;
        }

        cout << fixed << setprecision(2);
        cout << "Note finale pour " << ni << " en " << sigle << " (" << semestre << ") : " << total << endl;

        // 2. Vérifier si l'évaluation "Finale" existe
        string evalCheck = "SELECT COUNT(*) FROM Evaluations WHERE Sigle = '" + sigle + "' AND NomEval = 'Finale'";
        st.Execute(evalCheck.c_str());
        Resultset rs1 = st.GetResultset();

        bool existeFinale = false;
        if (rs1.Next()) existeFinale = rs1.Get<int>(1) > 0;

        if (!existeFinale) {
            string insertEval = "INSERT INTO Evaluations (Sigle, NomEval, Poids) VALUES ('" + sigle + "', 'Finale', 0)";
            st.Execute(insertEval.c_str());
        }

        // 3. MERGE la note finale dans Notes
        ostringstream oss;
        oss << fixed << setprecision(2) << total;
        string totalStr = oss.str();

        string mergeNote = "MERGE INTO Notes n "
                           "USING (SELECT '" + ni + "' AS NI, '" + semestre + "' AS Semestre, '" + sigle + "' AS Sigle, 'Finale' AS NomEval FROM dual) src "
                           "ON (n.NI = src.NI AND n.Semestre = src.Semestre AND n.Sigle = src.Sigle AND n.NomEval = src.NomEval) "
                           "WHEN MATCHED THEN "
                           "UPDATE SET Points = " + totalStr + " "
                           "WHEN NOT MATCHED THEN "
                           "INSERT (NI, Semestre, Sigle, NomEval, Points) "
                           "VALUES ('" + ni + "', '" + semestre + "', '" + sigle + "', 'Finale', " + totalStr + ")";

        st.Execute(mergeNote.c_str());

        cout << "Note finale enregistrée dans la table Notes (NomEval = 'Finale').\n";
    }
    catch (const Exception &ex) {
        cout << "Erreur: " << ex.what() << endl;
    }
}




void calculerMoyenneCummulatif(Connection& conn)
{
    cout << "\n=== Calcul de la Moyenne Cumulative ===" << endl;

    string ni;
    cout << "Numéro d’étudiant (NI): ";
    cin >> ni;

    try {
        Statement st(conn);

        string sql = "SELECT Points FROM Notes WHERE NI = '" + ni + "'";
        st.Execute(sql);
        Resultset rs = st.GetResultset();

        double total = 0;
        int count = 0;
        while (rs.Next()) {
            total += rs.Get<double>(1);
            count++;
        }

        if (count == 0) {
            cout << "Aucune note trouvée pour cet étudiant.\n";
        } else {
            double moyenne = total / count;
            cout << "Moyenne cumulative : " << fixed << setprecision(2) << moyenne << "/100\n";
        }

    } catch (const Exception &ex) {
        cout << "Erreur: " << ex.what() << endl;
    }
}
