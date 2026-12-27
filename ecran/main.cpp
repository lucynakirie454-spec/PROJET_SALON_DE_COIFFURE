// JALON S3 : fenetre, planning, formulaire, histogramme. JALON S4 : reperes "JALON S4" (Sauver, relecture).
// L'ecran : NkCanvasGuiApp. Widgets NKGui pour la saisie, dessin pour le planning et l'histogramme.
#include <cstdio>
#include <string>
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include "NKWindow/NKMain.h"
#include "Salon.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
using nkgui::NkColor;
using nkgui::NkGuiKey;
using nkgui::NkRect;

// Le fichier ou le salon est sauvegarde (jalon S4). Il se cree a cote du programme.
static const char *FICHIER = "salon.txt";
static const char *FICHIER_EXEMPLE = "salon_exemple.txt";

static const char *COIFFEURS[Salon::NB_COIFFEURS] = {"Mireille", "Sandra", "Junior"};
static const char *JOURS[Salon::NB_JOURS] = {"Lun", "Mar", "Mer", "Jeu", "Ven", "Sam", "Dim"};
static const char *ONGLETS[2] = {"Planning du jour", "Semaine"};

static const NkColor TEXTE(230, 232, 240), DOUX(150, 158, 172), TRAIT(70, 78, 94), CASE(38, 42, 52),
    ERREUR(255, 140, 130), SUCCES(120, 215, 160), ENCRE(20, 22, 30);
static const NkColor TEINTES[3] = {NkColor(200, 175, 245), NkColor(150, 220, 190), NkColor(250, 205, 130)};

static std::string Heure(int minutes) {
    char b[8];
    std::snprintf(b, sizeof(b), "%02d:%02d", minutes / 60, minutes % 60);
    return b;
}
static int Teinte(const Reservation &r) { return r.Duree() == 240 ? 0 : r.Duree() == 30 ? 1 : 2; }

class SalonApp : public NkCanvasGuiApp {
public:
    SalonApp() {
        Config().title = "Salon de coiffure";
        Config().width = 1200;
        Config().height = 660;
        Config().resizable = false;
        Config().clearColor = {26, 29, 36, 255};

        // JALON S4 : au lancement, on relit les reservations sauvegardees.
        const Bilan b = mSalon.Charger(mFichier);
        if (b.lues > 0 || b.ignorees > 0) {
            std::string m = std::to_string(b.lues) + " réservation(s) rechargée(s).";
            if (b.ignorees > 0) m += " " + std::to_string(b.ignorees) + " ligne(s) abîmée(s) ignorée(s).";
            Message(m, b.ignorees > 0);
        }
    }

protected:
    float32 TaillePoliceCorps(const NkLayoutInfo &) const noexcept override { return 16.f; }

    NkOptional<int> OnCommandLine(const NkVector<NkString> &args) override {
        for (usize i = 0; i < args.Size(); ++i)
            if (args[i] == NkString("--exemple")) {
                // Les exemples ont leur propre fichier : ils n'ecrasent jamais les vraies reservations.
                mFichier = FICHIER_EXEMPLE;
                Exemple();
            }
        return NkOptional<int>();
    }

    // --- Entrees : on les transmet a NKGui ---
    bool OnPointer(const NkPointer &p) override {
        Gui().input.mousePos = {p.x, p.y};
        if (p.phase == NkPointerPhase::NK_POINTER_DOWN) {
            Gui().input.AddMouseButtonEvent(0, true);
            mClic = true;
        } else if (p.phase == NkPointerPhase::NK_POINTER_UP || p.phase == NkPointerPhase::NK_POINTER_CANCEL) {
            Gui().input.AddMouseButtonEvent(0, false);
        }
        mX = p.x;
        mY = p.y;
        return true;
    }

    bool OnEvent(const NkEvent &e) override {
        if (const auto *t = e.As<NkTextInputEvent>()) {
            if (t->IsPrintable()) Gui().input.PushChar(t->GetCodepoint());
            return true;
        }
        if (const auto *k = e.As<NkKeyPressEvent>()) Touche(k->GetKey(), true);
        if (const auto *k = e.As<NkKeyReleaseEvent>()) Touche(k->GetKey(), false);
        return false;
    }

    void OnTick(float32 dt) override {
        if (++mImages <= 60) return;  // on ignore le demarrage
        const float32 ms = dt * 1000.f;
        mSomme += ms;
        ++mMesures;
        if (ms > mPire) mPire = ms;
    }

