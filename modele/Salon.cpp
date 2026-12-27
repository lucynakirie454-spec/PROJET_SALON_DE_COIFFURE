// JALON S3 : tout ce qui precede la ligne "JALON S4" plus bas.
#include "Salon.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

std::unique_ptr<Reservation> Salon::Creer(Sorte sorte, int id, int coiffeur, int jour, int debut,
                                          const std::string &client) {
    switch (sorte) {
    case Sorte::TRESSES: return std::make_unique<Tresses>(id, coiffeur, jour, debut, client);
    case Sorte::COUPE: return std::make_unique<Coupe>(id, coiffeur, jour, debut, client);
    default: return std::make_unique<Soin>(id, coiffeur, jour, debut, client);
    }
}

int Salon::Duree(Sorte sorte) { return Creer(sorte, 0, 0, 0, 0, "")->Duree(); }

Resultat Salon::Verifier(int coiffeur, int jour, int debut, int duree, int ignorer) const {
    if (coiffeur < 0 || coiffeur >= NB_COIFFEURS || jour < 0 || jour >= NB_JOURS) return Resultat::INVALIDE;
    const int fin = debut + duree;
    if (debut < OUVERTURE || fin > FERMETURE) return Resultat::HORS_HORAIRES;
    for (const auto &r : mListe) {
        if (r->Id() == ignorer || r->Coiffeur() != coiffeur || r->Jour() != jour) continue;
        // Deux intervalles se chevauchent si chacun commence avant la fin de l'autre.
        if (debut < r->Fin() && r->Debut() < fin) return Resultat::CHEVAUCHEMENT;
    }
    return Resultat::OK;
}

Resultat Salon::Reserver(Sorte sorte, int coiffeur, int jour, int debut, const std::string &client) {
    if (client.find_first_not_of(' ') == std::string::npos) return Resultat::NOM_VIDE;
    const Resultat v = Verifier(coiffeur, jour, debut, Duree(sorte), -1);
    if (v == Resultat::OK) mListe.push_back(Creer(sorte, mProchainId++, coiffeur, jour, debut, client));
    return v;
}

Resultat Salon::Deplacer(int id, int coiffeur, int jour, int debut) {
    for (auto &r : mListe) {
        if (r->Id() != id) continue;
        // On verifie AVANT de modifier : en cas de refus, rien ne change.
        const Resultat v = Verifier(coiffeur, jour, debut, r->Duree(), id);
        if (v == Resultat::OK) r->Deplacer(coiffeur, jour, debut);
        return v;
    }
    return Resultat::INTROUVABLE;
}

bool Salon::Annuler(int id) {
    for (auto it = mListe.begin(); it != mListe.end(); ++it) {
        if ((*it)->Id() == id) {
            mListe.erase(it);  // le unique_ptr libere la memoire
            return true;
        }
    }
    return false;
}

int Salon::PremierLibre(int coiffeur, int jour, int duree, int depuis, int ignorer) const {
    int t = depuis < OUVERTURE ? OUVERTURE : (depuis + PAS - 1) / PAS * PAS;
    for (; t < FERMETURE; t += PAS)
        if (Verifier(coiffeur, jour, t, duree, ignorer) == Resultat::OK) return t;
    return -1;
}

int Salon::ChiffreSemaine(int coiffeur) const {
    int total = 0;
    for (const auto &r : mListe)
        if (r->Coiffeur() == coiffeur) total += r->Prix();
    return total;
}

const Reservation *Salon::Trouver(int id) const {
    for (const auto &r : mListe)
        if (r->Id() == id) return r.get();
    return nullptr;
}

// =====================================================================
// JALON S4 : sauvegarde dans un fichier texte, relue au lancement.
//
// Format, lisible dans le Bloc-notes, une reservation par ligne :
//     SALON 1
//     1;Tresses;0;2;540;Awa
//     id;prestation;coiffeur;jour;debut(en minutes);nom du client
// Le nom est en dernier : il peut contenir des espaces, et meme des ';'.
// =====================================================================

