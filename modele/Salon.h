/ Le salon : garde les reservations et applique les regles.
// JALON S3 : regles (reserver, chevauchement, premier creneau libre, deplacer, chiffre).
// JALON S4 : sauvegarde dans un fichier texte (voir Sauver / Charger plus bas).
#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>
#include "Reservation.h"

enum class Sorte { TRESSES, COUPE, SOIN };
enum class Resultat { OK, NOM_VIDE, INVALIDE, HORS_HORAIRES, CHEVAUCHEMENT, INTROUVABLE };

// Ce que Charger a trouve dans le fichier (jalon S4).
struct Bilan {
    bool fichierTrouve = false;  // le fichier existe et son en-tete est bon
    int lues = 0;                // reservations rechargees
    int ignorees = 0;            // lignes abimees ou qui se chevauchent : sautees
};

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

    // ---- Jalon S4 : sauvegarde dans un fichier texte, relue au lancement ----
    // Ecrit toutes les reservations. Renvoie false si le fichier n'a pas pu etre ecrit.
    bool Sauver(const std::string &chemin) const;
    // Remplace le contenu du salon par celui du fichier. Une ligne abimee est sautee, jamais fatale.
    Bilan Charger(const std::string &chemin);
    // Memes operations sur un flux : c'est ce que les tests utilisent, sans toucher au disque.
    void Ecrire(std::ostream &sortie) const;
    Bilan Lire(std::istream &entree);

private:
    static bool SorteDepuisNom(const std::string &nom, Sorte &sorte);
    Resultat Verifier(int coiffeur, int jour, int debut, int duree, int ignorer) const;
    static std::unique_ptr<Reservation> Creer(Sorte sorte, int id, int coiffeur, int jour, int debut,
                                              const std::string &client);

    std::vector<std::unique_ptr<Reservation>> mListe;
    int mProchainId = 1;
};
