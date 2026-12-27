//jalon semain 4 - mise a jour du modele
// Le salon : garde les reservations et applique les regles.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Reservation.h"

enum class Sorte { TRESSES, COUPE, SOIN };
enum class Resultat { OK, NOM_VIDE, INVALIDE, HORS_HORAIRES, CHEVAUCHEMENT, INTROUVABLE };

class Salon {
public:
    static const int NB_COIFFEURS = 3;
    static const int NB_JOURS = 7;
    static const int OUVERTURE = 8 * 60;
    static const int FERMETURE = 19 * 60;
    static const int PAS = 15;

    Resultat Reserver(Sorte sorte, int coiffeur, int jour, int debut, const std::string &client);
    Resultat Deplacer(int id, int coiffeur, int jour, int debut);
    bool Annuler(int id);
    void Vider() { mListe.clear(); }

    // Premier debut libre a partir de `depuis`, -1 s'il n'y en a pas.
    // `ignorer` : la reservation qu'on deplace ne se gene pas elle-meme.
    int PremierLibre(int coiffeur, int jour, int duree, int depuis, int ignorer = -1) const;
    int ChiffreSemaine(int coiffeur) const;

    const Reservation *Trouver(int id) const;
    const std::vector<std::unique_ptr<Reservation>> &Liste() const { return mListe; }

    static int Duree(Sorte sorte);

private:
    Resultat Verifier(int coiffeur, int jour, int debut, int duree, int ignorer) const;
    static std::unique_ptr<Reservation> Creer(Sorte sorte, int id, int coiffeur, int jour, int debut,
                                              const std::string &client);

    std::vector<std::unique_ptr<Reservation>> mListe;
    int mProchainId = 1;
};
