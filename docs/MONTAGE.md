# Montage

Débranche toujours l'USB avant de toucher aux fils. Les longueurs de vis suivent le modèle actuel, dont plusieurs cotes sont encore estimées.

## 1. Mesurer les pièces reçues

- À faire avant d'imprimer et d'acheter les vis M4 et M5.
- Barre : longueur, entraxes des trous, filetage de chaque bout.
- Carte écran : largeur, hauteur, entraxes des 4 trous, épaisseur de la dalle, place de l'image.
- PN532 et HX711 : largeur et longueur.
- Prise USB-C : diamètre du filetage et longueur du corps.
- Bobines : largeur entre les flasques et diamètre.
- Si une cote diffère, corrigez-la d'abord dans le modèle.

## 2. Imprimer les pièces

- Voir `modele3d/impression`.
- Garde les parois et le remplissage enregistrés dans les fichiers.
- Plaque du couvercle et du panneau : désactive la bordure, les deux pièces sont proches.

## 3. Souder les barrettes de broches

- Le fer brûle et la soudure fume : aérez, et posez le fer sur son support.
- PN532 : broches du côté des composants.
- HX711 : broches du côté de la puce, sur GND, DT, SCK, VCC.
- La carte écran n'a rien à souder.

## 4. Régler le lecteur NFC en I2C

- Sur le PN532, mettez l'interrupteur 1 sur ON et le 2 sur OFF.
- Vérifiez avec le tableau imprimé sur la carte.
- Faites-le maintenant : après montage ils sont cachés.

## 5. Préparer les deux câbles

- Prises de 1,25 mm au dos de la carte écran, Dupont femelle à l'autre bout.
- Câble I2C : 3.3V, IO32, IO25, GND. Câble SPI : seuls IO19 et IO21 servent.
- Soudez un deuxième fil Dupont sur le 3.3V et un autre sur le GND du câble I2C : ils iront au HX711.
- Gaine thermo sur chaque soudure. Isolez les bouts d'IO23 et IO18.
- Les couleurs varient : suivez les noms imprimés sur la carte.

## 6. Charger le programme

- Sur la table, avant le montage : câble USB de l'ordinateur dans la prise de la carte écran.
- Chargez le programme et vérifiez que l'écran s'allume et réagit au doigt.
- Ensuite, débranchez.

## 7. Glisser les 14 écrous

- Un écrou M3 par fente : 4 dans les grosses colonnes de la base, 4 sous le couvercle, 4 au dos du panneau, 2 dans le plateau.
- Poussez-les au fond, puis vérifiez au jour qu'ils sont en face du trou.
- Dans le plateau, l'écrou entre par-dessous puis glisse vers l'avant.
- Un petit bout de ruban empêche ceux du plateau de ressortir.

## 8. Monter les 4 vis de butée

- Vis M3 x 35 par-dessous, dans les grosses colonnes.
- Elles frottent dans le plastique : c'est voulu, pour garder le réglage.
- Arrêtez quand la pointe affleure le haut de la colonne. Le réglage vient à la fin.

## 9. Poser l'écran dans le panneau

- Panneau à l'envers sur un chiffon. Retirez le film de l'écran.
- Dalle dans le creux, prise USB-C à droite quand on regarde de face.
- La dalle ne doit pas forcer : elle reste juste sous le cadre.

## 10. Visser l'écran

- 4 vis M3 x 6 par l'arrière, à travers les trous de la carte, directement dans le plastique.
- Pas plus longues : elles marqueraient la façade.
- Vissez droit et doucement, arrêtez dès que la carte ne bouge plus. Trop serré, le tactile réagit tout seul.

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

## 14. Monter la prise USB-C au dos

- Passez le câble puis le corps par le trou, de l'extérieur.
- Enfilez l'écrou par le câble et serrez-le à la main contre la paroi.
- Gardez la fente de la prise à l'horizontale.

## 15. Brancher le HX711

- USB débranché. Panneau couché devant la base.
- Fiez-vous aux noms imprimés, l'ordre des broches varie.
- VCC sur 3.3V, GND sur GND, DT sur IO19, SCK sur IO21.
- Jamais le 5V de la prise UART. Tenez les fils loin de la barre.

## 16. Brancher l'alimentation

- Fiche mâle de la prise arrière dans la prise USB-C de la carte écran.
- Faites passer le câble le long du côté droit, avec un attache-câble, sans toucher la barre ni le bras.
- N'utilisez pas la prise BAT : elle est réservée à une batterie.

## 17. Fixer le lecteur sous le couvercle

- Couvercle à l'envers. Composants vers vous, face antenne contre le couvercle.
- 2 écrous dans la barrette, barrette sur la carte.
- 2 vis M3 x 12 par le dessus du couvercle.

## 18. Brancher le lecteur et tout essayer

- USB débranché : VCC sur 3.3V, GND sur GND, SDA sur IO32, SCL sur IO25.
- Puis alimentez par la prise arrière.
- Vérifiez avant de fermer : écran allumé, badge bleu lu, poids qui bouge si vous appuyez sur la barre.
- Débranchez.

## 19. Fermer le panneau de l'écran

- Rangez les fils sous l'écran, sans les pincer sur les bords.
- Par-dessous : 2 vis M3 x 12 tout devant, 2 vis M3 x 16 dans les trous profonds juste derrière.
- Tenez le panneau en place en retournant la base.

## 20. Fermer la base

- Rangez les fils sur les côtés : aucun sous la barre ni dans l'ouverture du couvercle.
- Lecteur vers l'avant.
- 4 vis M3 x 16 par-dessous, dans les trous profonds des coins.

## 21. Visser le bras sur la barre

- Le côté creusé du bras regarde vers le bas et vers l'avant. Il passe par l'ouverture du couvercle.
- 2 rondelles larges et 2 vis M4 x 20 par le dessus.
- Tenez le bras en serrant, pour ne pas tordre la barre.
- Vérifiez qu'une feuille passe entre le bras et l'avant de la barre.

## 22. Fixer le plateau par-dessous

- Posez le plateau sur un chiffon, à l'envers, et la balance retournée dessus. Repère NFC vers l'écran.
- Passez chaque vis M3 x 16 par un des deux trous au milieu du dessous, collée à la clé avec un bout de ruban.
- Serrez doucement, sans vous appuyer sur la balance : la barre est fragile.
- Pour rouvrir plus tard, commencez par ces deux vis.

## 23. Régler les 4 butées

- Elles sont là pour protéger la cellule si on appuie fort.
- Par-dessous, montez chaque vis jusqu'à toucher le plateau, puis redescendez de 1 tour.
- Posez une bobine pleine : une feuille de papier doit encore glisser au-dessus de chaque vis.
- Sinon, redescendez un peu.

## 24. Étalonner la balance

- Dans les réglages de l'écran ou du site, plateau vide : faites le zéro.
- Posez un objet de 1 kg environ, pesé sur une balance de cuisine, et entrez son poids.
- Déplacez-le au bord : l'écart doit rester de quelques grammes.

## 25. Coller une étiquette par bobine

- Autocollant NTAG215 sur le flanc, centre à 58 mm de l'axe de la bobine.
- Pour l'identifier : à plat, étiquette en bas sur le repère NFC.
- Pour la laisser debout ensuite : un flasque dans chaque fente.
- Notez aussi le poids d'une bobine vide de chaque marque.
