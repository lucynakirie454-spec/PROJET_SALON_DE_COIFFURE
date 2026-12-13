#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>

using namespace std;

// Les heures sont stockees en minutes depuis minuit.
// Exemple : 09 h 30 = 570 minutes.

struct Coiffeur {
    int id;
    string nom;
};

struct Prestation {
    int id;
    string nom;
    int duree; // en minutes
    double tarif;
};

struct Reservation {
    int id;
    string client;
    int idCoiffeur;
    int idPrestation;
    int heureDebut;
    int heureFin;
};

string afficherHeure(int minutes) {
    int h = minutes / 60;
    int m = minutes % 60;
    ostringstream flux;
    flux << setfill('0') << setw(2) << h << " h "
         << setw(2) << m;
    return flux.str();
}

const Coiffeur* trouverCoiffeur(const vector<Coiffeur>& coiffeurs, int id) {
    for (const auto& c : coiffeurs)
        if (c.id == id) return &c;
    return nullptr;
}

const Prestation* trouverPrestation(const vector<Prestation>& prestations, int id) {
    for (const auto& p : prestations)
        if (p.id == id) return &p;
    return nullptr;
}

// Deux periodes se chevauchent si chacune commence avant la fin de l'autre.
// Les rendez-vous qui se suivent exactement sont donc autorises.
bool chevauchement(int debut1, int fin1, int debut2, int fin2) {
    return debut1 < fin2 && debut2 < fin1;
}

bool estDisponible(const vector<Reservation>& reservations,
                   int idCoiffeur, int debut, int fin, int idAExclure = -1) {
    for (const auto& r : reservations) {
        if (r.id == idAExclure) continue;
        if (r.idCoiffeur == idCoiffeur &&
            chevauchement(debut, fin, r.heureDebut, r.heureFin)) {
            return false;
        }
    }
    return true;
}

int premierCreneauLibre(const vector<Reservation>& reservations,
                        int idCoiffeur, int heureDemandee, int duree) {
    int candidat = heureDemandee;

    while (candidat + duree <= 24 * 60) {
        int fin = candidat + duree;
        int prochaineDisponibilite = candidat;
        bool conflit = false;

        for (const auto& r : reservations) {
            if (r.idCoiffeur == idCoiffeur &&
                chevauchement(candidat, fin, r.heureDebut, r.heureFin)) {
                conflit = true;
                if (r.heureFin > prochaineDisponibilite)
                    prochaineDisponibilite = r.heureFin;
            }
        }

        if (!conflit) return candidat;
        candidat = prochaineDisponibilite;
    }

    return -1; // Aucun creneau trouve avant minuit.
}

bool ajouterReservation(vector<Reservation>& reservations,
                        const vector<Coiffeur>& coiffeurs,
                        const vector<Prestation>& prestations,
                        int id, const string& client, int idCoiffeur,
                        int idPrestation, int debut) {
    const Coiffeur* c = trouverCoiffeur(coiffeurs, idCoiffeur);
    const Prestation* p = trouverPrestation(prestations, idPrestation);

    if (!c || !p || debut < 0 || debut + p->duree > 24 * 60) {
        cout << "Reservation invalide : coiffeur, prestation ou horaire incorrect.\\n";
        return false;
    }

    int fin = debut + p->duree;

    if (!estDisponible(reservations, idCoiffeur, debut, fin)) {
        cout << "Refus : " << c->nom << " est deja occupe sur cette periode.\\n";
        int proposition = premierCreneauLibre(reservations, idCoiffeur, debut, p->duree);
        if (proposition != -1)
            cout << "Premier creneau libre propose : "
                 << afficherHeure(proposition) << ".\\n";
        else
            cout << "Aucun creneau libre trouve avant minuit.\\n";
        return false;
    }

    reservations.push_back({id, client, idCoiffeur, idPrestation, debut, fin});
    cout << "Reservation ajoutee : " << client << ", "
         << afficherHeure(debut) << " - " << afficherHeure(fin) << ".\\n";
    return true;
}

