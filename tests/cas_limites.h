// Cas limites du salon : horaires, enchainements, deplacements, annulations.
// Ce fichier n'utilise que modele/ : aucune fenetre.
#pragma once
#include <cstdio>
#include "Salon.h"

inline int CasLimites() {
    int echecs = 0;
    auto verifie = [&](bool ok, const char *quoi) {
        std::printf("%s %s\n", ok ? "[OK]   " : "[ECHEC]", quoi);
        if (!ok) ++echecs;
    };
    const int H = 60;

    {   // Horaires : 08:00 et 19:00 sont les bornes
        Salon s;
        verifie(s.Reserver(Sorte::COUPE, 0, 0, 8 * H, "A") == Resultat::OK, "L1. coupe des l'ouverture (08:00)");
        verifie(s.Reserver(Sorte::COUPE, 0, 0, 7 * H + 45, "B") == Resultat::HORS_HORAIRES, "L2. 07:45 refuse");
        verifie(s.Reserver(Sorte::COUPE, 1, 0, 18 * H + 30, "C") == Resultat::OK, "L3. coupe 18:30-19:00 acceptee");
        verifie(s.Reserver(Sorte::COUPE, 1, 0, 18 * H + 45, "D") == Resultat::HORS_HORAIRES, "L4. coupe qui finit a 19:15 refusee");
        verifie(s.Reserver(Sorte::TRESSES, 2, 0, 15 * H, "E") == Resultat::OK, "L5. tresses 15:00-19:00 acceptees");
    }
    {   // Enchainements : le bord d'une reservation n'est pas un chevauchement
        Salon s;
        s.Reserver(Sorte::SOIN, 0, 0, 10 * H, "A");   // 10:00-11:00
        verifie(s.Reserver(Sorte::COUPE, 0, 0, 11 * H, "B") == Resultat::OK, "L6. juste apres le soin : accepte");
        verifie(s.Reserver(Sorte::COUPE, 0, 0, 9 * H + 30, "C") == Resultat::OK, "L7. juste avant le soin : accepte");
        verifie(s.Reserver(Sorte::COUPE, 0, 0, 9 * H + 45, "D") == Resultat::CHEVAUCHEMENT, "L8. 09:45 mord sur le soin : refuse");
        verifie(s.Reserver(Sorte::COUPE, 0, 0, 10 * H + 15, "E") == Resultat::CHEVAUCHEMENT, "L9. au milieu du soin : refuse");
        verifie(s.Reserver(Sorte::COUPE, 0, 1, 10 * H, "F") == Resultat::OK, "L10. meme heure un autre jour : accepte");
    }
    {   // Donnees invalides
        Salon s;
        verifie(s.Reserver(Sorte::COUPE, 3, 0, 9 * H, "A") == Resultat::INVALIDE, "L11. coiffeur inexistant");
        verifie(s.Reserver(Sorte::COUPE, 0, 7, 9 * H, "A") == Resultat::INVALIDE, "L12. jour inexistant");
        verifie(s.Reserver(Sorte::COUPE, 0, 0, 9 * H, "") == Resultat::NOM_VIDE, "L13. nom vide");
        verifie(s.Liste().empty(), "L14. aucun refus n'a ajoute de reservation");
    }
    {   // Premier creneau libre
        Salon s;
        s.Reserver(Sorte::TRESSES, 0, 0, 8 * H, "A");   // 08:00-12:00
        verifie(s.PremierLibre(0, 0, 30, 8 * H) == 12 * H, "L15. premier creneau apres les tresses : 12:00");
        verifie(s.PremierLibre(0, 1, 30, 8 * H) == 8 * H, "L16. jour vide : des l'ouverture");
        verifie(s.PremierLibre(0, 0, 30, 18 * H + 50) == -1, "L17. trop tard pour une coupe : -1");
    }
    {   // Deplacements et annulations
        Salon s;
        s.Reserver(Sorte::TRESSES, 0, 0, 9 * H, "Awa");   // id 1
        s.Reserver(Sorte::COUPE, 1, 0, 9 * H, "Bea");     // id 2
        verifie(s.Deplacer(1, 1, 0, 9 * H) == Resultat::CHEVAUCHEMENT, "L18. deplacement sur Bea refuse");
        verifie(s.Trouver(1)->Coiffeur() == 0, "L19. apres refus, Awa est restee chez le coiffeur 0");
        verifie(s.Deplacer(1, 2, 0, 9 * H) == Resultat::OK, "L20. deplacement vers le coiffeur libre accepte");
        verifie(s.Deplacer(1, 2, 0, 16 * H) == Resultat::HORS_HORAIRES, "L21. deplacement qui sortirait des horaires refuse");
        verifie(s.Annuler(2) && s.Liste().size() == 1, "L22. annulation de Bea");
        verifie(s.Reserver(Sorte::COUPE, 1, 0, 9 * H, "Cora") == Resultat::OK, "L23. la place de Bea est libre");
        verifie(s.ChiffreSemaine(2) == 10000 && s.ChiffreSemaine(1) == 2000, "L24. chiffre par coiffeur");
    }
    std::printf("\nCas limites : %d echec(s)\n", echecs);
    return echecs;
}
