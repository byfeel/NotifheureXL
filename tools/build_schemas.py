#!/usr/bin/env python3
# Construit les schemas de cablage de docs/schemas/ ( un fichier SVG par accessoire et par carte ).
# Les broches viennent de include/pins.h : a garder en accord si le brochage change.
# Usage : python3 tools/build_schemas.py      ( Python 3 seul , aucune bibliotheque a installer )
from pathlib import Path
from html import escape

RACINE = Path(__file__).resolve().parent.parent
SORTIE = RACINE / "docs" / "schemas"

# ---------- cartes : nom affiché et broches ( repere , GPIO ) ----------
CARTES = {
    "esp8266": {
        "titre": "Wemos D1 mini", "puce": "ESP8266",
        "5V": "5V", "3V3": "3V3", "GND": "G · GND",
        "CLK": "D5 · GPIO 14", "DIN": "D7 · GPIO 13", "CS": "D8 · GPIO 15",
        "LED": "D1 · GPIO 5", "ATX": "D2 · GPIO 4", "ARX": "D6 · GPIO 12",
        "HOME": "D0 · GPIO 16", "LUM": "A0",
        "B1": "D4 · GPIO 2", "B2": "D3 · GPIO 0",
    },
    "esp32": {
        "titre": "ESP32 DevKit", "puce": "ESP32 WROOM-32",
        "5V": "5V / VIN", "3V3": "3V3", "GND": "GND",
        "CLK": "GPIO 18", "DIN": "GPIO 23", "CS": "GPIO 5",
        "LED": "GPIO 25", "ATX": "GPIO 16", "ARX": "GPIO 17",
        "HOME": "GPIO 4", "LUM": "GPIO 33",
        "B1": "GPIO 32", "B2": "GPIO 27",
    },
}

# couleurs des fils
COUL = {"5V": "#d64545", "3V3": "#e08a00", "GND": "#3a3f4b", "SIG": "#1e6fd9", "SIG2": "#1a9b55", "SIG3": "#8e44ad"}

# ---------- accessoires ----------
# lignes : ( broche de la carte , broche du composant , couleur , element sur le fil ou None )
#   element sur le fil : ( "R" , "1 kΩ" ) resistance
# ponts : resistance ou condensateur entre deux lignes ( index ) : ( type , ligne a , ligne b , texte )
# hp : haut-parleur relié aux deux dernieres broches de droite du composant ( DFPlayer )
ACCESSOIRES = {
    "matrices": {
        "titre": "Matrices MAX7219", "composant": "Matrices MAX7219\n( modules 4 en 1 )",
        "lignes": [("5V", "VCC", "5V", None), ("GND", "GND", "GND", None),
                   ("DIN", "DIN", "SIG", None), ("CS", "CS", "SIG2", None), ("CLK", "CLK", "SIG3", None)],
    },
    "led": {
        "titre": "LED / veilleuse", "composant": "LED",
        "lignes": [("3V3", "anode ( + , patte longue )", "3V3", ("R", "220 Ω")),
                   ("LED", "cathode ( − , patte courte )", "SIG", None)],
    },
    "relais": {
        "titre": "Relais ( sortie visuelle )", "composant": "Module relais\n( commande 3,3 V )",
        "lignes": [("5V", "VCC", "5V", None), ("GND", "GND", "GND", None), ("LED", "IN", "SIG", None)],
    },
    "neopixel": {
        "titre": "Anneau ou ruban Neopixel", "composant": "Anneau / ruban\nNeopixel ( WS2812 )",
        "lignes": [("5V", "5V", "5V", None), ("GND", "GND", "GND", None), ("LED", "DIN ( entrée )", "SIG", ("R", "330 Ω"))],
        "ponts": [("C", 0, 1, "1000 µF ( conseillé )")],
    },
    "buzzer": {
        "titre": "Buzzer", "composant": "Buzzer passif",
        "lignes": [("ATX", "+", "SIG", None), ("GND", "−", "GND", None)],
    },
    "dfplayer": {
        "titre": "Lecteur MP3 DFPlayer Mini", "composant": "DFPlayer Mini",
        "lignes": [("5V", "VCC", "5V", None), ("GND", "GND", "GND", None),
                   ("ATX", "TX", "SIG", None), ("ARX", "RX", "SIG2", ("R", "1 kΩ"))],
        "hp": True,
    },
    "dht": {
        "titre": "Capteur DHT11 / DHT22", "composant": "DHT11 / DHT22",
        "lignes": [("3V3", "VCC", "3V3", None), ("HOME", "DATA", "SIG", None), ("GND", "GND", "GND", None)],
        "ponts": [("R", 0, 1, "10 kΩ")],
    },
    "ds18b20": {
        "titre": "Sonde DS18B20", "composant": "DS18B20",
        "lignes": [("3V3", "VDD ( rouge )", "3V3", None), ("HOME", "DQ ( jaune )", "SIG", None), ("GND", "GND ( noir )", "GND", None)],
        "ponts": [("R", 0, 1, "4,7 kΩ")],
    },
    "photocellule": {
        "titre": "Photocellule", "composant": "Photorésistance\n( LDR )",
        "lignes": [("3V3", "patte 1", "3V3", None), ("LUM", "patte 2", "SIG", None), ("GND", None, "GND", None)],
        "ponts": [("R", 1, 2, "10 kΩ")],
    },
    "boutons": {
        "titre": "Boutons", "composant": "Bouton 1\n\nBouton 2",
        "lignes": [("B1", "", "SIG", None), ("GND", "", "GND", None), ("B2", "", "SIG2", None), ("GND", "", "GND", None)],
        "boutons": True,
    },
}

