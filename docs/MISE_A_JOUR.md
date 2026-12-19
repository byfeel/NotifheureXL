# Mettre à jour son Notifheure XL vers la version 2.0.0

Ce guide explique comment passer un Notifheure XL **1.1.x** (ESP8266 / Wemos D1 mini) à la version **2.0.0**, par le WiFi (OTA), **sans perdre sa configuration**, ni ses réglages MQTT et Home Assistant.

Il explique aussi comment faire une **première installation par câble USB**, sur ESP8266 ou sur ESP32.

Durée : environ 15 minutes. Le Notifheure est indisponible 2 à 3 minutes.

---

## Ce qui change en 2.0.0

- **Nouvelle interface web V3**, 20 fois plus légère : elle s'affiche en une seconde, même avec un WiFi faible, et ne charge plus rien depuis Internet. Elle a un thème clair ou sombre automatique et s'adapte aux téléphones.
  - L'ancienne interface (V2) reste disponible à l'adresse `http://<ip>/classic.html`.
- **Le type de matrice se choisit dans l'interface** (page *Matériel*) : plus besoin de recompiler si l'affichage est inversé.
- **Compatible ESP32**, en plus de l'ESP8266.
- **Sécurité** :
  - les fichiers de configuration ne sont plus lisibles depuis le navigateur ;
  - le mot de passe MQTT n'est plus affiché.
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
| `notifheureXL-2.0.0-esp8266-firmware.bin` | ESP8266 : le programme |
| `notifheureXL-2.0.0-esp8266-littlefs.bin` | ESP8266 : l'interface web |
| `notifheureXL-2.0.0-esp32-factory.bin` | ESP32 : première installation par USB (tout en un) |
| `notifheureXL-2.0.0-esp32-firmware.bin` / `-esp32-littlefs.bin` | ESP32 : mises à jour suivantes par OTA |
| `SHA256SUMS.txt` | pour vérifier que les fichiers ne sont pas abîmés (facultatif) |

Placez `espota.py` et les fichiers `.bin` **dans un même dossier**, par exemple `Notifheure`.

### Vérifier sa version et noter l'adresse IP

1. Ouvrez l'interface du Notifheure dans un navigateur.
2. Allez dans **Informations**.
3. Notez :
   - la **version du firmware**. Ce guide a été testé depuis la version **1.1.2**, et convient aux versions **1.1.x**.
     - **1.0.x** : la même procédure devrait fonctionner. Si le nom, les zones ou le fuseau horaire sont perdus, ressaisissez-les dans la page **Matériel**.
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
python espota.py -i 192.168.1.50 -p 8266 -r -f notifheureXL-2.0.0-esp8266-firmware.bin
```

- Une barre de progression s'affiche et la matrice indique **OTA**.
- À la fin (`Success`), le Notifheure redémarre tout seul.
- **Attendez 30 secondes** avant l'étape suivante.

Si la commande échoue, voir [En cas de problème](#en-cas-de-problème).

---

## Étape 3 : envoyer la nouvelle interface

Même chose, avec l'option `-s` (système de fichiers) et l'autre fichier :

```
python espota.py -i 192.168.1.50 -p 8266 -r -s -f notifheureXL-2.0.0-esp8266-littlefs.bin
```

Attendez la fin et le redémarrage (30 secondes).

À ce stade, le Notifheure fonctionne, mais avec la **configuration par défaut**. C'est normal.

---

## Étape 4 : restaurer la configuration

1. Ouvrez `http://192.168.1.50/Upload`
2. Identifiez-vous : utilisateur **`admin`**, mot de passe **`notif`**.
3. Cliquez sur « Choisir un fichier » et sélectionnez le **`config.json`** sauvegardé à l'étape 1.
4. Cliquez sur **Upload**.
5. Le Notifheure redémarre. Attendez 30 secondes.

La page *Réglages* de la nouvelle interface donne aussi accès à cet import (bouton **Importer…**).

---

## Étape 5 : vérifier

Ouvrez `http://192.168.1.50/` : la nouvelle interface s'affiche.

