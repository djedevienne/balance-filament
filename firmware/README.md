# Programme de la balance

Programme pour la carte écran tactile 4" ESP32-32E (ST7796, tactile résistif XPT2046), avec HX711 et PN532.
Il compile et ses écrans ont été vérifiés dans un simulateur, mais il n'a pas encore été essayé sur le matériel.

## Câblage (tout en 3,3 V)

L'écran et le tactile sont déjà reliés sur la carte. Il reste deux modules :

| Module | Broche du module | Carte écran |
|---|---|---|
| PN532 | SDA | IO32 (prise I2C) |
| PN532 | SCL | IO25 (prise I2C) |
| HX711 | SCK | IO21 (prise SPI) |
| HX711 | DT | IO19 (prise SPI) |
| Les deux | VCC | 3.3V (prise I2C) |
| Les deux | GND | GND (prise I2C) |

Fie-toi aux noms imprimés sur la carte : l'ordre des broches varie. Vérifie au multimètre que la prise I2C fournit bien 3,3 V.
Ne mets rien dans le lecteur microSD : il partage IO19.
N'utilise pas la prise batterie pour alimenter la balance.
Interrupteurs du PN532 en mode I2C (le tableau est imprimé sur la carte, en général 1 = ON, 2 = OFF).
Cellule vers HX711 : rouge E+, noir E-, blanc A-, vert A+.
Débranche l'USB avant de toucher aux fils.

## Installer le programme

Avec [PlatformIO](https://platformio.org/), dans ce dossier :

```
pio run -t upload
```

Pour les mises à jour suivantes, envoie `.pio/build/balance/firmware.bin` depuis les réglages du site : les bobines et le Wi-Fi sont conservés.

## Premier démarrage

1. L'écran demande de toucher les flèches dans les coins : utilise le stylet fourni.
2. Scanne le code affiché avec ton téléphone pour rejoindre le Wi-Fi de la balance, ouvre http://192.168.4.1 et choisis ton Wi-Fi (2,4 GHz).
3. Sur l'écran : Réglages, Étalonner la balance. Plateau vide, fais le zéro, puis pose un objet de poids connu.
4. Le site est sur http://balance.local, ou par le code à scanner dans Réglages, Ouvrir le site.

Si l'image est à l'envers : Réglages, Retourner l'écran.

## Utilisation

- Bobine à plat, étiquette sur le repère NFC : elle est reconnue et pesée toute seule.
- Bobine debout : choisis-la dans « Mes bobines », puis « Peser cette bobine ». Tu peux aussi passer son étiquette devant le repère juste avant de la poser.
- Nouvelle étiquette : l'écran et le site proposent de créer la bobine ou de l'associer.
- Bobine neuve : « Calculer : bobine neuve posée » trouve le poids à vide à partir du poids de filament neuf.

## Home Assistant

Il faut un serveur MQTT (add-on Mosquitto). Renseigne son adresse dans les réglages du site :
les capteurs apparaissent tout seuls. Pour retirer 85 g de la bobine active, publie
`{"grammes": 85}` sur le sujet indiqué dans les réglages. N'active pas « retain » :
le retrait serait refait à chaque reconnexion.

Le site n'a pas de mot de passe (sauf pour les mises à jour) : garde-le sur ton réseau local.
