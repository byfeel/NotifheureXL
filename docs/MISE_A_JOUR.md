# Mettre à jour son Notifheure XL vers la version 2.1.1

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/D7U82CPNEE)

Ce guide explique comment passer un Notifheure XL **1.1.x** (ESP8266 / Wemos D1 mini) à la version **2.1.1**, par le WiFi (OTA), **sans perdre sa configuration**, ni ses réglages MQTT et Home Assistant.

Il explique aussi comment faire une **première installation par câble USB**, sur ESP8266 ou sur ESP32.

Durée : environ 15 minutes. Le Notifheure est indisponible 2 à 3 minutes.

---

## Ce qui change en 2.2.1

- **Surveillance réseau** : toutes les heures, le Notifheure vérifie son accès à internet et l'heure (NTP). En cas d'échec, il relance le wifi et la synchro de l'heure, et redémarre au troisième échec d'affilée. Toutes les 5 minutes tant que l'heure n'est pas synchronisée. Après une coupure de courant, l'heure se remet à jour dès que la box revient, au lieu de rester à 00:00.
- **Correction d'humidité** : de -10 à +10 % (au lieu de -4 à +4).
- Pour la mise à jour depuis une 2.2.0 : le firmware suffit, puis l'interface `index.html.gz` par `/Upload` pour obtenir le nouveau réglage d'humidité. Ne pas envoyer le fichier `littlefs` : la configuration serait effacée.

## Ce qui change en 2.2.0

- **Home Assistant : alarme et minuteur** : interrupteur d'alarme, heure et jours de l'alarme, état du minuteur, heure de fin, durée réglable (1 à 120 min), boutons lancer / pause / arrêt. L'arrêt depuis Home Assistant est silencieux.
- **Home Assistant : entité `notify`** créée automatiquement au premier échange : `notify.notifheure_<nom>`. Vous pouvez envoyer un texte brut ou du JSON `{"msg": ..., "opt": ...}` depuis n'importe quel script ou automatisation. Le modèle de script est dans `utility/script HA/notifheure.yaml`.
- **Messages simultanés** : un message reçu pendant l'affichage d'un autre ne remplace plus la fin de celui-ci. Les messages attendent dans une file (6 maximum) et s'affichent l'un après l'autre.
- **Interface 3.3.0** : page minuteur (durée, lancer, pause, arrêt) et bandeau d'avertissement sur l'accueil tant qu'aucun mot de passe n'est défini.
- **Sécurité** : les remises à zéro et le redémarrage ne se font plus que par POST, avec `confirme=` pour les remises à zéro. Elles ne passent plus par MQTT. Voir [MOT_DE_PASSE.md](MOT_DE_PASSE.md).
- **Changement** : le sujet MQTT de configuration (`/config`) n'existe plus. Les réglages du réseau et du MQTT se font dans `/Config` ou par le câble USB.

## Ce qui change en 2.1.1

