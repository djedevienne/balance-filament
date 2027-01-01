# Balance à filament connectée

Une balance pour bobines d'impression 3D : elle reconnaît la bobine grâce à une étiquette NFC, pèse le filament restant et tient la liste de tes bobines sur son écran tactile et son propre site web.

> **Prototype.** Le programme compile et le site et l'écran ont été testés avec une balance simulée, mais rien n'a encore été essayé sur le vrai matériel. Plusieurs cotes du modèle 3D sont estimées : mesure tes pièces avant d'imprimer.

![Modèle 3D de la balance](docs/modele.png)

## Ce qu'elle fait

- Aucune vis visible une fois montée : tout se visse par-dessous
- Pose une bobine à plat, ou debout dans les deux fentes du plateau
- Reconnaît les étiquettes NTAG213/215/216 et, par leur numéro, les puces d'origine Bambu Lab
- Permet de choisir, peser et créer une bobine sur l'écran tactile
- Affiche le filament restant sur son écran et sur son site, avec historique et alerte de stock bas
- Crée ses capteurs dans Home Assistant par MQTT
- Se met à jour par Wi-Fi

![Écran tactile de la balance](docs/ecrans.png)

![Site web de la balance](docs/site.png)

## Matériel

| Pièce | Quantité |
|---|---|
| Carte écran tactile 4" ESP32-32E, 320 × 480, ST7796 (type E32R40T) | 1 |
| Cellule de charge 5 kg, barre 80 × 12,7 × 12,7 mm, avec module HX711 | 1 |
| Lecteur NFC PN532 V3 (I2C) | 1 |
| Câbles 1,25 mm 4 broches vers Dupont femelle | 2 |
| Prolongateur USB-C à visser, femelle vers mâle, filetage d'environ 22 mm, câble de 33 cm | 1 |
| Étiquettes NTAG215 rondes, 25 mm | 1 par bobine |
| Vis M3 à tête fraisée : 4 × 35 mm, 10 × 16 mm, 4 × 12 mm, 4 × 6 mm | 22 |
| Écrous M3 | 18 |
| Vis M4 × 20 et rondelles larges (à confirmer selon la barre) | 2 |
| Vis M5 × 16 et rondelles (à confirmer selon la barre) | 2 |
| Filament : environ 390 g de PETG et 151 g de PLA | |

## Contenu

- [`firmware/`](firmware) : programme de l'ESP32, câblage et mise en route
- [`docs/MONTAGE.md`](docs/MONTAGE.md) : montage pas à pas
- [`modele3d/impression/`](modele3d/impression) : 3 fichiers 3MF pour une plaque de 256 × 256 mm (Bambu Lab A1, P1, X1)
- [`modele3d/balance_complete.step`](modele3d/balance_complete.step) : modèle complet pour logiciel de CAO
- [`modele3d/source/`](modele3d/source) : sources paramétriques du modèle

## Limites connues

- Debout, la bobine est trop loin du lecteur NFC : choisis-la sur l'écran, ou passe d'abord son étiquette sur le repère.
- Le site n'a pas de mot de passe, sauf pour les mises à jour. Garde-le sur ton réseau local, sans l'ouvrir sur Internet.
- La place pour la fiche USB-C derrière l'écran est juste : à essayer avant de fermer.