    void OnDraw(nkgui::NkGuiDrawList &dl) override {
        nkgui::NkGuiContext &ui = Gui();

        ui.BeginLayout(NkRect(12, 8, 420, 34));
        const int32 onglet = nkgui::TabBar(ui, "onglets", ONGLETS, 2);
        if (onglet == 0) {
            Formulaire(dl);
            Planning(dl);
        } else {
            Semaine(dl);
        }

        char b[96];
        std::snprintf(b, sizeof(b), "Temps d'image : moyen %.1f ms, pire %.1f ms",
                      mMesures ? mSomme / mMesures : 0.f, mPire);
        TextRight(dl, FontSmall(), 1188, 12, b, DOUX);
        mClic = false;
    }

private:
    void Touche(NkKey k, bool bas) {
        const bool efface = k == NkKey::NK_BACK, suppr = k == NkKey::NK_DELETE, entree = k == NkKey::NK_ENTER;
        const bool gauche = k == NkKey::NK_LEFT, droite = k == NkKey::NK_RIGHT;
        auto &touches = Gui().input.keyDown;
        if (efface) touches[static_cast<int>(NkGuiKey::Backspace)] = bas;
        if (suppr) touches[static_cast<int>(NkGuiKey::Delete)] = bas;
        if (entree) touches[static_cast<int>(NkGuiKey::Enter)] = bas;
        if (gauche) touches[static_cast<int>(NkGuiKey::Left)] = bas;
        if (droite) touches[static_cast<int>(NkGuiKey::Right)] = bas;
    }

    // Bouton NKGui ; `choisi` ajoute un cadre autour.
    bool Choix(nkgui::NkGuiDrawList &dl, const char *texte, const NkRect &r, bool choisi) {
        const bool clic = nkgui::Button(Gui(), texte, r);
        if (choisi) dl.AddRect(r, NkColor(96, 165, 250), 2.f);
        return clic;
    }

    void Formulaire(nkgui::NkGuiDrawList &dl) {
        nkgui::NkGuiContext &ui = Gui();

        Text(dl, FontSmall(), 20, 52, "Jour", DOUX);
        for (int i = 0; i < Salon::NB_JOURS; ++i)
            if (Choix(dl, JOURS[i], NkRect(20.f + i * 43.f, 70, 40, 30), mJour == i)) mJour = i;

        Text(dl, FontSmall(), 20, 110, "Nom de la cliente ou du client", DOUX);
        ui.BeginLayout(NkRect(20, 128, 300, 34));
        nkgui::InputText(ui, "##nom", mNom, sizeof(mNom));

        Text(dl, FontSmall(), 20, 170, "Prestation", DOUX);
        const char *libelles[3] = {"Tresses - 4 h - 10000 FCFA", "Coupe - 30 min - 2000 FCFA",
                                   "Soin - 1 h - 5000 FCFA"};
        for (int i = 0; i < 3; ++i)
            if (Choix(dl, libelles[i], NkRect(20, 188.f + i * 34.f, 300, 30), static_cast<int>(mSorte) == i))
                mSorte = static_cast<Sorte>(i);

        Text(dl, FontSmall(), 20, 296, "Coiffeur", DOUX);
        for (int i = 0; i < Salon::NB_COIFFEURS; ++i)
            if (Choix(dl, COIFFEURS[i], NkRect(20.f + i * 101.f, 314, 96, 30), mCoiffeur == i)) mCoiffeur = i;

        Text(dl, FontSmall(), 20, 354, "Heure de début", DOUX);
        if (nkgui::Button(ui, "- 15 min", NkRect(20, 372, 90, 30)) && mDebut > Salon::OUVERTURE) mDebut -= Salon::PAS;
        TextCentered(dl, FontBody(), 170, 378, Heure(mDebut).c_str(), TEXTE);
        if (nkgui::Button(ui, "+ 15 min", NkRect(230, 372, 90, 30)) && mDebut < Salon::FERMETURE - Salon::PAS)
            mDebut += Salon::PAS;

        if (nkgui::Button(ui, "Réserver", NkRect(20, 414, 300, 36))) Reserver();
        if (nkgui::Button(ui, "Premier créneau libre", NkRect(20, 456, 300, 30))) {
            const int t = mSalon.PremierLibre(mCoiffeur, mJour, Salon::Duree(mSorte), Salon::OUVERTURE);
            if (t < 0) {
                Message("Plus de place ce jour-là.", true);
            } else {
                mDebut = t;
                Message("Premier créneau libre : " + Heure(t), false);
            }
        }
        Text(dl, FontSmall(), 20, 496, mMessage.c_str(), mErreur ? ERREUR : SUCCES, 300);

        const Reservation *r = mSalon.Trouver(mChoisie);
        if (r == nullptr) {
            Text(dl, FontSmall(), 20, 530, "Cliquez sur une réservation pour la déplacer ou l'annuler.", DOUX, 320);
        } else {
            const std::string titre = "Choisie : " + r->Client() + " (" + r->Nom() + ")";
            Text(dl, FontSmall(), 20, 530, titre.c_str(), TEXTE, 300);
            Text(dl, FontSmall(), 20, 548, "Réglez jour, coiffeur et heure, puis :", DOUX);
            if (nkgui::Button(ui, "Déplacer ici", NkRect(20, 570, 300, 32))) Deplacer();
            if (nkgui::Button(ui, "Annuler la réservation", NkRect(20, 608, 300, 32))) {
                mSalon.Annuler(mChoisie);
                mChoisie = -1;
                Message("Réservation annulée.", false);
                Sauver();
            }
        }
        if (mSalon.Liste().empty() && nkgui::Button(ui, "Charger un exemple", NkRect(20, 612, 300, 30))) {
            Exemple();
            Sauver();
        }
    }

