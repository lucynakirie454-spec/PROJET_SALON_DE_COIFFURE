# Decisions (a reformuler avec vos mots, a la date ou vous les validez)
## Une classe par prestation
- Probleme : trois prestations de durees et de prix differents.
- Options : un tableau de valeurs ; une classe de base Reservation et trois classes filles.
- Choix : les classes filles.
- Raison : le cadre demande une famille d'objets ; ajouter une prestation = ajouter une classe.
## Verifier avant de deplacer
- Probleme : un deplacement ne doit ecraser aucune reservation.
- Options : supprimer puis recreer ; verifier en ignorant la reservation deplacee, puis modifier.
- Choix : verifier puis modifier.
- Raison : en cas de refus, rien ne change.
