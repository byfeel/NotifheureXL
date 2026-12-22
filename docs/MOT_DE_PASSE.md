# Mot de passe du Notifheure

Le mot de passe protège les réglages (`/Config`), l'envoi de fichiers (`/Upload`) et les mises à jour par WiFi (OTA). Il est **facultatif**, mais fortement conseillé : sans lui, toute personne du réseau local peut modifier l'appareil.

## Le définir

1. Ouvrez l'interface web du Notifheure, puis **Réglages** (⚙️).
2. Dans **Sécurité**, saisissez un mot de passe de **4 à 20 caractères**, sans espace ni accent.
3. Enregistrez : le Notifheure redémarre.

La page d'accueil affiche un avertissement tant qu'aucun mot de passe n'est défini.

## Les réinitialisations

`reboot`, `wifireset`, `allreset` et `setupreset` ne se font que par un **formulaire POST** (pas par un lien ni par MQTT), avec le mot de passe défini et la confirmation `confirme=<nom de l'action>`. Voir [API.md](API.md#commandes).

## Mot de passe oublié : réinitialisation par le terminal (USB)

Cette procédure ne touche qu'au mot de passe. Le Wi-Fi, les réglages, l'alarme, le minuteur, l'historique et la liaison MQTT restent en place.

**Ce qu'il vous faut** : le Notifheure, un câble USB, et un terminal série (le moniteur de PlatformIO, ou `screen`, PuTTY, Tera Term…). Aucun autre logiciel n'est nécessaire.

1. **Ouvrez le terminal série avant de brancher l'appareil**, à **115200 bauds**.
   - macOS : `screen /dev/cu.usbserial-XXXX 115200` (le nom exact se voit avec `ls /dev/cu.*`)
   - Linux : `screen /dev/ttyUSB0 115200`
   - Windows : PuTTY ou Tera Term, port COM indiqué dans le gestionnaire de périphériques, vitesse 115200
2. **Redémarrez le Notifheure** : débranchez puis rebranchez son alimentation (et le câble USB, si nécessaire).
3. Dès l'apparition de `Changer le mot de passe ? (O/N) :`, tapez **O** (ou N pour continuer normalement). Vous avez **5 secondes**.
4. Saisissez le nouveau mot de passe : les caractères s'affichent sous forme d'étoiles, et la touche retour arrière fonctionne. Validez avec **Entrée**.
   - Une saisie vide supprime le mot de passe : l'appareil n'est alors plus protégé.
   - Une saisie refusée (longueur, caractère interdit) laisse l'ancien mot de passe en place : recommencez depuis l'étape 2.
5. Le terminal affiche `Mot de passe enregistré` (ou `supprimé`), et le Notifheure démarre normalement.
6. **Définissez tout de suite un nouveau mot de passe** dans les réglages si vous avez saisi une valeur vide, pour que l'appareil reste protégé.
7. Fermez le terminal et débranchez le câble USB.

### Précautions

- **Accès physique obligatoire** : cette procédure ne fonctionne que par le câble USB, pendant le démarrage. Elle n'existe pas sur le réseau.
- **Fenêtre de 5 secondes** : si vous ne tapez rien, le démarrage est normal et le mot de passe reste inchangé.
- **Le terminal doit être ouvert avant le démarrage**, sinon la question ne s'affiche pas.
- **Choisissez un mot de passe différent de l'ancien**, et notez-le dans un gestionnaire de mots de passe.
- **Pas de trace dans le journal de démarrage** : le message n'apparaît que dans le terminal.

### Si rien n'apparaît

- Vérifiez que le port et la vitesse (115200) sont corrects.
- Sous Windows, le pilote USB de la puce (CH340 ou CP210x) doit être installé.
- Essayez un autre câble : certains câbles ne transmettent que l'alimentation.
