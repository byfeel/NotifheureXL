# Langues de l'interface web

Un fichier par langue. Le nom du fichier est le code de la langue en deux lettres : `fr.json`, `en.json`, `es.json`, `de.json`...

## Ajouter une langue

1. Copiez `exemple.json` et renommez la copie avec le code de la langue, par exemple `es.json` pour l'espagnol.
2. Remplissez les trois premières lignes :

   | Ligne | Contenu | Exemple |
   |---|---|---|
   | `nom` | nom affiché dans le menu, écrit dans la langue elle-même | `Español` |
   | `locale` | langue et pays, pour l'écriture des dates et des heures | `es-ES` |
   | `drapeau` | petit dessin SVG | voir plus bas |

3. Traduisez les textes. À gauche, le texte français : **ne le modifiez pas**. À droite, le texte anglais : **remplacez-le** par votre traduction.

   ```json
   "Horloge": "Reloj",
   "{0} min restantes": "quedan {0} min",
   ```

4. Construisez l'interface depuis la racine du projet ( Python 3 suffit, sans PlatformIO ) :

   ```bash
   python3 tools/build_web.py
   ```

5. Envoyez `data/index.html.gz` au Notifheure : **Réglages** ( roue crantée ) > **Téléchargement**, ou la page `http://ADRESSE/Upload`. La configuration est conservée et il n'y a pas de redémarrage. Envoyez aussi `data/upload.html` pour traduire la page `/Upload`.

La langue apparaît alors dans le menu du drapeau. Elle est choisie automatiquement si c'est celle du navigateur.

## Règles

- Gardez les repères `{0}` et `{1}` : ils sont remplacés par une valeur. Leur place dans la phrase est libre.
- N'utilisez pas les caractères `<`, `>`, `` ` `` ni le guillemet droit `"` dans une traduction. L'apostrophe et les guillemets « » ou “ ” sont acceptés.
- Un texte absent ou vide (`""`) s'affiche en anglais : vous pouvez traduire en plusieurs fois.
- Dans le menu du téléphone, la place est limitée : gardez des mots courts pour `Accueil`, `Notifier`, `Minuteur`, `Alarme` et `Infos`.

`python3 tools/build_web.py` signale les textes manquants et les erreurs. En cas d'erreur, rien n'est construit. Ajoutez `--verifier` pour contrôler sans rien construire.

## Variante d'une langue ( pays )

Une variante garde **les mêmes traductions**, mais change le format des dates et des heures, ou le drapeau. Par exemple, l'anglais existe en deux versions :

| Menu | Code | Date courte |
|---|---|---|
| English (UK) | `en` | 21/12/26, 14:05 |
| English (US) | `en-us` | 12/21/26, 02:05 PM |

Pour en ajouter une, complétez `variantes` dans le fichier de la langue, avec un code `langue-pays` en minuscules :

```json
"variantes": {
  "en-us": {
    "nom": "English (US)",
    "locale": "en-US",
    "drapeau": "<svg ...>...</svg>"
  }
},
```

Un navigateur réglé sur ce pays ( par exemple anglais américain ) choisit la variante automatiquement.

## Drapeau

Le drapeau est un dessin SVG, car les drapeaux emoji ne s'affichent pas sous Windows. Utilisez des apostrophes `'` à l'intérieur.

- **Trois bandes verticales** ( Italie, Belgique, Roumanie... ) : changez les trois couleurs de `exemple.json`.
- **Trois bandes horizontales** ( Allemagne, Pays-Bas... ) :

  ```json
  "drapeau": "<svg viewBox='0 0 3 3' preserveAspectRatio='none'><path fill='#000' d='M0 0h3v1H0z'/><path fill='#D00' d='M0 1h3v1H0z'/><path fill='#FFCE00' d='M0 2h3v1H0z'/></svg>",
  ```

## Modifier l'interface ( développeurs )

Dans `web/index.html`, écrivez les textes en français avec `T("...")`, ou `N("...")` pour un texte traduit plus tard. Ajoutez ensuite leur traduction dans `en.json` : la construction échoue si l'anglais est incomplet. Puis mettez à jour le modèle :

```bash
python3 tools/build_web.py --exemple
```