    void Planning(nkgui::NkGuiDrawList &dl) {
        const float32 gauche = 400.f, haut = 76.f, largeur = 258.f, hauteur = 568.f;
        const float32 parMinute = hauteur / (Salon::FERMETURE - Salon::OUVERTURE);
        for (int t = Salon::OUVERTURE; t <= Salon::FERMETURE; t += 60)
            Text(dl, FontSmall(), gauche - 48, haut + (t - Salon::OUVERTURE) * parMinute - 7, Heure(t).c_str(), DOUX);

        for (int c = 0; c < Salon::NB_COIFFEURS; ++c) {
            const float32 x = gauche + c * (largeur + 8);
            const NkRect colonne(x, haut, largeur, hauteur);
            TextCentered(dl, FontBody(), x + largeur * 0.5f, 50, COIFFEURS[c], TEXTE);
            dl.AddRectFilled(colonne, CASE);
            for (int t = Salon::OUVERTURE; t <= Salon::FERMETURE; t += 60)
                dl.AddRectFilled(NkRect(x, haut + (t - Salon::OUVERTURE) * parMinute, largeur, 1), TRAIT);

            bool surBloc = false;
            for (const auto &r : mSalon.Liste()) {
                if (r->Coiffeur() != c || r->Jour() != mJour) continue;
                const NkRect bloc(x + 3, haut + (r->Debut() - Salon::OUVERTURE) * parMinute + 1, largeur - 6,
                                  r->Duree() * parMinute - 2);
                dl.AddRectFilled(bloc, TEINTES[Teinte(*r)], 4.f);
                if (r->Id() == mChoisie) dl.AddRect(bloc, NkColor(255, 255, 255), 3.f);
                const std::string ligne = r->Client() + "  " + Heure(r->Debut()) + "-" + Heure(r->Fin());
                Text(dl, FontSmall(), bloc.x + 6, bloc.y + 6, ligne.c_str(), ENCRE, bloc.w - 12);
                if (bloc.h > 45) Text(dl, FontSmall(), bloc.x + 6, bloc.y + 24, r->Nom(), ENCRE);
                if (Dans(bloc)) {
                    surBloc = true;
                    if (mClic) {
                        mChoisie = r->Id();
                        mCoiffeur = c;
                        mDebut = r->Debut();
                    }
                }
            }
            if (mClic && !surBloc && Dans(colonne)) {  // case vide : regle le coiffeur et l'heure
                const int m = Salon::OUVERTURE + static_cast<int>((mY - haut) / parMinute);
                mCoiffeur = c;
                mDebut = m / Salon::PAS * Salon::PAS;
            }
        }
    }

