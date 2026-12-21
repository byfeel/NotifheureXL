#!/usr/bin/env python3
# Construit les fichiers de l'interface web a partir de web/ :
#   web/index.html  + web/langues/*.json -> data/index.html.gz
#   web/upload.html + web/langues/*.json -> data/upload.html
# Verifie aussi les fichiers de langue ( web/langues/LISEZMOI.md ).
# Usage : python3 tools/build_web.py               construire
#         python3 tools/build_web.py --verifier    verifier seulement , ne rien ecrire
#         python3 tools/build_web.py --exemple     mettre a jour web/langues/exemple.json
# Python 3 seul , aucune bibliotheque a installer.
import gzip, json, re, sys
from pathlib import Path

RACINE = Path(__file__).resolve().parent.parent
WEB, DATA = RACINE / "web", RACINE / "data"
LANGUES = WEB / "langues"
MARQUE = "/*LANGUES*/{}"
# reponses du firmware affichees par l'interface ( src/web.ino , src/config.ino )
FIRMWARE = [
    "Aucune modification", "mise a jour horloge", "Home Assistant non activé", "MQTT non connecté",
    "OK - Mot de passe enregistre - REBOOT -", "OK - Mot de passe supprime - REBOOT -",
    "Erreur , mot de passe : 4 a 20 caracteres sans espace ni accent",
    "Erreur , les valeurs ne semblent pas coherentes", "OK - > Modification System -- Le Notifheure REBOOT -",
    "OK - Modification config System ", "OK - Le Notifheure REBOOT -",
]
ERREURS, AVIS = [], []
CHAINE = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def textes_source(source):
    """textes francais a traduire : T("...") et N("...") / N([...])"""
    cles = {m.group(1): None for m in re.finditer(r'\bT\("((?:[^"\\\n])*)"', source)}
    for m in re.finditer(r"\bN\((?=[\[\"])", source):
        i, prof, dans = m.end(), 1, False
        while prof:
            c = source[i]
            if c == '"':
                dans = not dans
            elif not dans:
                prof += (c in "([") - (c in ")]")
            i += 1
        for t in CHAINE.findall(source[m.end():i - 1]):
            if re.search(r"[a-zà-ÿ]", t):  # ignore les codes ( "0" , "N" )
                cles[t] = None
    cles.pop("texte français", None)  # exemples du commentaire
    cles.pop("texte", None)
    return list(cles)


def sans_doublon(paires):
    d = {}
    for k, v in paires:
        if k in d:
            raise ValueError(f"texte en double : {k}")
        d[k] = v
    return d


def lire(fichier):
    try:
        l = json.loads(fichier.read_text(encoding="utf-8"), object_pairs_hook=sans_doublon)
    except ValueError as e:
        ERREURS.append(f"{fichier.name} : fichier illisible ( {e} )")
        return None
    for c in ("nom", "locale", "drapeau"):
        if not isinstance(l.get(c), str) or not l[c]:
            ERREURS.append(f"{fichier.name} : \"{c}\" manquant")
    if re.search(r"<script|\bon\w+\s*=|https?://(?!www\.w3\.org)", str(l.get("drapeau", "")), re.I):
        ERREURS.append(f"{fichier.name} : drapeau refusé , dessin SVG simple uniquement")
    # variantes : meme traduction , autre format de date ou autre drapeau ( ex. en-us )
    v = l.setdefault("variantes", {})
    if not isinstance(v, dict):
        ERREURS.append(f"{fichier.name} : \"variantes\" doit etre une liste \"code\": {{nom , locale , drapeau}}")
        l["variantes"] = {}
    for code, d in l["variantes"].items():
        if not re.fullmatch(fichier.stem + r"-[a-z]{2}", code) or not isinstance(d, dict):
            ERREURS.append(f"{fichier.name} : variante {code} : le code doit etre {fichier.stem}-xx , ex : {fichier.stem}-us")
            continue
        for c in ("nom", "locale", "drapeau"):
            if not isinstance(d.get(c), str) or not d[c]:
                ERREURS.append(f"{fichier.name} : variante {code} : \"{c}\" manquant")
        if re.search(r"<script|\bon\w+\s*=|https?://(?!www\.w3\.org)", str(d.get("drapeau", "")), re.I):
            ERREURS.append(f"{fichier.name} : variante {code} : drapeau refusé , dessin SVG simple uniquement")
    if not isinstance(l.setdefault("textes", {}), dict):
        ERREURS.append(f"{fichier.name} : \"textes\" doit etre une liste \"français\": \"traduction\"")
        l["textes"] = {}
    return l


