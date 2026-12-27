# Decisions (validees le 27/12/2026)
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
## Sauvegarde : un fichier texte, une reservation par ligne (jalon S4)
- Probleme : les reservations disparaissaient a la fermeture du programme.
- Options : un fichier binaire (copie de la memoire) ; un fichier texte lisible, une ligne par reservation.
- Choix : fichier texte `salon.txt`, ligne `numero;prestation;coiffeur;jour;debut;nom`, ecrit apres chaque changement accepte.
- Raison : on peut l'ouvrir et le corriger dans le Bloc-notes ; un octet abime n'en perd qu'une ligne ; les durees et prix ne sont pas dans le fichier, donc les changer plus tard ne casse pas les anciens fichiers.
## Relecture : une ligne abimee est sautee, jamais fatale
- Probleme : un fichier modifie a la main ou coupe en route ne doit pas empecher de lancer l'application.
- Options : refuser tout le fichier a la premiere erreur ; sauter les lignes mauvaises et le dire.
- Choix : sauter la ligne (illisible, prestation inconnue, nom vide, hors horaires, chevauchement, numero deja pris) et afficher combien ont ete ignorees.
- Raison : la relecture applique les memes regles que Reserver, donc un fichier ne peut pas introduire de chevauchement.
## Ecriture sure : fichier temporaire puis renommage
- Probleme : si le programme s'arrete pendant l'ecriture, le fichier serait a moitie vide.
- Options : ecrire directement dans salon.txt ; ecrire dans salon.txt.tmp puis renommer.
- Choix : fichier temporaire puis renommage.
- Raison : l'ancien fichier reste entier tant que le nouveau n'est pas complet. Limite connue : si le renommage ne peut pas remplacer l'ancien, on supprime puis on renomme, avec un court instant sans fichier.
