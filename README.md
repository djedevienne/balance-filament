# Balance à filament connectée

Une balance pour bobines d'impression 3D : elle reconnaît la bobine grâce à une étiquette NFC, pèse le filament restant et tient la liste de tes bobines sur son propre site web.

> **Prototype.** Le programme compile et le site a été testé avec une balance simulée, mais rien n'a encore été essayé sur le vrai matériel. Plusieurs cotes du modèle 3D sont estimées : mesure tes pièces avant d'imprimer.

![Modèle 3D de la balance](docs/modele.png)

## Ce qu'elle fait

- Pose une bobine à plat, ou debout dans les deux fentes du plateau
- Reconnaît les étiquettes NTAG213/215/216 et, par leur numéro, les puces d'origine Bambu Lab
- Affiche le filament restant sur son écran et sur son site, avec historique et alerte de stock bas
- Crée ses capteurs dans Home Assistant par MQTT
- Se met à jour par Wi-Fi

![Site web de la balance](docs/site.png)

## Matériel

| Pièce | Quantité |
|---|---|
| ESP32 DevKit WROOM-32, 30 broches, USB-C | 1 |
| Cellule de charge 5 kg, barre 80 × 12,7 × 12,7 mm, avec module HX711 | 1 |
| Lecteur NFC PN532 V3 (I2C) | 1 |
| Écran OLED 1,3" SH1106 I2C | 1 |
| Étiquettes NTAG215 rondes, 25 mm | 1 par bobine |
| Vis M3 à tête fraisée : 4 × 35 mm, 2 × 20 mm, 3 × 16 mm, 8 × 12 mm | 17 |
| Écrous M3 | 17 |
| Vis M4 × 25 et rondelles larges (à confirmer selon la barre) | 2 |
| Vis M5 × 16 et rondelles (à confirmer selon la barre) | 2 |
| Filament : environ 361 g de PETG et 143 g de PLA | |

## Contenu

- [`firmware/`](firmware) : programme de l'ESP32, câblage et mise en route
- [`docs/MONTAGE.md`](docs/MONTAGE.md) : montage pas à pas
- [`modele3d/impression/`](modele3d/impression) : 3 fichiers 3MF pour une plaque de 256 × 256 mm (Bambu Lab A1, P1, X1)
- [`modele3d/balance_complete.step`](modele3d/balance_complete.step) : modèle complet pour logiciel de CAO
- [`modele3d/source/`](modele3d/source) : sources paramétriques du modèle

## Limites connues

- Debout, la bobine est trop loin du lecteur : passe d'abord son étiquette sur le repère NFC, puis pose-la dans les 60 secondes.
- Le site n'a pas de mot de passe, sauf pour les mises à jour. Garde-le sur ton réseau local, sans l'ouvrir sur Internet.
- La mise en place de l'ESP32 dans son logement reste à vérifier.