def verifier(nom, textes, cles):
    for k in [k for k in textes if k not in cles]:
        AVIS.append(f"{nom} : texte inconnu de l'interface , ignoré : {k}")
        del textes[k]
    for k in [k for k, v in textes.items() if not v]:
        del textes[k]  # vide = pas encore traduit
    for k, v in textes.items():
        if not isinstance(v, str) or re.search(r'[<>"`]', v):
            ERREURS.append(f"{nom} : caracteres < > \" ou ` interdits dans la traduction de : {k}")
        elif sorted(re.findall(r"\{\d\}", k)) != sorted(re.findall(r"\{\d\}", v)):
            ERREURS.append(f"{nom} : les valeurs {{0}} {{1}} doivent etre gardées dans la traduction de : {k}")
    return [k for k in cles if k not in textes]


def main():
    index = (WEB / "index.html").read_text(encoding="utf-8")
    upload = (WEB / "upload.html").read_text(encoding="utf-8")
    for nom, page in (("index.html", index), ("upload.html", upload)):
        if page.count(MARQUE) != 1:
            sys.exit(f"web/{nom} : repere {MARQUE} introuvable")
    cles_index = list(dict.fromkeys(textes_source(index) + FIRMWARE))
    cles_upload = textes_source(upload)
    cles = list(dict.fromkeys(cles_index + cles_upload))

    if "--cles" in sys.argv:
        print("\n".join(cles))
        return

    langues = {}
    # francais et anglais en premier dans le menu , puis ordre alphabetique
    for f in sorted(LANGUES.glob("*.json"), key=lambda f: ({"fr": 0, "en": 1}.get(f.stem, 2), f.stem)):
        if f.stem == "exemple":
            continue
        if not re.fullmatch(r"[a-z]{2,3}", f.stem):
            ERREURS.append(f"{f.name} : le nom du fichier doit etre le code de la langue , ex : es.json")
            continue
        l = lire(f)
        if l is None:
            continue
        if f.stem != "fr":
            manque = verifier(f.name, l["textes"], cles)
            if manque:
                (ERREURS if f.stem == "en" else AVIS).append(
                    f"{f.name} : {len(manque)} texte(s) non traduit(s)"
                    + ("" if f.stem == "en" else " , affiché(s) en anglais") + " :\n      " + "\n      ".join(manque))
        langues[f.stem] = l
        for code, d in l["variantes"].items():
            langues[code] = {"nom": d.get("nom", ""), "locale": d.get("locale", ""), "drapeau": d.get("drapeau", ""),
                             "base": f.stem, "textes": {}}
    for c in ("fr", "en"):
        if c not in langues:
            ERREURS.append(f"{c}.json : fichier obligatoire")

    for a in AVIS:
        print("  avis   :", a)
    if ERREURS:
        for e in ERREURS:
            print("  ERREUR :", e)
        sys.exit("Rien n'a été construit.")

    if "--exemple" in sys.argv:
        en = langues["en"]["textes"]
        ex = json.loads((LANGUES / "exemple.json").read_text(encoding="utf-8"))
        ex["textes"] = {k: en[k] for k in cles}
        (LANGUES / "exemple.json").write_text(json.dumps(ex, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print("web/langues/exemple.json mis à jour")

    def paquet(liste):
        d = {}
        for c, l in langues.items():
            d[c] = {"nom": l["nom"], "locale": l["locale"], "drapeau": l["drapeau"]}
            if l.get("base"):
                d[c]["base"] = l["base"]  # textes de la langue de base ( copiés par la page )
            else:
                d[c]["textes"] = {k: l["textes"][k] for k in liste if k in l["textes"]}
        return json.dumps(d, ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/")

    print("  langues :", " , ".join(f"{c} ( {l['nom']} )" for c, l in langues.items()), "-", len(cles), "textes")
    if "--verifier" in sys.argv:
        return
    gz = gzip.compress(index.replace(MARQUE, paquet(cles_index)).encode(), 9, mtime=0)
    (DATA / "index.html.gz").write_bytes(gz)
    (DATA / "upload.html").write_text(upload.replace(MARQUE, paquet(cles_upload)), encoding="utf-8")
    print(f"  data/index.html.gz : {len(gz)} octets")


main()
