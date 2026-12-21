# Câbler son Notifheure XL

Ce guide montre comment brancher chaque accessoire, sur **Wemos D1 mini (ESP8266)** et sur **ESP32 DevKit (WROOM-32)**.

Seules les **matrices** sont obligatoires. Les autres accessoires sont facultatifs. Une fois branchés, activez-les dans l'interface : **Réglages** > **Matériel**.

Pour savoir si votre carte est compatible, voir [Cartes compatibles et branchements](MISE_A_JOUR.md#cartes-compatibles-et-branchements).

## Sommaire

- [Avant de commencer](#avant-de-commencer)
- [Matrices MAX7219](#matrices-max7219) (obligatoire)
- Sortie visuelle : [LED / veilleuse](#led--veilleuse), [Relais](#relais), [Anneau ou ruban Neopixel](#anneau-ou-ruban-neopixel)
- Son : [Buzzer](#buzzer), [Lecteur MP3 DFPlayer Mini](#lecteur-mp3-dfplayer-mini)
- Capteur de température : [DHT11 / DHT22](#capteur-dht11--dht22), [Sonde DS18B20](#sonde-ds18b20)
- [Photocellule](#photocellule)
- [Boutons](#boutons)

---

## Avant de commencer

> ⚠️ **Jamais de 5 V sur une broche GPIO.** L'ESP8266 et l'ESP32 fonctionnent en 3,3 V. Le 5 V sert uniquement à alimenter les matrices, l'anneau Neopixel, le DFPlayer et le relais, par leur broche VCC ou 5V. Une broche GPIO reliée au 5 V peut être détruite.

- **Débranchez le Notifheure** avant de modifier le câblage.
- **Toutes les masses sont communes** : chaque accessoire a son fil GND relié au GND de la carte.
- **Couleurs des fils** dans les schémas : rouge = 5 V, orange = 3,3 V, gris foncé = GND, bleu, vert ou violet = signal.
- Sur les **anciens Notifheure** (fabriqués avant la V1, ESP8266 seulement), CS des matrices est sur **D6** et RX du DFPlayer sur **D8**. Choisissez alors *Ancien Notifheure avant la V1* dans **Réglages** > **Matériel** > *Câblage de l'afficheur*.
- Les broches sont définies dans `include/pins.h`. Si vous en changez une, recompilez le programme et refaites vos schémas avec `python3 tools/build_schemas.py`.

### Récapitulatif des broches

| Accessoire | Wemos D1 mini (ESP8266) | ESP32 DevKit |
|---|---|---|
| Matrices DIN / CS / CLK | D7 / D8 / D5 | GPIO 23 / 5 / 18 |
| LED, relais ou Neopixel | D1 | GPIO 25 |
| Buzzer, ou TX du DFPlayer | D2 | GPIO 16 |
| RX du DFPlayer | D6 | GPIO 17 |
| Capteur de température | D0 | GPIO 4 |
| Photocellule | A0 | GPIO 33 |
| Bouton 1 / Bouton 2 | D4 / D3 | GPIO 32 / 27 |

---

## Matrices MAX7219

![Matrices MAX7219 sur Wemos D1 mini](schemas/matrices-esp8266.svg)

![Matrices MAX7219 sur ESP32](schemas/matrices-esp32.svg)

- Branchez la carte sur l'entrée du **premier** module, côté **DIN**. Les modules suivants se chaînent : sortie DOUT d'un module vers DIN du suivant, en reliant aussi VCC, GND, CS et CLK.
- Les matrices consomment beaucoup à pleine luminosité. Prévoyez une alimentation 5 V adaptée au nombre de modules : le port USB d'un ordinateur peut ne pas suffire.
- Si l'affichage est inversé, en miroir ou dans le désordre, changez le *Type de module* dans **Réglages** > **Matériel**.

---

## LED / veilleuse

![LED sur Wemos D1 mini](schemas/led-esp8266.svg)

![LED sur ESP32](schemas/led-esp32.svg)

- La LED est branchée **entre le 3,3 V et la broche**, avec une résistance de 220 Ω (de 150 à 330 Ω). Elle s'allume quand la broche passe à 0 : c'est normal.
- Dans **Réglages** > **Matériel**, *Sortie visuelle* : choisissez **LED / veilleuse**. L'intensité se règle ensuite depuis l'accueil.

---

## Relais

![Relais sur Wemos D1 mini](schemas/relais-esp8266.svg)

![Relais sur ESP32](schemas/relais-esp32.svg)

- Prenez un module relais dont l'entrée accepte une commande en **3,3 V**.
- Dans **Réglages** > **Matériel**, *Sortie visuelle*, choisissez selon votre module :
  - **Relais** : module actif à l'état haut (il s'active quand IN est à 1), ou cavalier **H/L** placé sur **H** ;
  - **Relais actif à l'état bas** : module qui s'active quand IN est à 0 (cas de beaucoup de modules bon marché), ou cavalier sur **L**.
- Si le relais s'active quand la veilleuse est éteinte, choisissez l'autre type.
- Le relais suit la veilleuse : interrupteur *LED / veilleuse* de l'accueil, boutons, MQTT et Home Assistant. Il est aussi activé pendant les notifications qui demandent un effet visuel, puis il revient à l'état de la veilleuse.
- ⚠️ Ne câblez une lampe sur le secteur (230 V) côté relais que si vous savez le faire en sécurité.

---

## Anneau ou ruban Neopixel

![Neopixel sur Wemos D1 mini](schemas/neopixel-esp8266.svg)

![Neopixel sur ESP32](schemas/neopixel-esp32.svg)

- Modèles WS2812 / WS2812B, aussi appelés « Neopixel ». Le programme gère **16 LED** par défaut (`LED_COUNT` dans `include/pins.h`).
- La résistance de 330 Ω sur DIN et le condensateur de 1000 µF entre 5 V et GND sont **conseillés** : ils protègent la première LED. Respectez le sens du condensateur : la patte « − » va au GND.
- Branchez le fil de données sur l'**entrée** de l'anneau (DIN, souvent marquée par une flèche), pas sur la sortie (DOUT).
- Dans **Réglages** > **Matériel**, *Sortie visuelle* : choisissez **Anneau / ruban Neopixel**.

---

## Buzzer

![Buzzer sur Wemos D1 mini](schemas/buzzer-esp8266.svg)

![Buzzer sur ESP32](schemas/buzzer-esp32.svg)

- Il faut un buzzer **passif**, capable de jouer des notes. Un buzzer actif émet toujours la même note et ne jouera pas les mélodies correctement.
- Respectez le sens : « + » vers la broche, « − » vers GND.
- Dans **Réglages** > **Matériel**, *Sortie son* : choisissez **HP / Buzzer**.

---

## Lecteur MP3 DFPlayer Mini

![DFPlayer sur Wemos D1 mini](schemas/dfplayer-esp8266.svg)

![DFPlayer sur ESP32](schemas/dfplayer-esp32.svg)

- Les fils se **croisent** : TX du DFPlayer va vers la broche de réception de la carte, et RX du DFPlayer vers la broche d'émission. La résistance de 1 kΩ sur RX limite les grésillements.
- Haut-parleur de 3 W maximum (4 à 8 Ω), sur SPK1 et SPK2.
- Carte microSD en **FAT32**, avec les sons dans un dossier **`01`**, nommés `001.mp3`, `002.mp3`… Le numéro choisi dans l'interface est celui du fichier.
- Sur ESP32 avec un module **WROVER**, GPIO 16 et 17 sont prises par la mémoire PSRAM : le DFPlayer ne peut pas fonctionner.
- Dans **Réglages** > **Matériel**, *Sortie son* : choisissez **Lecteur MP3 DFPlayer**.

---

## Capteur DHT11 / DHT22

![DHT sur Wemos D1 mini](schemas/dht-esp8266.svg)

![DHT sur ESP32](schemas/dht-esp32.svg)

- La résistance de 10 kΩ entre DATA et 3,3 V est **obligatoire**. Les capteurs vendus montés sur une petite carte, avec 3 broches, l'ont déjà : il n'y a alors rien à ajouter.
- Le modèle (DHT11 ou DHT22) est détecté automatiquement.

---

## Sonde DS18B20

![DS18B20 sur Wemos D1 mini](schemas/ds18b20-esp8266.svg)

![DS18B20 sur ESP32](schemas/ds18b20-esp32.svg)

- La résistance de 4,7 kΩ entre DQ et 3,3 V est **obligatoire**.
- Les couleurs indiquées sont celles des sondes étanches les plus courantes. Vérifiez-les sur la fiche de votre modèle.
- Ce capteur se choisit **à la compilation** : dans `include/pins.h`, remplacez `SENSOR_DHT` par `SENSOR_DS18B20` dans la ligne `#define HOME_SENSOR`, puis recompilez.

---

## Photocellule

![Photocellule sur Wemos D1 mini](schemas/photocellule-esp8266.svg)

![Photocellule sur ESP32](schemas/photocellule-esp32.svg)

- Photorésistance (LDR) entre le 3,3 V et la broche, résistance fixe entre la broche et GND. Prenez 10 kΩ (22 kΩ au maximum).
- Sur ESP32, la broche doit être GPIO 32 ou 33 : seules ces broches permettent la détection automatique et la mesure avec le WiFi actif.
- La photocellule est **détectée automatiquement** au démarrage. Si le démarrage a lieu dans le noir, elle est détectée plus tard, dès qu'il y a de la lumière. Les intensités mini et maxi se règlent dans **Réglages** > **Paramétrage**.

---

## Boutons

![Boutons sur Wemos D1 mini](schemas/boutons-esp8266.svg)

![Boutons sur ESP32](schemas/boutons-esp32.svg)

- Chaque bouton se branche **entre sa broche et GND**, sans résistance : la résistance interne de la carte suffit. Ne reliez jamais un bouton au 3,3 V ni au 5 V.
- **ESP8266** : n'appuyez pas sur les boutons pendant le démarrage. D3 et D4 décident du mode de démarrage, et la carte ne démarrerait pas normalement.
- Activez chaque bouton dans **Réglages** > **Matériel**, puis choisissez les actions du simple, double et triple clic dans **Réglages** > **Paramétrage**.
- Pour vérifier le câblage : la page **Infos** affiche le dernier clic reçu par chaque bouton, et son heure.