- **Infos** : la version du firmware est **2.0.0** et la version de l'interface **3.0.0**.
- **Réglages** : vos réglages MQTT, URLs et messages sont revenus.
- **Accueil** : la ligne *MQTT* indique le nom de votre serveur avec un point vert.
- **Home Assistant** : les entités du Notifheure sont de nouveau disponibles, avec les mêmes noms. Aucune configuration n'est à refaire.

**L'affichage est en miroir, inversé ou dans le désordre ?**

La version 2.0.0 utilise par défaut le type de matrice **FC16**, le plus courant. Si le vôtre est différent :
1. allez dans **Matériel**, puis *Matrices LED*, puis *Type de module* ;
2. essayez **ICStation**, **Generic** ou **Parola** ;
3. cliquez sur **Enregistrer et redémarrer**.

Si **tout** l'afficheur est à l'envers (tête en bas), c'est le sens de montage des modules : l'entrée DIN doit être à droite, vu de face.

Pour les mises à jour suivantes, vous pourrez sauvegarder la configuration depuis **Réglages**, avec **Exporter la configuration**. Cet export ne contient pas le mot de passe MQTT : il faudra le ressaisir après un import.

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
python -m esptool --port COM3 write_flash 0x0 notifheureXL-2.0.0-esp8266-firmware.bin 0x300000 notifheureXL-2.0.0-esp8266-littlefs.bin
```

**ESP32 (ESP32-WROOM-32 / DevKit, 4 Mo)** :

```
python -m esptool --chip esp32 --port COM3 write_flash 0x0 notifheureXL-2.0.0-esp32-factory.bin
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

Les branchements diffèrent selon la carte : voir le fichier `include/pins.h` du dépôt. Sur ESP32, les matrices se branchent sur :

| Signal | Broche ESP32 |
|---|---|
| CLK | GPIO 18 |
| DIN | GPIO 23 |
| CS | GPIO 5 |

---

## Mises à jour suivantes sur ESP32

Même procédure qu'aux étapes 2 et 3, avec le **port 3232** et les fichiers ESP32 :

```
python espota.py -i 192.168.1.50 -p 3232 -r -f notifheureXL-2.0.0-esp32-firmware.bin
python espota.py -i 192.168.1.50 -p 3232 -r -s -f notifheureXL-2.0.0-esp32-littlefs.bin
```

---

## En cas de problème

**`No response from device` / `Listen Failed` (étapes 2 ou 3)**
- L'ordinateur et le Notifheure doivent être sur le **même réseau** : pas de WiFi invité, pas de VPN actif.
- Le **pare-feu** de l'ordinateur doit autoriser Python. Pendant l'envoi, le Notifheure se reconnecte à l'ordinateur. Sous Windows, acceptez la demande d'autorisation du pare-feu, ou désactivez-le le temps de la mise à jour.
- Débranchez et rebranchez le Notifheure, puis recommencez.

**Le Notifheure ne répond plus après l'étape 2**
- Attendez une minute, puis débranchez et rebranchez-le.
- S'il n'apparaît toujours pas sur le réseau, faites une [installation par USB](#installation-par-usb). Votre `config.json` sauvegardé reste utilisable (étape 4).

**La page `/Upload` refuse le fichier**
- Le fichier doit s'appeler `config.json` (extension `.json`), et non `config.json.txt`.
- Sous Windows, activez l'affichage des extensions pour le vérifier.

**MQTT ne se connecte pas après la restauration**
- Dans **Réglages**, puis **MQTT**, ressaisissez le mot de passe et enregistrez.

**L'heure est fausse**
- Dans **Matériel**, puis **Horloge**, vérifiez le fuseau horaire, par exemple `Europe/Paris`. Le bouton « Utiliser le fuseau du navigateur » le remplit automatiquement.

---

## Pour le mainteneur : produire les fichiers de la version

Depuis la racine du projet (PlatformIO installé) :

```
tools/build_release.sh
```

- Les fichiers sont créés dans `release/<version>/` : à joindre à une *Release* GitHub. Le dossier `release/` n'est pas suivi par git.
- La version vient de `_VERSION` dans `src/NotifheureXL.ino`.
- L'interface `data/index.html.gz` est régénérée à partir de `web/index.html`.
