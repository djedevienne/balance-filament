# Montage

Débranche toujours l'USB avant de toucher aux fils. Les longueurs de vis suivent le modèle actuel, dont plusieurs cotes sont encore estimées.

## 1. Mesurer les pièces reçues

- À faire avant d'imprimer et d'acheter les vis M4 et M5.
- Barre : longueur, entraxes des trous, filetage de chaque bout.
- PN532, écran, ESP32, HX711 : largeur et longueur.
- Bobines : largeur entre les flasques et diamètre.
- Si une cote diffère du modèle, corrigez-la d'abord dans le modèle.

## 2. Imprimer les pièces

- Voir `modele3d/impression`.
- Garde les parois et le remplissage enregistrés dans les fichiers.

## 3. Souder les barrettes de broches

- Le fer brûle et la soudure fume : aérez, et posez le fer sur son support.
- PN532 : broches du côté des composants.
- HX711 : broches du côté de la puce, sur GND, DT, SCK, VCC.
- Écran et ESP32 : rien à faire si leurs broches sont déjà soudées.

## 4. Régler le lecteur NFC en I2C

- Sur le PN532, mettez l'interrupteur 1 sur ON et le 2 sur OFF.
- Vérifiez avec le tableau imprimé sur la carte.
- Faites-le maintenant : après montage ils sont cachés.

## 5. Préparer les fils partagés

- L'ESP32 n'a qu'une broche 3V3 pour trois modules.
- Coupez des fils Dupont en deux et dénudez les bouts coupés.
- Soudez ensemble, chacun sous gaine thermo :
- 3V3 : 4 fils. GND : 4 fils.
- SDA : 3 fils. SCL : 3 fils.
- Gardez 2 fils entiers pour DT et SCK.

## 6. Glisser les 8 écrous dans la base

- Un écrou M3 par fente : 4 dans les grosses colonnes, 4 dans les coins.
- Poussez-les au fond, puis vérifiez au jour qu'ils sont en face du trou.

## 7. Monter les 4 vis de butée

- Vis M3 x 35 par-dessous, dans les grosses colonnes.
- Elles frottent dans le plastique : c'est voulu, pour garder le réglage.
- Arrêtez quand la pointe affleure le haut de la colonne. Le réglage vient à la fin.

## 8. Plaquer l'écran derrière la fenêtre

- Retirez le film de l'écran et branchez ses 4 fils.
- Vitre contre la fenêtre, broches vers le haut.
- Glissez 2 écrous dans la barrette, posez-la au dos de la carte.

## 9. Visser l'écran depuis la façade

- Deux vis M3 x 12, sans forcer : la vitre est fragile.
- Centrez l'image dans la fenêtre avant de serrer.

## 10. Fixer l'ESP32

- Broches vers le haut, prise USB vers le trou du dos.
- Penchez la carte, engagez l'USB sous le petit coin, puis baissez l'autre bout.
- 2 écrous dans la barrette, puis 2 vis M3 x 20 par-dessous.

## 11. Souder la cellule sur le HX711

- Le fer brûle : tenez les fils avec une pince.
- Rouge sur E+, noir sur E-, blanc sur A-, vert sur A+.
- Si vos couleurs diffèrent, suivez la fiche du vendeur.
- Le HX711 reste à côté de la barre pour l'instant.

## 12. Visser la barre sur sa tour

- Côté des fils sur la tour, flèche gravée à l'arrière et pointée vers le bas.
- Par-dessous : 2 rondelles puis 2 vis M5 x 16.
- Serrez ferme mais sans écraser le plastique.
- Le reste de la barre ne doit rien toucher.

## 13. Fixer le HX711

- Broches vers l'avant, puce vers le haut.
- 2 écrous dans la barrette, barrette sur la carte.
- 2 vis M3 x 16 par-dessous.

## 14. Brancher l'écran et le HX711

- USB débranché. Fiez-vous aux noms imprimés sur les cartes, leur ordre varie.
- Écran : VCC sur 3V3, GND sur GND, SDA sur D21, SCL sur D22.
- HX711 : VCC sur 3V3, GND sur GND, DT sur D32, SCK sur D33.
- Jamais VIN (5 V). Tenez les fils loin de la barre.

## 15. Fixer le lecteur sous le couvercle

- Couvercle à l'envers. Composants vers vous, face antenne contre le couvercle.
- 2 écrous dans la barrette, barrette sur la carte.
- 2 vis M3 x 12 par le dessus du couvercle.

## 16. Brancher le lecteur et tout essayer

- USB débranché : VCC sur 3V3, GND sur GND, SDA sur D21, SCL sur D22.
- Puis branchez l'USB et chargez le programme.
- Vérifiez avant de fermer : écran allumé, badge bleu lu, poids qui bouge si vous appuyez sur la barre.
- Débranchez l'USB.

## 17. Fermer la base

- Rangez les fils sur les côtés : aucun sous la barre ni dans l'ouverture du couvercle.
- Lecteur vers l'avant.
- 4 vis M3 x 12 dans les coins.

## 18. Visser le bras sous le plateau

- Un écrou M3 dans le logement hexagonal du bras.
- Le côté creusé du bras regarde vers le bas, l'écrou vers l'avant (repère NFC).
- 1 vis M3 x 16 par le dessus du plateau. Alignez les deux trous arrière avant de serrer.

## 19. Monter le plateau sur la barre

- Le bras descend dans l'ouverture et ne touche que le bout arrière de la barre.
- 2 rondelles larges et 2 vis M4 x 25.
- Tenez le plateau en serrant, pour ne pas tordre la barre.
- Vérifiez qu'une feuille passe entre le bras et l'avant de la barre.

## 20. Régler les 4 butées

- Elles sont là pour protéger la cellule si on appuie fort.
- Par-dessous, montez chaque vis jusqu'à toucher le plateau, puis redescendez de 1 tour.
- Posez une bobine pleine : une feuille de papier doit encore glisser au-dessus de chaque vis.
- Sinon, redescendez un peu.

## 21. Étalonner la balance

- Plateau vide : faites le zéro.
- Posez un objet de 1 kg environ, pesé sur une balance de cuisine, et entrez son poids.
- Déplacez-le au bord : l'écart doit rester de quelques grammes.

## 22. Coller une étiquette par bobine

- Autocollant NTAG215 sur le flanc, centre à 58 mm de l'axe de la bobine.
- Pour l'identifier : à plat, étiquette en bas sur le repère NFC.
- Pour la laisser debout ensuite : un flasque dans chaque fente.
- Notez aussi le poids d'une bobine vide de chaque marque.