# ---------- dessin ----------
W, LIGNE, HAUT = 900, 46, 74
XC0, XC1 = 30, 250          # carte
XP0, XP1 = 600, 790         # composant
FONT = "font-family:-apple-system,'Segoe UI',Roboto,Helvetica,Arial,sans-serif"


def t(x, y, s, taille=13, ancre="start", coul="#1d2330", gras=False):
    poids = ' font-weight="600"' if gras else ""
    return (f'<text x="{x}" y="{y}" font-size="{taille}" text-anchor="{ancre}" fill="{coul}"'
            f'{poids}>{escape(s)}</text>')


def resistance(x, y, texte, vertical=False):
    if vertical:
        return (f'<rect x="{x-7}" y="{y-16}" width="14" height="32" rx="2" fill="#fff" stroke="#1d2330" stroke-width="1.6"/>'
                + t(x + 13, y + 4, texte, 12))
    return (f'<rect x="{x-18}" y="{y-7}" width="36" height="14" rx="2" fill="#fff" stroke="#1d2330" stroke-width="1.6"/>'
            + t(x, y - 12, texte, 12, "middle"))


def condensateur(x, y, texte):
    return (f'<rect x="{x-12}" y="{y-6}" width="24" height="12" fill="#fff" stroke="none"/>'
            f'<line x1="{x-12}" y1="{y-4}" x2="{x+12}" y2="{y-4}" stroke="#1d2330" stroke-width="2.4"/>'
            f'<line x1="{x-12}" y1="{y+4}" x2="{x+12}" y2="{y+4}" stroke="#1d2330" stroke-width="2.4"/>'
            + t(x + 18, y + 4, texte, 12))


