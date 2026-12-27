//jalon 4 mise a jours 
// La famille d'objets du salon : une Reservation, et ses trois sortes de prestations.
// Ce dossier ne connait ni NKWindow, ni NKCanvas, ni NKGui.
#pragma once
#include <string>

class Reservation {
public:
    Reservation(int id, int coiffeur, int jour, int debut, const std::string &client)
        : mId(id), mCoiffeur(coiffeur), mJour(jour), mDebut(debut), mClient(client) {}
    virtual ~Reservation() = default;

    // Ce qui change d'une sorte a l'autre
    virtual const char *Nom() const = 0;
    virtual int Duree() const = 0;   // minutes
    virtual int Prix() const = 0;    // FCFA

    int Id() const { return mId; }
    int Coiffeur() const { return mCoiffeur; }
    int Jour() const { return mJour; }
    int Debut() const { return mDebut; }
    int Fin() const { return mDebut + Duree(); }
    const std::string &Client() const { return mClient; }

    void Deplacer(int coiffeur, int jour, int debut) {
        mCoiffeur = coiffeur;
        mJour = jour;
        mDebut = debut;
    }

private:
    int mId, mCoiffeur, mJour, mDebut;
    std::string mClient;
};

// Durees et prix a ajuster avec la personne servie.
class Tresses : public Reservation {
public:
    using Reservation::Reservation;
    const char *Nom() const override { return "Tresses"; }
    int Duree() const override { return 240; }
    int Prix() const override { return 10000; }
};

class Coupe : public Reservation {
public:
    using Reservation::Reservation;
    const char *Nom() const override { return "Coupe"; }
    int Duree() const override { return 30; }
    int Prix() const override { return 2000; }
};

class Soin : public Reservation {
public:
    using Reservation::Reservation;
    const char *Nom() const override { return "Soin"; }
    int Duree() const override { return 60; }
    int Prix() const override { return 5000; }
};