    void Semaine(nkgui::NkGuiDrawList &dl) {
        nkgui::NkGuiContext &ui = Gui();
        if (nkgui::BeginPanel(ui, "Réservations de la semaine", NkRect(20, 56, 640, 588))) {
            if (nkgui::BeginTable(ui, "liste", 5)) {
                const char *titres[5] = {"Jour", "Heure", "Client", "Prestation", "Coiffeur"};
                for (const char *t : titres) nkgui::TableSetupColumn(ui, t);
                nkgui::TableHeadersRow(ui);
                for (int j = 0; j < Salon::NB_JOURS; ++j) {
                    for (int t = Salon::OUVERTURE; t < Salon::FERMETURE; t += Salon::PAS) {
                        for (const auto &r : mSalon.Liste()) {  // parcours dans l'ordre du temps
                            if (r->Jour() != j || r->Debut() != t) continue;
                            const std::string h = Heure(t);
                            const char *cases[5] = {JOURS[j], h.c_str(), r->Client().c_str(), r->Nom(),
                                                    COIFFEURS[r->Coiffeur()]};
                            nkgui::TableNextRow(ui);
                            for (const char *c : cases) {
                                nkgui::TableNextColumn(ui);
                                nkgui::Text(ui, c);
                            }
                        }
                    }
                }
                nkgui::EndTable(ui);
            }
            nkgui::EndPanel(ui);
        }

        // Histogramme : chiffre de la semaine par coiffeur
        int maxi = 1;
        for (int c = 0; c < Salon::NB_COIFFEURS; ++c)
            if (mSalon.ChiffreSemaine(c) > maxi) maxi = mSalon.ChiffreSemaine(c);
        TextCentered(dl, FontBody(), 930, 70, "Chiffre de la semaine (FCFA)", TEXTE);
        const float32 base = 590.f;
        dl.AddRectFilled(NkRect(690, base, 480, 2), TRAIT);
        for (int c = 0; c < Salon::NB_COIFFEURS; ++c) {
            const int total = mSalon.ChiffreSemaine(c);
            const float32 h = 450.f * total / maxi, x = 720.f + c * 155.f;
            dl.AddRectFilled(NkRect(x, base - h, 110, h), TEINTES[c], 4.f);
            char b[32];
            std::snprintf(b, sizeof(b), "%d", total);
            TextCentered(dl, FontBody(), x + 55, base - h - 24, b, TEXTE);
            TextCentered(dl, FontBody(), x + 55, base + 10, COIFFEURS[c], TEXTE);
        }
    }

    bool Dans(const NkRect &r) const { return mX >= r.x && mX < r.x + r.w && mY >= r.y && mY < r.y + r.h; }

    void Message(const std::string &texte, bool erreur) {
        mMessage = texte;
        mErreur = erreur;
    }

    // Apres un refus, l'heure du formulaire passe sur le prochain creneau libre.
    void Refus(Resultat v, int duree, int ignorer) {
        if (v == Resultat::NOM_VIDE) return Message("Saisissez d'abord un nom.", true);
        int t = mSalon.PremierLibre(mCoiffeur, mJour, duree, mDebut, ignorer);
        if (t < 0) t = mSalon.PremierLibre(mCoiffeur, mJour, duree, Salon::OUVERTURE, ignorer);
        const std::string cause = v == Resultat::CHEVAUCHEMENT ? "Chevauchement." : "Hors horaires.";
        if (t < 0) return Message(cause + " Plus de place ce jour-là.", true);
        mDebut = t;
        Message(cause + " Libre à " + Heure(t) + " : recliquez.", true);
    }

    void Reserver() {
        const Resultat v = mSalon.Reserver(mSorte, mCoiffeur, mJour, mDebut, mNom);
        if (v != Resultat::OK) return Refus(v, Salon::Duree(mSorte), -1);
        mNom[0] = '\0';
        Message("Réservation enregistrée.", false);
        Sauver();
    }

    void Deplacer() {
        const Reservation *r = mSalon.Trouver(mChoisie);
        if (r == nullptr) return;
        const int duree = r->Duree();
        const Resultat v = mSalon.Deplacer(mChoisie, mCoiffeur, mJour, mDebut);
        if (v != Resultat::OK) return Refus(v, duree, mChoisie);
        Message("Réservation déplacée.", false);
        Sauver();
    }

    // JALON S4 : apres chaque changement accepte, on ecrit le fichier. Si l'ecriture echoue,
    // on le dit a l'ecran : on ne laisse pas croire que tout est enregistre.
    void Sauver() {
        if (!mSalon.Sauver(mFichier)) Message("Attention : sauvegarde impossible dans " + mFichier, true);
    }

    void Exemple() {
        mSalon.Vider();
        mSalon.Reserver(Sorte::TRESSES, 0, 2, 9 * 60, "Awa");
        mSalon.Reserver(Sorte::SOIN, 0, 2, 14 * 60, "Brigitte");
        mSalon.Reserver(Sorte::COUPE, 1, 2, 8 * 60 + 30, "Carine");
        mSalon.Reserver(Sorte::SOIN, 1, 2, 10 * 60, "Diane");
        mSalon.Reserver(Sorte::COUPE, 2, 2, 9 * 60 + 30, "Fabrice");
        mSalon.Reserver(Sorte::TRESSES, 2, 2, 13 * 60, "Estelle");
    }

    Salon mSalon;
    std::string mFichier = FICHIER;
    char mNom[32] = {};
    std::string mMessage;
    Sorte mSorte = Sorte::COUPE;
    int mJour = 2, mCoiffeur = 0, mDebut = 9 * 60, mChoisie = -1;
    int mImages = 0, mMesures = 0;
    float32 mSomme = 0.f, mPire = 0.f, mX = -1.f, mY = -1.f;
    bool mClic = false, mErreur = false;
};

int nkmain(const NkEntryState &state) { return NkCanvasApp::Run<SalonApp>(state); }
