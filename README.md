# Salon de coiffure
```
Planning des reservations d'un salon a trois postes. Refuse les chevauchements, propose le prochain
creneau libre, deplace une reservation sans en ecraser une autre, affiche le chiffre de la semaine.
```
## Construire (Windows 64 bits)
```
- NKCode 1.7.1 : https://github.com/Rihen-Universe/NKCode-Beta/releases/tag/v1.7.1
- Kit NKCanvas 1.0.0, fichier NKCanvas-1.0.0-windows-x86_64-clang18-libcxx-sansvulkan-statique.zip :
  https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/nkcanvas-v1.0.0
- Decompresser le kit dans Kits\ (on doit obtenir Kits\NKCanvas\). Le kit ne va pas dans le depot.

      C:\Outils\NKCode\tools\jenga.cmd build --config Release
```
## Lancer
```
    Build\Bin\Release-Windows\Salon\Salon.exe --exemple
    Build\Bin\Release-Windows\Tests\Tests.exe
```
## Sauvegarde
```
Les reservations sont ecrites dans `salon.txt` (a cote du programme) apres chaque changement, et relues au
lancement. Le fichier se lit dans le Bloc-notes : une reservation par ligne. `--exemple` utilise un autre
fichier, `salon_exemple.txt`, pour ne pas toucher aux vraies reservations.
```
## Video
pour le dernier jalon
```
(lien a ajouter en S6)
```
