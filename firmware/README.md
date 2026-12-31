# Programme de la balance

ESP32 DevKit 30 broches (ESP32-WROOM-32), environnement PlatformIO.

## Câblage (tout en 3,3 V)

| Module | Broche du module | Broche de l'ESP32 |
|---|---|---|
| PN532 et écran | SDA | D21 |
| PN532 et écran | SCL | D22 |
| HX711 | DT | D32 |
| HX711 | SCK | D33 |
| Les trois modules | VCC | 3V3 |
| Les trois modules | GND | GND |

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

1. L'écran affiche un code de 8 caractères. Note-le : il sert aussi aux mises à jour.
2. Connecte ton téléphone au Wi-Fi « Balance-Filament » avec ce code, ouvre http://192.168.4.1 et choisis ton Wi-Fi (2,4 GHz).
3. Ouvre http://balance.local, ou l'adresse IP affichée à l'écran.
4. Réglages : plateau vide, « Faire le zéro ». Pose un objet de poids connu, saisis son poids, « Étalonner ».

## Utilisation

- Bobine à plat, étiquette sur le repère NFC : elle est reconnue et pesée toute seule.
- Bobine debout : passe d'abord l'étiquette devant le repère, puis pose-la dans les fentes (tu as 60 secondes).
- Nouvelle étiquette : le site propose de créer la bobine ou de l'associer.
- Bobine neuve : « Calculer : bobine neuve posée » trouve le poids à vide à partir du poids de filament neuf.

## Home Assistant

Il faut un serveur MQTT (add-on Mosquitto). Renseigne son adresse dans les réglages du site :
les capteurs apparaissent tout seuls. Pour retirer 85 g de la bobine active, publie
`{"grammes": 85}` sur le sujet indiqué dans les réglages. N'active pas « retain » :
le retrait serait refait à chaque reconnexion.

Le site n'a pas de mot de passe (sauf pour les mises à jour) : garde-le sur ton réseau local.