def schema(carte, acc):
    c, a = CARTES[carte], ACCESSOIRES[acc]
    lignes = a["lignes"]
    n = len(lignes)
    y0 = HAUT + 40
    ys = [y0 + i * LIGNE for i in range(n)]
    h = ys[-1] + 60
    hp = a.get("hp")
    w = W + (150 if hp else 0)
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" style="{FONT}">',
         f'<rect width="{w}" height="{h}" fill="#ffffff"/>',
         t(XC0, 32, f'{a["titre"]} — {c["titre"]} ( {c["puce"]} )', 17, gras=True)]
    # carte
    o.append(f'<rect x="{XC0}" y="{HAUT}" width="{XC1-XC0}" height="{h-HAUT-20}" rx="10" fill="#1f2a44"/>')
    o.append(t((XC0 + XC1) // 2, HAUT + 24, c["titre"], 14, "middle", "#ffffff", True))
    # composant
    o.append(f'<rect x="{XP0}" y="{HAUT}" width="{XP1-XP0}" height="{h-HAUT-20}" rx="10" fill="#eef1f6" stroke="#c9cfdb"/>')
    if a.get("boutons"):
        for k, (ia, ib) in enumerate(((0, 1), (2, 3))):
            ym = (ys[ia] + ys[ib]) // 2
            o.append(t(XP1 - 14, ym + 5, f"Bouton {k+1}", 14, "end", gras=True))
            # bouton poussoir ( contact ouvert au repos ) entre les deux fils
            xb, ta, tb = XP0 + 44, ym - 12, ym + 12
            o.append(f'<polyline points="{XP0},{ys[ia]} {xb},{ys[ia]} {xb},{ta}" fill="none" stroke="#1d2330" stroke-width="2"/>')
            o.append(f'<polyline points="{XP0},{ys[ib]} {xb},{ys[ib]} {xb},{tb}" fill="none" stroke="#1d2330" stroke-width="2"/>')
            o.append(f'<circle cx="{xb}" cy="{ta}" r="3" fill="#fff" stroke="#1d2330" stroke-width="2"/>')
            o.append(f'<circle cx="{xb}" cy="{tb}" r="3" fill="#fff" stroke="#1d2330" stroke-width="2"/>')
            o.append(f'<line x1="{xb+12}" y1="{ta-6}" x2="{xb+12}" y2="{tb+6}" stroke="#1d2330" stroke-width="2.4"/>')
            o.append(f'<line x1="{xb+12}" y1="{ym}" x2="{xb+30}" y2="{ym}" stroke="#1d2330" stroke-width="2"/>')
            o.append(f'<line x1="{xb+30}" y1="{ym-8}" x2="{xb+30}" y2="{ym+8}" stroke="#1d2330" stroke-width="2"/>')
    else:
        noms = a["composant"].split("\n")
        yc = HAUT + 24
        for k, s in enumerate(noms):
            o.append(t((XP0 + XP1) // 2 + 30, yc + k * 18, s, 14 if k == 0 else 12, "middle", gras=(k == 0)))
    # fils
    for i, (bp, cp, col, el) in enumerate(lignes):
        y = ys[i]
        coul = COUL[col]
        fin = XP0 if cp is not None else 520
        o.append(f'<line x1="{XC1}" y1="{y}" x2="{fin}" y2="{y}" stroke="{coul}" stroke-width="3" stroke-linecap="round"/>')
        o.append(f'<circle cx="{XC1}" cy="{y}" r="5" fill="#d9b44a" stroke="#8a6d1f"/>')
        o.append(t(XC1 - 12, y + 5, c[bp], 13, "end", "#ffffff"))
        if cp:
            o.append(f'<circle cx="{XP0}" cy="{y}" r="5" fill="#d9b44a" stroke="#8a6d1f"/>')
            o.append(t(XP0 + 12, y + 5, cp, 13))
        if el and el[0] == "R":
            o.append(resistance(400, y, el[1]))
    # ponts entre deux fils ( resistance de tirage , condensateur )
    for typ, ia, ib, texte in a.get("ponts", []):
        x, ya, yb = 520, ys[ia], ys[ib]
        coul = "#1d2330"
        o.append(f'<line x1="{x}" y1="{ya}" x2="{x}" y2="{yb}" stroke="{coul}" stroke-width="2"/>')
        o.append(f'<circle cx="{x}" cy="{ya}" r="4.5" fill="{coul}"/><circle cx="{x}" cy="{yb}" r="4.5" fill="{coul}"/>')
        ym = (ya + yb) / 2
        o.append(resistance(x, ym, texte, True) if typ == "R" else condensateur(x, ym, texte))
    # haut-parleur du DFPlayer
    if hp:
        xh = XP1 + 70
        yh = (ys[0] + ys[-1]) // 2
        for k, s in enumerate(("SPK1", "SPK2")):
            y = yh - 14 + k * 28
            o.append(t(XP1 - 12, y + 5, s, 13, "end"))
            o.append(f'<circle cx="{XP1}" cy="{y}" r="5" fill="#d9b44a" stroke="#8a6d1f"/>')
            o.append(f'<line x1="{XP1}" y1="{y}" x2="{xh}" y2="{y}" stroke="#3a3f4b" stroke-width="3"/>')
        o.append(f'<rect x="{xh}" y="{yh-22}" width="16" height="44" fill="#fff" stroke="#1d2330" stroke-width="2"/>')
        o.append(f'<path d="M{xh+16} {yh-22} L{xh+40} {yh-40} L{xh+40} {yh+40} L{xh+16} {yh+22} Z" fill="#fff" stroke="#1d2330" stroke-width="2"/>')
        o.append(t(xh + 20, yh + 62, "haut-parleur 3 W max", 12, "middle"))
    o.append("</svg>")
    return "\n".join(o) + "\n"


def main():
    SORTIE.mkdir(parents=True, exist_ok=True)
    n = 0
    for carte in CARTES:
        for acc in ACCESSOIRES:
            (SORTIE / f"{acc}-{carte}.svg").write_text(schema(carte, acc), encoding="utf-8")
            n += 1
    print(f"{n} schemas dans {SORTIE.relative_to(RACINE)}")


if __name__ == "__main__":
    main()
