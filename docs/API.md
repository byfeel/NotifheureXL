# Piloter le Notifheure XL : API HTTP et MQTT

Ce document liste les commandes pour envoyer une notification, changer l'affichage ou régler le Notifheure depuis une box domotique, un script ou Home Assistant. Il correspond à la version **2.1.0**.

Dans les exemples, remplacez `192.168.1.50` par l'adresse de votre Notifheure (page **Infos**).

- [Vue d'ensemble](#vue-densemble)
- [Envoyer une notification](#envoyer-une-notification--notification) : `/Notification`
- [Changer l'affichage, le minuteur, l'alarme](#changer-laffichage-le-minuteur-lalarme--options) : `/Options`
- [Lire l'état](#lire-létat--getinfo) : `/getInfo`
- [Modifier les réglages](#modifier-les-réglages--config) : `/Config`
- [Envoyer un fichier](#envoyer-un-fichier--upload) : `/Upload`
- [MQTT](#mqtt)
- [Home Assistant](#home-assistant)
- [Requêtes envoyées par le Notifheure](#requêtes-envoyées-par-le-notifheure)
- [Listes de valeurs](#listes-de-valeurs)

---

## Vue d'ensemble

| Adresse | Rôle | Mot de passe |
|---|---|---|
| `/Notification` | afficher un message | non |
| `/Options` | affichage, minuteur, alarme | non |
| `/getInfo` | lire l'état et les réglages | non |
| `/Config` | modifier les réglages, redémarrer | oui, s'il est défini |
| `/Upload` | envoyer un fichier | oui, s'il est défini |

Règles communes :
- **Requête** : GET avec les paramètres dans l'adresse, ou POST au format formulaire (`application/x-www-form-urlencoded`). Le JSON n'est accepté que par MQTT.
- **Adresses** : respectez les majuscules (`/Config`, pas `/config`). Le nom des paramètres, lui, accepte majuscules et minuscules.
- **Caractères spéciaux** : encodez les espaces, les accents et `&`. Avec `curl`, utilisez `--data-urlencode`.
- **Oui / non** : `true`, `1` ou `on` ; `false`, `0` ou `off`.
- **Nombres** : une valeur hors limites est ramenée à la limite la plus proche.
- **Réponse** : le code HTTP est 200 même si un paramètre est inconnu. Lisez le texte de la réponse.

Le mot de passe se donne avec l'utilisateur `admin` (authentification « Basic ») :

```
curl -u admin:MOTDEPASSE "http://192.168.1.50/Config?speed=40"
```

Sans mot de passe correct, la réponse est `401`.

Mot de passe oublié : [docs/MOT_DE_PASSE.md](MOT_DE_PASSE.md) explique la réinitialisation par le câble USB.

---

## Envoyer une notification : `/Notification`

```
curl -G "http://192.168.1.50/Notification" --data-urlencode "msg=Le café est prêt"
```

Réponse : `Message : Le café est prêt`. Si `msg` est absent ou vide : `Message : Erreur-NoMsg`.

### Message et affichage

| Paramètre | Valeurs | Effet |
|---|---|---|
| `msg` | texte, 159 octets au plus (un accent en compte 2) ; au-delà, le Notifheure coupe à la limite sans couper un caractère | le message, **obligatoire** |
| `nzo` | numéro de zone | zone d'affichage, par défaut la zone message. Les numéros sont dans la page **Infos** |
| `type` | `0` à `7`, ou un nom | voir ci-dessous |
| `pause` | 0 à 180 | durée d'affichage, en secondes |
| `speed` | 10 à 100 | délai entre deux images : **plus c'est petit, plus c'est rapide** |
| `cycle` | 0 à 1000 | nombre de répétitions, 1 par défaut |
| `lum` ou `intnotif` | 0 à 15 | luminosité pendant la notification |
| `important` | sans valeur | classe le message « Important » dans l'historique |
| `plugin` | sans valeur | classe le message « Jeedom / HTTP » dans l'historique, pour un message de type 0 |

| `type` | Nom | Affichage |
|---|---|---|
| `0` | | défilement (par défaut) |
| `1` | `INFO` | message centré, affiché au moins 1 seconde |
| `2` | `FIX` | message fixe |
| `3` | `PAC` | animation Pacman |
| `4` | `ARROW` | animation flèche |
| `5` | `ROLL` | animation roll |
| `6` | | effet choisi avec `fi`, `fo` ou `fio` |
| `7` | | animation choisie avec `anim` |

Les noms s'écrivent en majuscules. Si le texte ne tient pas dans la zone, il défile quel que soit le type, sauf si *Défilement automatique* est désactivé dans les réglages.

### Effets et animations

| Paramètre | Valeurs | Effet |
|---|---|---|
| `fx` | 0 à 28 | même effet à l'entrée et à la sortie, et passe en type 6 |
| `fi`, `fo` | 0 à 28 | effet d'entrée, effet de sortie (ajoutez `type=6`) |
| `fio` | 0 à 28 | les deux à la fois (ajoutez `type=6`) |
| `anim` | 0 à 15 | animation, et passe en type 7 |

Les numéros sont dans les [listes de valeurs](#listes-de-valeurs).

### Lumière et son

Ces paramètres n'ont d'effet que si la sortie correspondante est installée.

| Paramètre | Valeurs | Effet |
|---|---|---|
| `ledfx` | 1 à 7 | [effet lumineux](#effets-lumineux), 0 = aucun |
| `color` | 0 à 7 | [couleur](#couleurs) (Neopixel) |
| `loop` | 1 à 10 | répétitions de l'effet |
| `ledlum` | 0 à 100 | intensité, en % |
| `flash`, `breath` | sans valeur | effets prêts à l'emploi |
| `num` | 1 à 25, ou numéro de piste | buzzer : joue cette [mélodie](#mélodies). Lecteur MP3 : choisit la piste (ajoutez `audio`) |
| `audio` | 0 à 100 | lecteur MP3 : joue le son à ce volume |

### Exemples

```
# message centré pendant 5 secondes
http://192.168.1.50/Notification?msg=Bonjour&type=INFO&pause=5

# coeur animé, répété 3 fois
http://192.168.1.50/Notification?msg=Bienvenue&anim=6&cycle=3

# flash rouge et mélodie Star Wars
http://192.168.1.50/Notification?msg=Alerte&ledfx=2&color=1&num=2
```

---

## Changer l'affichage, le minuteur, l'alarme : `/Options`

```
http://192.168.1.50/Options?SEC=false
```

| Paramètre | Valeurs | Effet |
|---|---|---|
| `HOR` | oui / non | affiche l'horloge |
| `SEC` | oui / non | affiche les secondes |
| `H12` | oui / non | horloge 12 h : heure sans zéro ( 1 à 12 ) , un point en haut à gauche indique l'après-midi ( PM ). L'historique affiche « 2:48 PM ». Les heures de réveil et de mise en veille restent réglées sur 24 h |
| `LUM` | oui / non | luminosité automatique (photocellule) |
| `INT` | 0 à 15 | luminosité fixe, désactive la luminosité automatique |
| `DDHT` | oui / non | affiche régulièrement la température |
| `LED` | oui / non | allume la veilleuse |
| `LEDINT` | 0 à 100 | intensité de la veilleuse, en % |
| `COLOR` | 0 à 7 | [couleur](#couleurs) de la veilleuse |
| `MIN` | 0 à 35999 | lance le minuteur, **en secondes**. `0` l'arrête |
| `CRSTP` | oui / non | met le minuteur en pause |
| `CR` | oui / non | affiche le minuteur |
| `TIMEREV` | `HH:MM` | règle l'heure de l'alarme **et l'active** |
| `REV` | oui / non | active l'alarme |
| `ALD` | 8 valeurs, voir ci-dessous | jours de l'alarme |

Avec une zone horloge de 4 matrices, les secondes sont masquées dès qu'un minuteur tourne ou que l'alarme est active, faute de place. Elles reviennent toutes seules quand le minuteur est terminé ou arrêté et que l'alarme est désactivée. Le réglage `SEC` ne change pas.

La réponse reprend l'option modifiée, par exemple `SEC:0`. `No Options` signifie que l'option est inconnue **ou qu'elle avait déjà cette valeur**.

`ALD` contient 8 valeurs `true` ou `false`, avec une virgule après chacune, **y compris la dernière**. La première est inutilisée, puis viennent dimanche, lundi, jusqu'à samedi. Du lundi au vendredi :

```
http://192.168.1.50/Options?ALD=false,false,true,true,true,true,true,false,
```

Autres exemples :

```
# minuteur de 5 minutes
http://192.168.1.50/Options?MIN=300

# alarme à 7 h 15
http://192.168.1.50/Options?TIMEREV=07:15
```

---

## Lire l'état : `/getInfo`

`/getInfo` renvoie tous les réglages et l'état, en JSON. Les champs les plus utiles :

| Champ | Contenu |
|---|---|
| `NOM`, `VERSION`, `ESP`, `IDNOTIF` | nom, version du firmware, type de carte, identifiant |
| `IP`, `RSSI`, `SSID` | réseau |
| `UPTIME`, `HEAP` | durée de fonctionnement (secondes), mémoire libre (octets) |
| `DATE` | heure **locale**, en secondes depuis 1970 |
| `HOR`, `SEC`, `H12`, `LUM`, `INTENSITY` | état de l'affichage |
| `PHOTOCELL`, `LUMVAL` | photocellule détectée, valeur mesurée (0 à 1023) |
| `DHT`, `TEMP`, `HUM` | capteur détecté, température (°C), humidité (%) |
| `LED`, `LEDINT`, `COLOR` | veilleuse |
| `CR`, `MINUTEUR`, `CRSTOP` | minuteur affiché, secondes restantes, en pause |
| `REV`, `TIMEREV`, `ALDAY` | alarme active, heure, jours |
| `BROKER`, `STATEBROKER` | MQTT activé, connecté |
| `TOPIC`, `TOPICOPT`, `TOPICSTATE` | sujets MQTT de ce Notifheure |
| `SECURE` | un mot de passe est défini |

`TEMP` et `HUM` valent 0 quand `DHT` est à `false` : vérifiez `DHT` avant de les utiliser. Le mot de passe MQTT est masqué et celui du Notifheure n'apparaît jamais.

| Adresse | Réponse |
|---|---|
| `/getInfo?HISTO=1` | les derniers messages (10 au plus) : textes, dates et catégories |
| `/getInfo?MDNS=1` | les autres Notifheure du réseau (quelques secondes d'attente) |
| `/getInfo?BOOTLOG=1` | le journal de démarrage, en texte |

---

## Modifier les réglages : `/Config`

Ces réglages sont ceux de la page **Réglages** (⚙️). Ils sont enregistrés et gardés après une coupure de courant.

```
curl -u admin:MOTDEPASSE "http://192.168.1.50/Config" --data-urlencode "altext=Debout !" --data "speed=30"
```

Une même requête peut modifier plusieurs réglages des deux onglets. Le Notifheure redémarre si l'un d'eux appartient à l'onglet Matériel.

### Onglet Paramétrage

Pris en compte sans redémarrage, sauf mention contraire.

**Affichage et messages**

| Paramètre | Valeurs | Réglage |
|---|---|---|
| `speed` | 5 à 100 | vitesse par défaut des notifications (plus petit = plus rapide) |
| `pause` | 0 à 180 | pause par défaut, en secondes |
| `automsg` | oui / non | défilement si le texte ne tient pas |
| `charoff` | code ASCII | caractère affiché horloge éteinte (32 = espace) |
| `flag` | lettres, voir [catégories](#catégories-de-lhistorique) | messages gardés dans l'historique |
| `hoo` | oui / non | extinction automatique de l'horloge |
| `horon`, `horoff` | `HH:MM` | heures d'allumage et d'extinction |
| `lummin`, `lummax` | 0 à 15 | luminosité automatique : minimum et maximum |
| `lumref` | 20 à 1023 | valeur de la photocellule en pleine lumière |
| `crtime` | 1 à 120 | durée par défaut du minuteur, en minutes |
| `crtext`, `altext` | 79 octets au plus | messages de fin de minuteur et d'alarme |

**Capteur, lumière, son et boutons**

| Paramètre | Valeurs | Réglage |
|---|---|---|
| `oft`, `ofh` | nombre décimal | correction de la température et de l'humidité |
| `tempoddht` | 1 à 120 | affichage de la température toutes les x minutes |
| `intled` | 0 à 100 | intensité par défaut de la veilleuse |
| `fxint` | 0 à 100 | intensité lumineuse par défaut des notifications |
| `color` | 0 à 7 | [couleur](#couleurs) par défaut |
| `fxcr`, `fxal` | 0 à 5 | effet lumineux du minuteur et de l'alarme |
| `aucr`, `aual` | 0 à 25 | [mélodie](#mélodies) du minuteur et de l'alarme |
| `clic` | 6 nombres, ex. `1,2,3,0,0,0,` | [actions](#actions-des-boutons) : simple, double, triple clic du bouton 1, puis du bouton 2 |

**MQTT et Home Assistant**

| Paramètre | Valeurs | Réglage |
|---|---|---|
| `broker` | oui / non | client MQTT (**redémarre** si la valeur change) |
| `ipbroker` | 8 à 50 caractères | adresse du serveur |
| `portbroker` | 1 à 65535 | port |
| `ubroker`, `pbroker` | 1 à 20 caractères | utilisateur et mot de passe |
| `tempobroker` | 20 à 600 | publication de l'état toutes les x secondes |
| `ha` | oui / non | création automatique dans Home Assistant |
| `prefixha` | 1 à 20 caractères | préfixe, `homeassistant` par défaut |

Après un changement de serveur, d'utilisateur ou de port, redémarrez le Notifheure.

**Box domotique** (voir [requêtes envoyées](#requêtes-envoyées-par-le-notifheure))

| Paramètre | Valeurs | Réglage |
|---|---|---|
| `box` | oui / non | active les requêtes vers la box |
| `post` | oui / non | requêtes POST, sinon GET |
| `url1`, `url2`, `url3` | 129 caractères au plus | adresses des actions. `N/A` pour effacer |
| `urlbox` | 129 caractères au plus | adresse appelée à chaque changement d'état |
| `data1`, `data2`, `data3`, `dataupd` | JSON, 99 caractères au plus | données envoyées en POST |
| `action` | 2 nombres, ex. `1,2,` | action en fin de minuteur, puis à l'alarme : `0` aucune, `1`, `2`, `3` pour les adresses 1, 2 et 3 |

Les virgules finales de `clic` et `action` sont obligatoires.

**Système**

| Paramètre | Valeurs | Réglage |
|---|---|---|
| `hostname` | 2 à 15 caractères | fin du nom d'hôte (au prochain redémarrage) |
| `ntpserver` | 4 à 50 caractères | serveur de temps |
| `debug` | oui / non | messages détaillés sur le port série |

### Onglet Matériel

Ces réglages **redémarrent** le Notifheure.

| Paramètre | Valeurs | Réglage |
|---|---|---|
| `name` | 3 à 20 caractères : lettres sans accent, chiffres et `_` | nom du Notifheure. **Change aussi les sujets MQTT** |
| `tzname` | ex. `Europe/Paris` | fuseau horaire |
| `tzoffset` | -780 à 840 | décalage en minutes, si le fuseau est inconnu |
| `maxdisplay` | 4 à 80 | nombre total de matrices (64 au plus dans l'interface) |
| `zonetime` | à partir de 4 | matrices de la zone horloge |
| `maxzonemsg` | 0 à 7 | zones de notification supplémentaires |
| `xl` | oui / non | horloge sur deux rangées |
| `perso`, `zp` | oui / non, liste de numéros | ordre des zones personnalisé |
| `typematrice` | 0 à 3 | Generic, FC16, Parola, ICStation |
| `cablage` | 0 ou 1 | ESP8266 : câblage actuel, ou ancien Notifheure avant la V1 |
| `typeled` | 0 à 4 | aucune, LED, relais, Neopixel, relais actif à l'état bas |
| `typeaudio` | 0 à 2 | aucun, buzzer, lecteur MP3 |
| `btn1`, `btn2` | oui / non | boutons installés |

Pour `maxdisplay`, `zonetime`, `maxzonemsg`, `xl`, `perso` et `zp`, préférez l'interface web, qui vérifie que les valeurs vont ensemble.

### Commandes

| Paramètre | Effet |
|---|---|
| `reboot=true` | redémarre. **POST seulement** |
| `checktime=1` | synchronise l'heure |
| `mqttconfig=1` | renvoie les entités à Home Assistant, et supprime celles qui n'existent plus |
| `purge=true` | efface l'historique |
| `adminpass=...` | définit le mot de passe (4 à 20 caractères, sans espace ni accent) et redémarre. Vide = supprime. **Par HTTP seulement** |
| `setupreset=true` | ⚠️ remet l'onglet Matériel à zéro, **mot de passe compris**. **POST seulement**, avec `confirme=setupreset` et un mot de passe défini |
| `wifireset=true` | ⚠️ oublie le WiFi : il faudra refaire la connexion sur place. **POST seulement**, avec `confirme=wifireset` et un mot de passe défini |
| `allreset=true` | ⚠️ oublie le WiFi et remet l'onglet Matériel à zéro, mot de passe compris. **POST seulement**, avec `confirme=allreset` et un mot de passe défini |

Les remises à zéro ne se font **jamais par MQTT**. Si vous avez oublié le mot de passe, la seule solution est le câble USB (réinstallation complète).

---

## Envoyer un fichier : `/Upload`

```
curl -u admin:MOTDEPASSE -F "file=@index.html.gz" http://192.168.1.50/Upload
```

| Fichier | Effet |
|---|---|
| `.json` | **remplace la configuration**, puis redémarre |
| `index.html.gz`, `.html`, `.ico`, `.png` | met à jour l'interface web, sans redémarrage |

Les autres fichiers sont ignorés.

---

## MQTT

Les sujets ont la forme `byfeel/NotifheureXL/<identifiant>/<nom>/...`. Les vôtres sont dans la page **Infos**, *Détails MQTT*. Les messages sont en **JSON**.

| Sujet | Sens | Contenu |
|---|---|---|
| `.../message` | vers le Notifheure | une notification |
| `.../options` | vers le Notifheure | les mêmes options que `/Options` |
| `.../state` | du Notifheure | l'état, publié régulièrement et à chaque changement |
| `.../availability` | du Notifheure | `online` ou `offline` |
| `.../btn1`, `.../btn2` | du Notifheure | `1`, `2` ou `3` : simple, double ou triple clic |

**Notification** : le texte dans `msg`, et les autres paramètres de `/Notification` dans `opt`, séparés par des points-virgules.

```json
{"msg":"Le café est prêt","opt":"type=INFO;pause=5"}
```

Le paramètre `important` n'a pas d'effet par MQTT.

**Options** :

```json
{"SEC":false,"INT":5}
```

Seule différence avec HTTP : `LEDINT` va de **0 à 255** par MQTT, comme dans Home Assistant.

**État** (les champs varient selon le matériel installé) :

```json
{"temperature":21.44,"humidity":48.60,"rssi":-57,"up":"0d 1h 20m 5s","boot":"2026-12-19T09:37:32+00:00","ip":"192.168.1.50","sec":true,"hor":true,"lum":false}
```

> ⚠️ **Les réglages et les remises à zéro ne passent plus par MQTT.** Ils se font seulement par `/Config` (formulaire POST, avec le mot de passe si vous en avez défini un) ou par le câble USB. Protégez quand même votre serveur MQTT par un utilisateur et un mot de passe : les options et les notifications passent par MQTT.

---

## Home Assistant

Avec MQTT et *Home Assistant : découverte automatique* activés dans les réglages, les interrupteurs, les capteurs et une entité de notification `notify.notifheure_<nom>` sont créés automatiquement.

Pour envoyer un message (l'entité de notification est présente à partir de la version suivant la 2.1.1) :

```yaml
action: notify.send_message
target:
  entity_id: notify.notifheure_salon
data:
  message: "Dehors : {{ states('sensor.temperature_exterieure') }} °C"
```

Pour ajouter des options, envoyez le JSON complet, `msg` en premier :

```yaml
action: notify.send_message
target:
  entity_id: notify.notifheure_salon
data:
  message: >-
    {{ {"msg": "Le lave-linge est terminé", "opt": "type=INFO;pause=5"} | to_json }}
```

Le script [notifheure.yaml](../utility/script%20HA/notifheure.yaml) propose toutes ces options dans un formulaire et trouve vos Notifheure tout seul.

Avec une version plus ancienne, utilisez votre propre sujet. Depuis Home Assistant 2026.10, `mqtt.publish` est réservé aux administrateurs :

```yaml
action: mqtt.publish
data:
  topic: byfeel/NotifheureXL/a1b2c3/salon/message
  payload: '{"msg":"Le lave-linge est terminé","opt":"type=INFO;pause=5"}'
```

Sans MQTT, dans `configuration.yaml` :

```yaml
rest_command:
  notifheure:
    url: "http://192.168.1.50/Notification?msg={{ message | urlencode }}&type=1&pause=5"
```

---

## Requêtes envoyées par le Notifheure

Quand *Requêtes vers une box domotique* est activé, le Notifheure appelle vos adresses :

| Adresse | Appelée quand |
|---|---|
| `urlbox` | l'affichage ou une option change |
| `url1`, `url2`, `url3` | un bouton, la fin du minuteur ou l'alarme y est associé |

- En GET, l'adresse est appelée telle quelle. En POST, les données JSON correspondantes sont envoyées.
- Utilisez `http://` : les adresses `https://` ne sont pas prises en charge.
- La box doit répondre en moins de 2 secondes.
- Le résultat de la dernière requête est dans la page **Infos**.

---

## Listes de valeurs

### Couleurs

`0` blanc, `1` rouge, `2` bleu, `3` vert, `4` jaune, `5` orange, `6` violet, `7` rose

### Effets lumineux

`1` allumé, `2` flash, `3` respiration, `4` arc-en-ciel, `5` cycle de couleur, `6` cycle continu, `7` cycle allumé puis éteint

Une LED simple accepte 1 à 3, un relais seulement 1 (quel que soit son type), un anneau Neopixel tous les effets.

### Effets d'affichage

| N° | Effet | N° | Effet | N° | Effet |
|---|---|---|---|---|---|
| 0 | PRINT | 10 | SLICE | 20 | MESH |
| 1 | SCROLL_LEFT | 11 | FADE | 21 | OPENING |
| 2 | SCROLL_UP_LEFT | 12 | OPENING_CURSOR | 22 | CLOSING_CURSOR |
| 3 | SCROLL_DOWN_LEFT | 13 | NO_EFFECT | 23 | GROW_DOWN |
| 4 | SCROLL_UP | 14 | SPRITE | 24 | SCROLL_DOWN |
| 5 | GROW_UP | 15 | CLOSING | 25 | SCROLL_DOWN_RIGHT |
| 6 | SCAN_HORIZ | 16 | SCAN_VERT | 26 | SCROLL_UP_RIGHT |
| 7 | BLINDS | 17 | WIPE_CURSOR | 27 | SCROLL_RIGHT |
| 8 | WIPE | 18 | SCAN_HORIZX | 28 | RANDOM |
| 9 | SCAN_VERTX | 19 | DISSOLVE |  |  |

### Animations

`0` pacman, `1` flèche 1, `2` roll 1, `3` marcheur, `4` space invader, `5` chevron, `6` coeur, `7` bateau à vapeur, `8` voilier, `9` boule de feu, `10` fusée, `11` ligne, `12` vague, `13` fantôme pacman, `14` flèche 2, `15` roll 2

### Mélodies

Avec un buzzer : `0` Aucune, `1` Mission Impossible, `2` Star Wars, `3` Indiana Jones, `4` The Pink Panther, `5` The Addams Family, `6` The Exorcist, `7` The Simpsons, `8` Tetris, `9` Arkanoid, `10` Super Mario, `11` X-Files, `12` Axel F, `13` PacMan, `14` Dambusters, `15` Muppet Show, `16` James Bond, `17` Take On Me, `18` A-Team, `19` Top Gun, `20` Les Schtroumpfs, `21` The Sting, `22` Looney Tunes, `23` 20th Century Fox, `24` Le bon, la brute et le truand, `25` Retour vers le futur

### Actions des boutons

`0` aucune, `1` afficher / masquer les secondes, `2` afficher / masquer l'horloge, `3` luminosité mini / maxi / auto, `4` allumer / éteindre la LED, `5` historique des messages, `6` afficher / masquer le minuteur, `7` démarrer le minuteur, `8` url Action 1, `9` url Action 2, `10` url Action 3

### Catégories de l'historique

| Lettre | Messages |
|---|---|
| `N` | Notifications |
| `I` | Important |
| `F` | Fix ou Info |
| `Q` | MQTT |
| `J` | Jeedom / HTTP |
| `A` | Avec animation |
| `X` | Avec effet |
| `S` | Système |
| `D` | Défaut |

Par exemple, `flag=NIQ` garde les notifications, les messages importants et ceux reçus par MQTT.
