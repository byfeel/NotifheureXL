# Notifheure XL

<p align="center">
  <img src="docs/notifheure-vue-horloge.jpeg" alt="Notifheure XL : horloge sur matrices LED" width="600">
</p>

🇫🇷 Français · [🇬🇧 English](README.en.md)

[![Version en cours](https://img.shields.io/badge/dynamic/regex?url=https%3A%2F%2Fraw.githubusercontent.com%2Fbyfeel%2FNotifheureXL%2Fmaster%2Fsrc%2FNotifheureXL.ino&search=%23define%20_VERSION%20%22(%5B%5E%22%5D%2B)%22&replace=%241&label=version%20en%20cours&color=blue)](https://github.com/byfeel/NotifheureXL/tree/master)
[![Version validée](https://img.shields.io/github/v/release/byfeel/NotifheureXL?label=version%20valid%C3%A9e&color=brightgreen)](https://github.com/byfeel/NotifheureXL/releases/latest)

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/D7U82CPNEE)

**Mise à jour vers la 2.2.1 : suivez le guide [docs/MISE_A_JOUR.md](docs/MISE_A_JOUR.md)** ( sauvegarde de la configuration , OTA , installation USB ).

**Piloter le Notifheure ( HTTP , MQTT , Home Assistant ) : [docs/API.md](docs/API.md)**

**Cartes compatibles ( ESP8266 , ESP32 ) et branchements : [docs/MISE_A_JOUR.md](docs/MISE_A_JOUR.md#cartes-compatibles-et-branchements)**

**Schémas de câblage des accessoires : [docs/CABLAGE.md](docs/CABLAGE.md)**

**Ajouter une langue à l'interface web : [web/langues/LISEZMOI.md](web/langues/LISEZMOI.md)**

**Plus d'informations sur le blog : [byfeel.info](https://byfeel.info)**

******************************
Version 2.2.1
******************************
* Interface 3.3.1 : correction humidité de -10 à +10 %
* Surveillance réseau : toutes les heures , test d'accès internet et de l'heure NTP ; en cas d'échec , relance du wifi et de la synchro ; redémarrage au 3e échec d'affilée ( après une coupure de courant , l'heure se resynchronise dès que la box revient , au lieu de rester à 00:00 )

******************************
Version 2.2.0
******************************
* Interface 3.3.0 : page minuteur , bandeau sécurité tant qu'aucun mot de passe n'est défini
* Home Assistant : alarme et minuteur ( état , durée , pause , arrêt , lancement ) , entité notify créée automatiquement ( notify.notifheure_<nom> )
* Messages simultanés mis en file d'attente : plus d'écrasement de l'affichage
* Sécurité : remises à zéro et redémarrage par POST seulement , jamais par MQTT ; mot de passe oublié : réinitialisation par le câble USB au démarrage
* Changement : le sujet MQTT de configuration ( /config ) n'existe plus

******************************
Version 2.1.1
******************************
* Interface 3.2.1 : horloge 12 h au choix ( page d'accueil ) , anglais britannique ou américain dans le menu des langues
* Horloge 12 h / 24 H sur la matrice :point en haut à gauche pour PM , interface web et historique en « 2:48 PM »
* Option H12 dans l'API , MQTT et Home Assistant
* WiFi ESP8266 : redémarrage immédiat si la radio ne capte rien après un redémarrage , portail AP seulement après 10 démarrages ratés
* Correction : option modifiée juste avant un redémarrage non enregistrée

******************************
Version 2.1.0
******************************
* Interface 3.2.0 multilingue : français , anglais , allemand , espagnol , selon la langue du navigateur ou au choix par le drapeau
* Dossier web/langues : un fichier par langue , avec un modèle pour en ajouter
* Réglages : nouvel onglet Téléchargement ( mise à jour de l'interface , import de la configuration )
* Page Infos : dernier clic de chaque bouton , mémoire ( plus grand bloc , fragmentation ) , valeurs mises à jour toutes les 10 s
* Sortie visuelle : relais actif à l'état bas ; sortie son « Relais » supprimée ( elle n'a jamais fonctionné )
* Correction : boutons sur ESP32 ( résistance interne non activée )
* Correction : mise à jour OTA de l'ESP32 qui échouait souvent vers 60-70 %
* Mémoire : 4 Ko de RAM libérés sur ESP8266 ( mélodies du buzzer en flash )
* Test Internet sur une adresse dédiée ( plus sur byfeel.info )
* Bibliothèques à jour , NTPClient et EspSoftwareSerial retirées du dossier lib
* Documentation : cartes compatibles et schémas de câblage des accessoires

******************************
Version 2.0.3
******************************
* Interface 3.1.0 : indication d'une nouvelle version publiée sur GitHub ( désactivable , page Infos )
* Correction : action Url en fin de minuteur et a l'alarme ( l'affichage des secondes changeait a la place )
* Correction : réglages perdus si une requête /Config mélangeait parametrage et materiel
* Correction : numéro de mélodie inexistant
* Correction : les secondes masquées par le minuteur ou l'alarme ( horloge de 4 matrices ) reviennent ensuite
* Documentation de l'API HTTP et MQTT

******************************
Version 2.0.2
******************************
* Home Assistant : annonce MQTT revue selon les règles actuelles ( noms , diagnostic , statistiques )
* Home Assistant : les entités des options retirées sont supprimées ( ex LED )
* Home Assistant : nouvelle annonce quand Home Assistant ou le serveur MQTT redémarre
* MQTT : message JSON invalide ignoré , blocage plus court si le serveur ne répond pas

******************************
Version 2.0.1
******************************
* Code source découpé en plusieurs fichiers ( même fonctionnement )
* Journal de démarrage : fichier à l'origine d'un redémarrage

******************************
Version 2.0.0 - interface web V3
******************************
* Nouvelle interface web V3 ( 16 Ko , sans dépendance Internet , thème clair / sombre , mobile ) - remplace l'ancienne interface V2 ( vue.js )
* Mot de passe facultatif pour les réglages , l'envoi de fichiers et l'OTA
* Luminosité automatique réglable ( mini , maxi , niveau de pleine lumière )
* Compatibilité ESP32 ( ESP32-WROOM-32 ) en plus de l'ESP8266 , options matérielles regroupées dans include/pins.h
* Type de matrice réglable dans l'interface ( Réglages , onglet Matériel )
* Heure d'été / hiver automatique , resynchronisation NTP
* Sécurité : fichiers de configuration non lisibles par le web , mot de passe MQTT masqué
* Home Assistant : disponibilité ( LWT ) , identifiants des entités inchangés
* Corrections : jours d'alarme , port MQTT , débordements mémoire , WiFiManager 2.x , nombreux correctifs

******************************
Nouvelle Interface ( vue.js )
******************************
* Version 1.1.2
    * Correction decouverte home assistant - Remplacer nom par defaut different des entités, suite à nouvelle version 2023.8.0
    * Pensez à supprimer les anciens notifheure . Pas d'incidence sur les automatisations , les topics restent identiques

* Version 1.1.1 
    * Correction bug sur offset décimal
    * Ajout etiquette FIX et INFO pour commande MQTT
    * ajout Upload , pour charger configuration
    * Correction pb DHT
    * Correction bug interface
    * et toujours des amliorations du code , afin d'apporter une meilleure expérience...

* Version 1.1.0 
    * Prise en charge nouvelle interface Web 2.x ( ancienne version 1.x toujours supporté )
    * Gestion des langues ( anglais , français pour l'instant )
    * Prise en charge amélioré de MQTT ( avec home assistant )
    * et toujours des amliorations du code , afin d'apporter une meilleure expérience...


******************************
Utilisation de LittleFS
******************************

  * Version 1.0.1  
    * correction pb intensité avec mode fix et auto activé
    * correctifs divers 

  * Version 1.0.0  - Il faut utiliser la version 3.5.2 au minimum de la bibliothéque MD_Parola
    * Transfert de SPIFFS à LittleFS . Cette nouvelle version à un nouveau systéme de fichier. Il faudra uploader le dossier data au format LittleFS
    * Ajout de la fonction MQTT device trigger pour HA ( automation sur action btn)
    * ajout fonctionalité extinction auto
    * correctifs divers 

******************************
Utilisation de SPIFFS
******************************

* Version 0.9.7
  * Ajout Offset température / humidité
  * Suppression affichage DHT lorsque l'horloge est off
  * Mofication interface Web pour support nouvelles fonctions
  * ajout d'un commutateur HA , pour valider envoie config MQTT
  * correctifs divers / amélioration de la fonction Intensité auto

* Version 0.9.6
  * Ajout fonction cycle : Pour répétition message
  * Ajout de la création auto dans Home Assistant
  * Modification interface Web ( champ MQTT et cycle )
  * Correctifs bug intensité
  * Mise a jour librairies
  * correctifs divers


* Version 0.9.5
  * Amélioration des commandes MQTT  
  * Ajout du topic pour les commandes Options
  * Correctifs / amélioration code


* Version 0.9.2
  * Correction erreur NTP
  * Nouvelle interface Configuration / ajout fonction synchro et test Internet
  * Prise en charge de la nouvelle version du plugin Notifheure
  * mise en place fonction import / export fichier config
  * Correction divers bug


* Version 0.8.6
  * Corrections bugs divers  
  * Prise en charge Led / relais et Neopixel pour notif visuelle



* Version 0.8.5.3
  * Corrections bugs divers  
  * Amélioration de l'Affichage  
  * Prise en charge buzzer ou HP   


* Version 0.8.5  
  * Gestion multi Zone et double Affichage  
  * Information nouvelle version  
  * ajout de MQTT  
  * correction nombreux bugs  
  * quelques fonctions sont encore inactives  
