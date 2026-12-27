//salon.cpp mise a jour semaine 4

#include "Salon.h"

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
