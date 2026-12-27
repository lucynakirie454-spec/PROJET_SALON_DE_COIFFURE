// Scenario console, sans fenetre : toutes les operations du salon.
#include <cstdio>
#include "Salon.h"
#include "cas_limites.h"
#include "test_sauvegarde.h"

static int gEchecs = 0;
static void Verifie(bool ok, const char *quoi) {
    std::printf("%s %s\n", ok ? "[OK]   " : "[ECHEC]", quoi);
    if (!ok) ++gEchecs;
}

int main() {
    Salon s;
    const int H = 60;
    Verifie(s.Reserver(Sorte::TRESSES, 0, 0, 9 * H, "Awa") == Resultat::OK, "1. tresses 09:00-13:00");
    Verifie(s.Reserver(Sorte::COUPE, 0, 0, 12 * H, "Bea") == Resultat::CHEVAUCHEMENT, "2. coupe a 12:00 refusee");
    Verifie(s.Reserver(Sorte::COUPE, 0, 0, 13 * H, "Bea") == Resultat::OK, "3. coupe a 13:00 acceptee");
    Verifie(s.Reserver(Sorte::SOIN, 1, 0, 9 * H, "Carine") == Resultat::OK, "4. autre coiffeur, meme heure");
    Verifie(s.Reserver(Sorte::TRESSES, 2, 0, 16 * H, "Eve") == Resultat::HORS_HORAIRES, "5. fin apres 19:00 refusee");
    Verifie(s.PremierLibre(0, 0, 30, 9 * H) == 13 * H + 30, "6. premier creneau libre pour une coupe : 13:30");

    // Le point difficile : deplacer une reservation longue (Awa, id 1)
    Verifie(s.Deplacer(1, 1, 0, 8 * H) == Resultat::CHEVAUCHEMENT, "7. deplacement sur Carine refuse");
    Verifie(s.Trouver(1)->Coiffeur() == 0 && s.Trouver(1)->Debut() == 9 * H, "8. refus : Awa n'a pas bouge");
    Verifie(s.Trouver(3)->Debut() == 9 * H && s.Trouver(3)->Coiffeur() == 1, "9. refus : Carine n'est pas ecrasee");
    Verifie(s.Deplacer(1, 0, 0, 8 * H + 30) == Resultat::OK, "10. glisser sur son propre creneau accepte");
    Verifie(s.Deplacer(1, 2, 0, 9 * H) == Resultat::OK, "11. changement de coiffeur accepte");
    Verifie(s.PremierLibre(0, 0, 240, 8 * H) == 8 * H, "12. l'ancienne place est liberee");

    Verifie(s.ChiffreSemaine(2) == 10000 && s.ChiffreSemaine(1) == 5000, "13. chiffre de la semaine");
    Verifie(s.Annuler(1) && s.Liste().size() == 2 && s.ChiffreSemaine(2) == 0, "14. annulation");
    Verifie(!s.Annuler(1) && s.Deplacer(1, 0, 0, 9 * H) == Resultat::INTROUVABLE, "15. reservation disparue");
    Verifie(s.Reserver(Sorte::COUPE, 0, 0, 10 * H, "   ") == Resultat::NOM_VIDE, "16. nom vide refuse");

    gEchecs += CasLimites();
    gEchecs += sauvegarde::TestsSauvegarde();
    std::printf("\n%d echec(s) au total\n", gEchecs);
    return gEchecs == 0 ? 0 : 1;
}