- **Horloge 12 heures** au choix (page d'accueil, section Affichage) : heure sans zéro (1 à 12), un point en haut à gauche indique l'après-midi (PM), comme sur les réveils américains. L'heure ne se décale pas au passage de 9 à 10. L'historique affiche « 2:48 PM ».
- **Anglais britannique ou américain** au choix dans le menu des langues : dates jour/mois ou mois/jour.
- **WiFi ESP8266 plus fiable au redémarrage** : quand la radio ne capte rien après un redémarrage, le Notifheure redémarre aussitôt au lieu d'ouvrir le portail AP-NotifXL. Le portail ne s'ouvre qu'après 10 démarrages ratés d'affilée.
- **Correction** : une option modifiée juste avant un redémarrage n'était pas enregistrée.

## Ce qui change en 2.1.0

- **Interface en quatre langues** : français, anglais, allemand et espagnol, selon la langue du navigateur ou au choix avec le drapeau.
- **Nouvel onglet Téléchargement** dans les réglages : mettre à jour l'interface ou importer une configuration.
- **Page Infos** : dernier clic de chaque bouton, état de la mémoire, et valeurs mises à jour toutes les 10 secondes.
- **Relais actif à l'état bas** : nouveau choix pour la sortie visuelle. La sortie son « Relais », qui ne fonctionnait pas, est retirée.
- **Corrections** : boutons sur ESP32, mises à jour par WiFi de l'ESP32 qui échouaient souvent vers 60-70 %.
- **Plus de mémoire libre** sur ESP8266 (4 Ko).
- **Nouveau guide de câblage**, avec un schéma par accessoire : [CABLAGE.md](CABLAGE.md).

## Ce qui change en 2.0.0

- **Nouvelle interface web V3**, 20 fois plus légère : elle s'affiche en une seconde, même avec un WiFi faible, et ne charge plus rien depuis Internet. Elle a un thème clair ou sombre automatique et s'adapte aux téléphones.
  - Elle remplace l'ancienne interface (V2), qui est supprimée.
- **Le type de matrice se choisit dans l'interface** (page *Matériel*) : plus besoin de recompiler si l'affichage est inversé.
- **Compatible ESP32**, en plus de l'ESP8266.
- **Sécurité** :
  - les fichiers de configuration ne sont plus lisibles depuis le navigateur ;
  - le mot de passe MQTT n'est plus affiché ;
  - un **mot de passe** peut protéger les réglages, l'envoi de fichiers et les mises à jour par WiFi (facultatif).
- **Luminosité automatique réglable** : intensité mini, maxi et niveau de pleine lumière (page *Réglages*).
- **Home Assistant** : les entités passent « indisponible » quand le Notifheure est éteint. Elles gardent les mêmes identifiants : rien à refaire dans Home Assistant.
- **Corrections** :
  - jours de l'alarme décalés d'un jour ;
  - port MQTT jamais enregistré ;
  - heure d'été et d'hiver automatique ;
  - nombreux correctifs de stabilité.

---

## Avant de commencer

### Ce qu'il vous faut

| | |
|---|---|
| Un ordinateur | sur le **même réseau WiFi** que le Notifheure |
| Python 3 | <https://www.python.org/downloads/> (sous Windows, cochez « Add Python to PATH ») |
| Le script `espota.py` | <https://raw.githubusercontent.com/esp8266/Arduino/master/tools/espota.py>. Clic droit, puis « Enregistrer sous ». Si vous avez l'IDE Arduino avec le support ESP8266, il est déjà sur votre ordinateur. |
| Les fichiers de la version | sur la page **Releases** du dépôt (voir tableau ci-dessous) |

Fichiers à télécharger :

| Fichier | Pour |
|---|---|
| `notifheureXL-2.1.1-esp8266-firmware.bin` | ESP8266 : le programme |
| `notifheureXL-2.1.1-esp8266-littlefs.bin` | ESP8266 : l'interface web |
| `notifheureXL-2.1.1-esp32-factory.bin` | ESP32 : première installation par USB (tout en un) |
| `notifheureXL-2.1.1-esp32-firmware.bin` / `-esp32-littlefs.bin` | ESP32 : mises à jour suivantes par OTA |
| `SHA256SUMS.txt` | pour vérifier que les fichiers ne sont pas abîmés (facultatif) |

Placez `espota.py` et les fichiers `.bin` **dans un même dossier**, par exemple `Notifheure`.

### Vérifier sa version et noter l'adresse IP

1. Ouvrez l'interface du Notifheure dans un navigateur.
2. Allez dans **Informations**.
3. Notez :
   - la **version du firmware**. Ce guide a été testé depuis la version **1.1.2**, et convient aux versions **1.1.x**.
     - **1.0.x** : la même procédure devrait fonctionner. Si le nom, les zones ou le fuseau horaire sont perdus, ressaisissez-les dans **Réglages** (⚙️), onglet **Matériel**.
     - **0.x** (système de fichiers SPIFFS) : faites une [installation par USB](#installation-par-usb) ;
   - l'**adresse IP**, par exemple `192.168.1.50`. Dans la suite, remplacez `192.168.1.50` par la vôtre.

---

## Étape 1 : sauvegarder la configuration (indispensable)

L'envoi de la nouvelle interface (étape 3) **efface la configuration** : MQTT, URLs, messages, etc. Il faut donc la sauvegarder avant.

1. Dans le navigateur, ouvrez : `http://192.168.1.50/config/config.json`
2. Une page de texte s'affiche, commençant par `{"HARDWARE":"NotifheureXL",...`
3. Enregistrez-la sous le nom **`config.json`**, dans votre dossier `Notifheure` :
   - Chrome / Edge : clic droit, puis « Enregistrer sous… » ;
   - Firefox : bouton « Enregistrer ».
4. Ouvrez le fichier enregistré avec un éditeur de texte et vérifiez qu'il contient bien vos réglages, par exemple `"SRVBROKER"` avec l'adresse de votre serveur MQTT.

> ⚠️ Ce fichier contient votre **mot de passe MQTT** en clair : ne le partagez pas.
>
> Après la mise à jour, cette adresse n'est plus accessible, pour des raisons de sécurité. C'est pourquoi la sauvegarde doit se faire **maintenant**.

Le nom du Notifheure, le fuseau horaire, les zones et le matériel sont gardés automatiquement, car ils ne sont pas dans ce fichier. Le WiFi aussi.

L'historique des notifications, lui, sera perdu.

---

## Étape 2 : envoyer le programme (firmware)

Ouvrez un terminal **dans le dossier `Notifheure`** :

- **Windows** : dans l'explorateur, ouvrez le dossier, tapez `cmd` dans la barre d'adresse, puis Entrée ;
- **macOS** : clic droit sur le dossier, puis « Nouveau terminal au dossier » ;
- **Linux** : clic droit, puis « Ouvrir dans un terminal ».

Tapez (sous macOS / Linux, remplacez `python` par `python3`) :

```
python espota.py -i 192.168.1.50 -p 8266 -r -f notifheureXL-2.1.1-esp8266-firmware.bin
```

- Une barre de progression s'affiche et la matrice indique **OTA**.
- À la fin (`Success`), le Notifheure redémarre tout seul.
- **Attendez 30 secondes** avant l'étape suivante.

> **L'afficheur est éteint, ou reste bloqué sur « Reboot ... » ?** Si votre Notifheure date d'avant la version 1, c'est normal : la mise à jour est bien faite, mais l'afficheur est branché sur une autre broche. Vérifiez que l'interface web répond dans le navigateur et continuez le guide. Le réglage se fait à l'[étape 5](#étape-5--vérifier).

Si la commande échoue, voir [En cas de problème](#en-cas-de-problème).

---

## Étape 3 : envoyer la nouvelle interface

Même chose, avec l'option `-s` (système de fichiers) et l'autre fichier :

```
python espota.py -i 192.168.1.50 -p 8266 -r -s -f notifheureXL-2.1.1-esp8266-littlefs.bin
```

Attendez la fin et le redémarrage (30 secondes).

À ce stade, le Notifheure fonctionne, mais avec la **configuration par défaut**. C'est normal.

---

## Étape 4 : restaurer la configuration

1. Ouvrez `http://192.168.1.50/Upload`
2. Cliquez sur « Choisir un fichier » et sélectionnez le **`config.json`** sauvegardé à l'étape 1.
3. Cliquez sur **Envoyer**.
4. Le Notifheure redémarre. Attendez 30 secondes.

La page *Réglages* de la nouvelle interface donne aussi accès à cet import (bouton **Importer…**).

---

## Étape 5 : vérifier

Ouvrez `http://192.168.1.50/` : la nouvelle interface s'affiche.

- **Infos** : la version du firmware est **2.1.1** et la version de l'interface **3.2.1**.
- **Réglages** (⚙️), onglet **Paramétrage** : vos réglages MQTT, URLs et messages sont revenus.
- **Accueil** : la ligne *MQTT* indique le nom de votre serveur avec un point vert.
- **Home Assistant** : les entités du Notifheure sont de nouveau disponibles, avec les mêmes identifiants (`entity_id`). Vos automatisations et tableaux de bord continuent de fonctionner.

**L'afficheur est éteint ou bloqué sur « Reboot ... », mais l'interface web fonctionne ?**

Votre Notifheure a l'ancien câblage (avant la version 1) : le signal CS des matrices est sur la broche D6 au lieu de D8.
1. allez dans **Réglages** (⚙️), onglet **Matériel**, puis *Câblage de l'afficheur* ;
2. choisissez **Ancien Notifheure avant la V1 ( CS sur D6 )** ;
3. cliquez sur **Enregistrer et redémarrer**.

Le réglage est gardé pour les mises à jour suivantes. Il n'existe que sur ESP8266.

**L'affichage est en miroir, inversé ou dans le désordre ?**

La version 2.0.0 utilise par défaut le type de matrice **FC16**, le plus courant. Si le vôtre est différent :
1. allez dans **Réglages** (⚙️), onglet **Matériel**, puis *Matrices LED*, puis *Type de module* ;
2. essayez **ICStation**, **Generic** ou **Parola** ;
3. cliquez sur **Enregistrer et redémarrer**.

Si **tout** l'afficheur est à l'envers (tête en bas), c'est le sens de montage des modules : l'entrée DIN doit être à droite, vu de face.

Pour les mises à jour suivantes, vous pourrez sauvegarder la configuration depuis **Réglages** (⚙️), onglet **Paramétrage**, avec **Exporter la configuration**. Cet export ne contient pas le mot de passe MQTT : il faudra le ressaisir après un import.

---

## Cartes compatibles et branchements

Le même programme fonctionne sur deux familles de cartes. Les cartes « de référence » sont celles des Notifheure de test. Les autres sont compatibles d'après leur brochage, mais n'ont pas été essayées.

### ESP8266

Il faut une carte avec **4 Mo** de mémoire flash.

| Carte | Compatible | Remarque |
|---|---|---|
| Wemos / Lolin **D1 mini** (v2, v3, v4) | **Oui** | carte de référence |
| **NodeMCU** v2 / v3 (ESP-12E / ESP-12F) | Oui | mêmes repères D0 à D8 que le D1 mini |
| Wemos **D1 R2** (format Arduino Uno) | Oui | ses repères D0 à D8 sont différents : branchez d'après les numéros GPIO du tableau ci-dessous |
| D1 mini Lite, ESP-01, ESP-01S | **Non** | 1 Mo de mémoire seulement, et pas assez de broches sur l'ESP-01 |

### ESP32

Seul l'**ESP32 « classique »** est pris en charge (modules ESP32-WROOM-32, puce ESP32-D0WD).

| Carte | Compatible | Remarque |
|---|---|---|
| **DevKit 38 broches** (ESP32-DevKitC, WROOM-32) | **Oui** | |
| **DevKit 30 broches** (DOIT DevKit V1) | **Oui** | GPIO 16 et 17 sont marquées RX2 et TX2 |
| **ESP32 D1 mini** / MiniKit (WROOM-32) | Oui | |
| Carte avec un module **WROVER** | Oui, **sans le son** | GPIO 16 et 17 servent à la mémoire PSRAM : ni le buzzer ni le DFPlayer ne fonctionnent |
| ESP32-**C3**, **S2**, **S3**, **C6** (dont les « C3 mini » et « S2 mini ») | **Non** | autre puce : le programme ne démarre pas, et la plupart des broches utilisées n'existent pas |

Le nom du module est gravé sur son capot métallique. La page **Infos** du Notifheure indique aussi la puce, à la ligne *Plateforme*.

### Branchements

| Fonction | ESP8266 (D1 mini, NodeMCU) | ESP32 |
|---|---|---|
| Matrices : **CLK** | D5 (GPIO 14) | GPIO 18 |
| Matrices : **DIN** | D7 (GPIO 13) | GPIO 23 |
| Matrices : **CS** | D8 (GPIO 15) | GPIO 5 |
| LED ou anneau de LED | D1 (GPIO 5) | GPIO 25 |
| Buzzer, ou fil **TX** du DFPlayer | D2 (GPIO 4) | GPIO 16 |
| Fil **RX** du DFPlayer | D6 (GPIO 12) | GPIO 17 |
| Capteur DHT11 / DHT22 / DS18B20 | D0 (GPIO 16) | GPIO 4 |
| Photocellule | A0 | GPIO 33 |
| Bouton 1 (entre la broche et GND) | D4 (GPIO 2) | GPIO 32 |
| Bouton 2 (entre la broche et GND) | D3 (GPIO 0) | GPIO 27 |

- Seules les matrices sont obligatoires. Les options se choisissent ensuite dans **Réglages** > **Matériel**.
- **Ancien Notifheure** (fabriqué avant la version 1) : CS et RX du DFPlayer sont inversés (CS sur D6, RX sur D8). Dans **Réglages** > **Matériel** > *Câblage de l'afficheur*, choisissez *Ancien Notifheure avant la V1*.
- **ESP8266** : n'appuyez pas sur les boutons pendant le démarrage. D3 et D4 décident du mode de démarrage, et la carte ne démarrerait pas normalement.
- Pour changer une broche ou retirer une option du programme, voir `include/pins.h`, puis recompilez.
- **Schémas de câblage de chaque accessoire**, pour ESP8266 et ESP32 : [docs/CABLAGE.md](CABLAGE.md).

---

## Installation par USB

À utiliser pour :
- un Notifheure neuf ;
- un ESP32 ;
- une version trop ancienne ;
- un Notifheure qui ne répond plus après une mise à jour.

1. Installez l'outil de flash : `python -m pip install esptool`
2. Branchez la carte en USB et trouvez son port :
   - Windows : `COM3`, `COM4`… (voir le Gestionnaire de périphériques) ;
   - macOS : `/dev/cu.usbserial-…` ou `/dev/cu.wchusbserial…` ;
   - Linux : `/dev/ttyUSB0`.

**ESP8266 (Wemos D1 mini, 4 Mo)** :

```
python -m esptool --port COM3 write_flash 0x0 notifheureXL-2.1.1-esp8266-firmware.bin 0x300000 notifheureXL-2.1.1-esp8266-littlefs.bin
```

**ESP32 (ESP32-WROOM-32 / DevKit, 4 Mo)** :

```
python -m esptool --chip esp32 --port COM3 write_flash 0x0 notifheureXL-2.1.1-esp32-factory.bin
```

Sans rien installer, depuis Chrome ou Edge, vous pouvez aussi utiliser <https://espressif.github.io/esptool-js/> :
1. cliquez sur *Connect* ;
2. ajoutez le fichier `factory.bin` à l'adresse `0x0` ;
3. cliquez sur *Program*.

Si la carte ne se connecte pas, maintenez le bouton **BOOT** au moment du branchement.

**Après une installation neuve :**

1. Le Notifheure crée un réseau WiFi **`AP-NotifXL`**. Connectez-vous-y avec un téléphone.
2. Une page de configuration s'ouvre. Sinon, allez sur `http://192.168.4.1`.
3. Choisissez votre WiFi, entrez son mot de passe et enregistrez. Le Notifheure redémarre et rejoint votre réseau.
4. Retrouvez son adresse IP dans votre box, ou essayez `http://newnotifxl.local`. Cette adresse devient `<nom>notifxl.local` une fois le Notifheure nommé.
5. La page **Matériel** s'ouvre pour la configuration initiale : nom, fuseau horaire, nombre de matrices, type de module, options.

Les branchements diffèrent selon la carte : voir [Cartes compatibles et branchements](#cartes-compatibles-et-branchements).

---

## Mises à jour suivantes sur ESP32

Même procédure qu'aux étapes 2 et 3, avec le **port 3232** et les fichiers ESP32 :

```
python espota.py -i 192.168.1.50 -p 3232 -r -f notifheureXL-2.1.1-esp32-firmware.bin
python espota.py -i 192.168.1.50 -p 3232 -r -s -f notifheureXL-2.1.1-esp32-littlefs.bin
```

---

## Protéger son Notifheure par un mot de passe (facultatif)

Sans mot de passe, tous les appareils de votre réseau peuvent modifier les réglages du Notifheure.

1. Cliquez sur la roue crantée ⚙️ du menu (**Réglages**), onglet **Paramétrage**, puis *Sécurité*.
2. Saisissez deux fois un mot de passe de 4 à 20 caractères, sans espace ni accent.
3. Cliquez sur **Définir le mot de passe**. Le Notifheure redémarre.

Ensuite :
- le navigateur demande un nom d'utilisateur (**`admin`**) et ce mot de passe pour ouvrir les **Réglages** (⚙️) ou pour envoyer un fichier ;
- le bouton **Se déconnecter**, en bas des réglages, fait oublier le mot de passe à l'onglet du navigateur ;
- pour une mise à jour par WiFi, ajoutez l'option `-a` : `python espota.py -i 192.168.1.50 -p 8266 -a MOTDEPASSE -r -f ...` ;
- les notifications et les options d'affichage envoyées par votre box domotique fonctionnent toujours **sans** mot de passe ;
- MQTT et Home Assistant ne sont pas concernés : rien à changer de ce côté ;
- si votre box domotique appelle `/Config`, ajoutez-lui ces identifiants.

Pour changer ou supprimer le mot de passe, revenez dans *Sécurité*. Le Notifheure redémarre à chaque fois.

« Se déconnecter » n'agit pas sur la page `/Upload` : le navigateur garde en général ce mot de passe jusqu'à sa fermeture.

Le mot de passe est gardé lors des mises à jour. Il n'est pas chiffré sur le réseau (HTTP) : n'utilisez pas un mot de passe qui sert ailleurs, et n'ouvrez pas le Notifheure sur Internet.

**Mot de passe oublié ?** Branchez le Notifheure en USB et effacez sa configuration matérielle :
- ESP8266 : `python -m esptool --port COM3 erase_region 0x3FB000 0x1000`
- ESP32 : `python -m esptool --chip esp32 --port COM3 erase_region 0x9000 0x5000` (efface aussi le WiFi)

Le nom, les zones, le type de matrice et le câblage de l'afficheur seront à ressaisir dans **Réglages** (⚙️), onglet **Matériel**.

---

## Savoir si une nouvelle version est disponible

À partir de la version **3.1.0** de l'interface, la page **Infos** indique « À jour » ou « Version ... disponible », avec un lien vers la page de téléchargement. Un point orange apparaît aussi sur la roue crantée ⚙️. L'installation reste manuelle.

C'est votre navigateur qui interroge GitHub, au plus une fois par jour. Sans accès à Internet, le Notifheure fonctionne normalement. Pour ne rien envoyer à GitHub, décochez **Vérifier les nouvelles versions** dans la page **Infos** : ce choix est gardé dans le navigateur utilisé.

---

## Mettre à jour l'interface web seule

À partir de la version 2.0.0, l'interface peut être mise à jour **sans effacer la configuration** et sans redémarrage :
1. ouvrez **Réglages** (⚙️), onglet **Téléchargement** ( interface 3.2.0 et suivantes ), ou la page `http://192.168.1.50/Upload` ;
2. envoyez le fichier `index.html.gz` (joint à la version, ou dossier `data/` du dépôt), sans le décompresser ;
3. rafraîchissez la page du Notifheure si l'ancienne s'affiche encore ;
4. envoyez aussi `upload.html` pour mettre à jour la page `/Upload` (facultatif).

Si un mot de passe est défini, il est demandé (utilisateur `admin`).

> Safari décompresse parfois les fichiers `.gz` téléchargés : le fichier obtenu s'appelle alors `index.html` et l'onglet Téléchargement le refuse. Dans ce cas, décochez *Ouvrir automatiquement les fichiers « fiables »* dans les réglages de Safari, puis téléchargez-le à nouveau.

---

## Changer la langue de l'interface

L'interface s'affiche en français, en anglais, en allemand ou en espagnol, selon la langue du navigateur. Les autres langues affichent l'anglais. Pour choisir vous-même, cliquez sur le **drapeau** à côté de la roue crantée ⚙️ : le choix est gardé dans le navigateur utilisé.

Les textes affichés sur les matrices ne changent pas. Pour ajouter une langue : [web/langues/LISEZMOI.md](../web/langues/LISEZMOI.md).

---

## En cas de problème

**L'afficheur est éteint ou bloqué sur « Reboot ... »**
- Ouvrez l'interface web. Si elle répond, la mise à jour est bien faite : changez le *Câblage de l'afficheur* dans **Réglages** (⚙️), onglet **Matériel** (voir [étape 5](#étape-5--vérifier)).
- Si elle ne répond pas, suivez « Le Notifheure ne répond plus » ci-dessous.

**`No response from device` / `Listen Failed` (étapes 2 ou 3)**
- L'ordinateur et le Notifheure doivent être sur le **même réseau** : pas de WiFi invité, pas de VPN actif.
- Le **pare-feu** de l'ordinateur doit autoriser Python. Pendant l'envoi, le Notifheure se reconnecte à l'ordinateur. Sous Windows, acceptez la demande d'autorisation du pare-feu, ou désactivez-le le temps de la mise à jour.
- Débranchez et rebranchez le Notifheure, puis recommencez.

**Le Notifheure ne répond plus après l'étape 2**
- Attendez une minute, puis débranchez et rebranchez-le.
- S'il n'apparaît toujours pas sur le réseau, faites une [installation par USB](#installation-par-usb). Votre `config.json` sauvegardé reste utilisable (étape 4).

**`Authentication Failed` pendant l'envoi par `espota.py`**
- Le Notifheure est protégé par un mot de passe : ajoutez `-a MOTDEPASSE` à la commande.

**L'afficheur est trop sombre avec la luminosité automatique**
- Quand la pièce est bien éclairée, allez dans **Réglages** (⚙️), onglet **Paramétrage**, puis *Luminosité automatique*. Cliquez sur **Utiliser la lumière actuelle**, puis enregistrez.

**L'afficheur est trop lumineux avec la luminosité automatique**
- La version 2.0.0 éclaire davantage qu'avant à lumière égale. Au même endroit, baissez l'*Intensité en pleine lumière*, puis enregistrez.

**Le capteur de température ou la photocellule est indiqué « Absent »**
- Le Notifheure ne l'a pas détecté. C'est normal si vous n'en avez pas installé.
- S'il est installé, vérifiez son branchement, puis redémarrez le Notifheure.

**La page `/Upload` refuse le fichier**
- Le fichier doit s'appeler `config.json` (extension `.json`), et non `config.json.txt`.
- Sous Windows, activez l'affichage des extensions pour le vérifier.

**MQTT ne se connecte pas après la restauration**
- Dans **Réglages** (⚙️), onglet **Paramétrage**, puis **MQTT**, ressaisissez le mot de passe et enregistrez.

**Home Assistant affiche une entité qui n'existe pas (LED, capteur...)**
- À partir de la version 2.0.2, la LED et les boutons retirés dans l'onglet **Matériel** disparaissent automatiquement de Home Assistant.
- Pour un capteur de température ou une photocellule que vous avez retiré, cliquez sur **Forcer la synchro HA** dans la page **Infos**. Faites-le avec la pièce éclairée, sinon une photocellule présente peut ne pas être détectée.

**Les noms des entités ont changé dans Home Assistant**
- C'est normal en 2.0.2 : « NotifHeure_salon notif_salon_sec » devient « NotifHeure_salon Secondes ». Les identifiants ne changent pas.
- L'entité *uptime* s'appelle maintenant **Dernier démarrage** et contient une date, au lieu d'un texte comme `1d 2h 3m 4s`. Adaptez vos automatisations si elles lisaient ce texte.

**L'heure est fausse**
- Dans **Réglages** (⚙️), onglet **Matériel**, puis **Horloge**, vérifiez le fuseau horaire, par exemple `Europe/Paris`. Le bouton « Utiliser le fuseau du navigateur » le remplit automatiquement.

---

## Pour le mainteneur : organisation du code

| Fichier | Contenu |
|---|---|
| `src/NotifheureXL.ino` | réglages, variables communes, `setup()` et `loop()` |
| `src/config.ino` | EEPROM, `config.json`, historique, réglages |
| `src/affichage.ino` | horloge, notifications, minuteur, luminosité |
| `src/sorties.ino` | LED, NeoPixel, son, boutons, alarme, capteur de température |
| `src/web.ino` | pages, `/Config`, `/Options`, `/Notification`, `/Upload`, mot de passe |
| `src/reseau.ino` | WiFi, OTA, mDNS, requêtes vers la box, heure, journal de démarrage |
| `src/mqtt.ino` | MQTT et Home Assistant |
| `include/pins.h` | brochage et options matérielles |

Les fichiers `.ino` sont réunis en un seul programme à la compilation, `NotifheureXL.ino` en premier. Les variables communes et les fonctions à valeurs par défaut se déclarent donc dans `NotifheureXL.ino`.

## Pour le mainteneur : produire les fichiers de la version

### Publier une version ( automatique )

1. Mettez le numéro dans `_VERSION` ( `src/NotifheureXL.ino` ), et dans `UI_VERSION` ( `web/index.html` ) si l'interface a changé.
2. Écrivez le texte de la release dans `docs/releases/<version>.md`.
3. Fusionnez dans `master`, puis posez et poussez le tag :

   ```
   git tag -a 2.1.1 -m "Version 2.1.1"
   git push origin 2.1.1
   ```

GitHub Actions ( `.github/workflows/release.yml` ) compile alors les deux cartes et publie la release avec ses fichiers, en 5 minutes environ. Chaque push sur `master` est aussi compilé, sans rien publier : une erreur de compilation apparaît dans l'onglet **Actions**. Si le tag ne correspond pas à `_VERSION`, ou si le texte manque, rien n'est publié : l'onglet **Actions** du dépôt indique pourquoi.

### Produire les fichiers sur son ordinateur

Depuis la racine du projet (PlatformIO installé) :

```
tools/build_release.sh
```

- Les fichiers sont créés dans `release/<version>/`. Le dossier `release/` n'est pas suivi par git.
- La version vient de `_VERSION` dans `src/NotifheureXL.ino`.
- L'interface `data/index.html.gz` est régénérée à partir de `web/index.html` et des langues de `web/langues/` ( `python3 tools/build_web.py` ).