bool Salon::SorteDepuisNom(const std::string &nom, Sorte &sorte) {
    if (nom == "Tresses") sorte = Sorte::TRESSES;
    else if (nom == "Coupe") sorte = Sorte::COUPE;
    else if (nom == "Soin") sorte = Sorte::SOIN;
    else return false;
    return true;
}

void Salon::Ecrire(std::ostream &sortie) const {
    sortie << "SALON 1\n";
    for (const auto &r : mListe) {
        std::string client = r->Client();
        // Un retour a la ligne dans un nom casserait le format : on le remplace.
        std::replace(client.begin(), client.end(), '\n', ' ');
        std::replace(client.begin(), client.end(), '\r', ' ');
        sortie << r->Id() << ';' << r->Nom() << ';' << r->Coiffeur() << ';' << r->Jour() << ';' << r->Debut()
               << ';' << client << '\n';
    }
}

bool Salon::Sauver(const std::string &chemin) const {
    // On ecrit d'abord dans un fichier temporaire, puis on le renomme : si le programme
    // s'arrete en pleine ecriture, l'ancien fichier reste intact.
    const std::string temporaire = chemin + ".tmp";
    {
        std::ofstream f(temporaire, std::ios::trunc);
        if (!f) return false;
        Ecrire(f);
        f.flush();
        if (!f) return false;
    }
    std::error_code erreur;
    std::filesystem::rename(temporaire, chemin, erreur);
    if (erreur) {  // certains systemes refusent de remplacer un fichier existant
        std::filesystem::remove(chemin, erreur);
        std::filesystem::rename(temporaire, chemin, erreur);
    }
    return !erreur;
}

Bilan Salon::Lire(std::istream &entree) {
    Bilan bilan;
    std::string ligne;
    if (!std::getline(entree, ligne)) return bilan;
    if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
    if (ligne != "SALON 1") return bilan;  // pas notre fichier : on n'y touche pas
    bilan.fichierTrouve = true;
    mListe.clear();  // l'en-tete est bon : on remplace le contenu du salon
    mProchainId = 1;

    while (std::getline(entree, ligne)) {
        if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
        if (ligne.empty()) continue;

        // Decoupage en 5 champs, le reste de la ligne est le nom du client.
        std::string champ[5];
        std::size_t debut = 0;
        bool complet = true;
        for (int i = 0; i < 5; ++i) {
            const std::size_t fin = ligne.find(';', debut);
            if (fin == std::string::npos) {
                complet = false;
                break;
            }
            champ[i] = ligne.substr(debut, fin - debut);
            debut = fin + 1;
        }
        const std::string client = complet ? ligne.substr(debut) : "";

        int nombre[4] = {};  // id, coiffeur, jour, debut
        Sorte sorte = Sorte::COUPE;
        bool bon = complet && SorteDepuisNom(champ[1], sorte);
        if (bon) {
            const int numero[4] = {0, 2, 3, 4};  // quels champs sont des nombres
            for (int i = 0; i < 4 && bon; ++i) {
                try {
                    std::size_t lu = 0;
                    nombre[i] = std::stoi(champ[numero[i]], &lu);
                    bon = lu == champ[numero[i]].size();
                } catch (...) {
                    bon = false;
                }
            }
        }
        // Meme regles que pour une reservation neuve : nom, horaires, chevauchement.
        bon = bon && nombre[0] > 0 && Trouver(nombre[0]) == nullptr &&
              client.find_first_not_of(' ') != std::string::npos &&
              Verifier(nombre[1], nombre[2], nombre[3], Duree(sorte), -1) == Resultat::OK;
        if (!bon) {
            ++bilan.ignorees;
            continue;
        }
        mListe.push_back(Creer(sorte, nombre[0], nombre[1], nombre[2], nombre[3], client));
        mProchainId = std::max(mProchainId, nombre[0] + 1);
        ++bilan.lues;
    }
    return bilan;
}

Bilan Salon::Charger(const std::string &chemin) {
    std::ifstream f(chemin);
    if (!f) return Bilan();  // premier lancement : pas de fichier, salon vide
    return Lire(f);
}