bool deplacerReservation(vector<Reservation>& reservations, int idReservation,
                         int nouveauCoiffeur, int nouveauDebut) {
    for (auto& r : reservations) {
        if (r.id == idReservation) {
            int duree = r.heureFin - r.heureDebut;
            int nouvelleFin = nouveauDebut + duree;

            if (nouveauDebut < 0 || nouvelleFin > 24 * 60) {
                cout << "Deplacement refuse : horaire invalide.\\n";
                return false;
            }

            if (!estDisponible(reservations, nouveauCoiffeur,
                               nouveauDebut, nouvelleFin, idReservation)) {
                cout << "Deplacement refuse : conflit avec une autre reservation.\\n";
                return false;
            }

            r.idCoiffeur = nouveauCoiffeur;
            r.heureDebut = nouveauDebut;
            r.heureFin = nouvelleFin;
            cout << "Deplacement effectue.\\n";
            return true;
        }
    }
    cout << "Reservation introuvable.\\n";
    return false;
}

bool supprimerReservation(vector<Reservation>& reservations, int idReservation) {
    for (size_t i = 0; i < reservations.size(); ++i) {
        if (reservations[i].id == idReservation) {
            reservations.erase(reservations.begin() + static_cast<long>(i));
            cout << "Reservation supprimee.\\n";
            return true;
        }
    }
    cout << "Reservation introuvable.\\n";
    return false;
}

void afficherReservations(const vector<Reservation>& reservations,
                          const vector<Coiffeur>& coiffeurs,
                          const vector<Prestation>& prestations) {
    cout << "\\n--- LISTE DES RESERVATIONS ---\\n";
    for (const auto& r : reservations) {
        const Coiffeur* c = trouverCoiffeur(coiffeurs, r.idCoiffeur);
        const Prestation* p = trouverPrestation(prestations, r.idPrestation);
        cout << "#" << r.id << " | Client : " << r.client
             << " | Coiffeur : " << (c ? c->nom : "Inconnu")
             << " | Prestation : " << (p ? p->nom : "Inconnue")
             << " | " << afficherHeure(r.heureDebut)
             << " - " << afficherHeure(r.heureFin) << "\\n";
    }
}

int main() {
    vector<Coiffeur> coiffeurs = {
        {1, "Alice"}, {2, "Sarah"}, {3, "Paul"}
    };

    vector<Prestation> prestations = {
        {1, "Tresses", 180, 15000},
        {2, "Coupe", 30, 3000},
        {3, "Soin", 60, 5000}
    };

    vector<Reservation> reservations;

    cout << "=== PROTOTYPE AN1-23 : SALON DE COIFFURE ===\\n";
    cout << "Coiffeurs et prestations de test charges.\\n";

    // Test 1 : Alice est reservee pour des tresses de 09 h a 12 h.
    ajouterReservation(reservations, coiffeurs, prestations,
                       1, "Marie", 1, 1, 9 * 60);

    // Test 2 : une coupe a 10 h chez Alice doit etre refusee.
    ajouterReservation(reservations, coiffeurs, prestations,
                       2, "Jean", 1, 2, 10 * 60);

    // Test 3 : le meme horaire est autorise chez Sarah.
    ajouterReservation(reservations, coiffeurs, prestations,
                       3, "Pauline", 2, 2, 10 * 60);

    // Test 4 : les rendez-vous qui se suivent sont autorises a 12 h.
    ajouterReservation(reservations, coiffeurs, prestations,
                       4, "Emma", 1, 2, 12 * 60);

    // Test 5 : deplacement d'une reservation longue vers une periode occupee.
    reservations.push_back({5, "Nadia", 3, 1, 9 * 60, 12 * 60});
    reservations.push_back({6, "Lucas", 3, 2, 11 * 60, 11 * 60 + 30});
    cout << "\\nTest de deplacement de Nadia chez Paul vers 10 h :\\n";
    deplacerReservation(reservations, 5, 3, 10 * 60);

    afficherReservations(reservations, coiffeurs, prestations);

    cout << "\\nFin des tests du prototype.\\n";
    return 0;
}
