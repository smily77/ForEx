#!/usr/bin/env python3
"""Erzeugt ForEx_2_2_1/AirportDatabase.h aus offenen Flughafendaten.

Quellen (werden beim ersten Lauf nach tools/airportgen/.cache/ geladen):
  - OurAirports airports.csv / countries.csv (Public Domain): Auswahl der
    Flughäfen (large_airport mit Linienverkehr), Koordinaten, Stadtnamen.
  - OpenFlights routes.dat (ODbL, Stand 2014): Anzahl Linienverbindungen
    je Flughafen als Maß für die Bedeutung (Rangfolge).
  - timezonefinder: Koordinate -> tz-Zone; zoneinfo/tzdata: Offsets und
    Sommerzeit-Übergänge der Jahre YEARS.

Eine Zone wird einem Firmware-DST-Typ nur zugeordnet, wenn ALLE
Übergänge der geprüften Jahre auf den Kalendertag der Regel fallen.
Zonen ohne passenden Typ fallen weg (außer [approximate] in manual.toml).

Aufruf (aus dem Repo-Wurzelverzeichnis):
  python -P tools/airportgen/gen_airports.py            # schreibt .h und Flughaefen.md
  python -P tools/airportgen/gen_airports.py --check    # nur Bericht
  python -P tools/airportgen/gen_airports.py --refresh  # Daten neu laden

Benötigt: Python >= 3.11, pip install timezonefinder tzdata
"""

import argparse
import csv
import datetime as dt
import re
import sys
import tomllib
import unicodedata
import urllib.request
from collections import defaultdict
from pathlib import Path
from zoneinfo import ZoneInfo

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
CACHE = HERE / ".cache"
DEFAULT_OUT = REPO / "ForEx_2_2_1" / "AirportDatabase.h"

SOURCES = {
    "airports.csv": "https://davidmegginson.github.io/ourairports-data/airports.csv",
    "countries.csv": "https://davidmegginson.github.io/ourairports-data/countries.csv",
    "routes.dat": "https://raw.githubusercontent.com/jpatokal/openflights/master/data/routes.dat",
}

YEARS = range(2027, 2037)          # geprüfte Jahre, per manual.toml first_year änderbar
CITY_KEY_LEN = 18                  # wie in AirportDatabase.h (inkl. Nullbyte)

REGIONS = [  # OurAirports-Kontinent -> Überschrift, Reihenfolge wie bisher
    ("EU", "Europa"),
    ("AS", "Asien & Naher Osten"),
    ("OC", "Australien & Ozeanien"),
    ("NA", "Nord- & Mittelamerika"),
    ("SA", "Südamerika"),
    ("AF", "Afrika"),
    ("AN", "Antarktis"),
]
DST_NAMES = {0: "kein DST", 1: "EU", 2: "US", 3: "AU", 4: "NZ"}


# ------------------------------------------------------------------
# Daten laden
# ------------------------------------------------------------------
def fetch(refresh):
    CACHE.mkdir(exist_ok=True)
    for name, url in SOURCES.items():
        path = CACHE / name
        if refresh or not path.exists():
            print(f"lade {url}", file=sys.stderr)
            with urllib.request.urlopen(url, timeout=60) as r:
                path.write_bytes(r.read())


def read_csv(name):
    with open(CACHE / name, encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def route_counts():
    counts = defaultdict(int)
    with open(CACHE / "routes.dat", encoding="utf-8", errors="replace") as f:
        for row in csv.reader(f):
            if len(row) >= 5:
                counts[row[2]] += 1
                counts[row[4]] += 1
    return counts


# ------------------------------------------------------------------
# Sommerzeit-Regeln (Soll, nicht die Firmware-Implementierung)
# ------------------------------------------------------------------
def nth_sunday(y, m, n):
    d = dt.date(y, m, 1)
    d += dt.timedelta(days=(6 - d.weekday()) % 7)
    return d + dt.timedelta(weeks=n - 1)


def last_sunday(y, m):
    d = dt.date(y + (m == 12), m % 12 + 1, 1) - dt.timedelta(days=1)
    return d - dt.timedelta(days=(d.weekday() + 1) % 7)


# Typ -> (Beginn, Ende) der Sommerzeit als lokales Datum
RULES = {
    1: lambda y: (last_sunday(y, 3), last_sunday(y, 10)),
    2: lambda y: (nth_sunday(y, 3, 2), nth_sunday(y, 11, 1)),
    3: lambda y: (nth_sunday(y, 10, 1), nth_sunday(y, 4, 1)),
    4: lambda y: (last_sunday(y, 9), nth_sunday(y, 4, 1)),
}


def rule_is_dst(typ, day):
    """Soll-Zustand am lokalen Datum `day` (tagesgenau)."""
    start, end = RULES[typ](day.year)
    if start < end:                     # Nordhalbkugel
        return start <= day < end
    return day >= start or day < end    # Südhalbkugel


def zone_profile(tzname):
    """Offsets und Übergänge einer Zone über YEARS.

    Rückgabe: dict(offsets=set, transitions=[(lokales Datum, alt, neu)],
                   daily=[(lokales Datum, offset)])
    """
    zi = ZoneInfo(tzname)
    utc = dt.timezone.utc
    t = dt.datetime(YEARS.start, 1, 1, 12, tzinfo=utc)
    stop = dt.datetime(YEARS.stop, 1, 1, 12, tzinfo=utc)
    daily, transitions, offsets = [], [], set()
    prev = None
    while t < stop:
        off = int(t.astimezone(zi).utcoffset().total_seconds())
        offsets.add(off)
        if prev is not None and off != prev:
            # Übergang innerhalb der letzten 24 h stundengenau suchen
            u = t - dt.timedelta(hours=24)
            while int(u.astimezone(zi).utcoffset().total_seconds()) == prev:
                u += dt.timedelta(minutes=15)
            local = (u - dt.timedelta(minutes=15)).astimezone(zi).date()
            transitions.append((local, prev, off))
        daily.append(((t + dt.timedelta(seconds=off)).date(), off))
        prev = off
        t += dt.timedelta(days=1)
    return {"offsets": offsets, "transitions": transitions, "daily": daily}


def classify(prof):
    """(typ, std, dst) bei exakter Passung, sonst None."""
    offs = sorted(prof["offsets"])
    if len(offs) == 1:
        return 0, offs[0], offs[0]
    if len(offs) != 2:
        return None
    lo, hi = offs
    for typ, rule in RULES.items():
        ok = True
        for day, old, new in prof["transitions"]:
            start, end = rule(day.year)
            if not ((old == lo and new == hi and day == start) or
                    (old == hi and new == lo and day == end)):
                ok = False
                break
        if ok and len(prof["transitions"]) == 2 * len(YEARS):
            return typ, lo, hi
    return None


def approximate(prof):
    """Beste Annäherung: (typ, std, dst, Fehltage pro Jahr)."""
    offs = sorted(prof["offsets"])
    cands = [(0, o, o) for o in offs]
    if len(offs) >= 2:
        cands += [(t, offs[0], offs[-1]) for t in RULES]
    best = None
    for typ, std, dst in cands:
        bad = sum(1 for day, off in prof["daily"]
                  if off != (dst if typ and rule_is_dst(typ, day) else std))
        if best is None or bad < best[3]:
            best = (typ, std, dst, bad)
    typ, std, dst, bad = best
    return typ, std, dst, round(bad / len(YEARS))


# ------------------------------------------------------------------
# Städtenamen wie die Firmware normalisieren (SmsLogic.h)
# ------------------------------------------------------------------
def fold_char(ch):
    """Python-Gegenstück zu smsFoldUcs2 (Latin-1); andere Zeichen per NFKD."""
    cp = ord(ch)
    if cp < 0x80:
        return ch.lower()
    if ch == "ß":
        return "ss"
    if cp in (0xC6, 0xE6, 0xD7, 0xF7, 0xDE, 0xFE):   # Æ æ × ÷ Þ þ: Firmware lehnt ab
        return None
    base = unicodedata.normalize("NFKD", ch)
    base = "".join(c for c in base if not unicodedata.combining(c))
    if len(base) == 1 and base.isascii() and base.isalpha():
        return base.lower()
    if ch in "łŁ":
        return "l"
    if ch in "đĐ":
        return "d"
    if ch in "ıİ":
        return "i"
    return None


def city_key(name):
    """Normalisierter Schlüssel oder None, wenn nicht darstellbar."""
    name = unicodedata.normalize("NFC", name)
    name = re.sub(r"\(.*?\)", " ", name)          # "Ferno (VA)" -> "Ferno"
    out = []
    for ch in name:
        f = fold_char(ch)
        if f is None:
            return None
        out.append(f)
    s = "".join(out).replace("-", " ").replace("\t", " ")
    s = " ".join(s.split())
    if not s or not re.fullmatch(r"[a-z ]+", s) or len(s) >= CITY_KEY_LEN:
        return None
    return s


def safe_comment(text):
    """Nur druckbare Zeichen, kein Backslash (Zeilenfortsetzung!)."""
    text = "".join(c for c in text if c.isprintable() and c not in "\\\r\n")
    return " ".join(text.split())


# ------------------------------------------------------------------
# Hauptablauf
# ------------------------------------------------------------------
def build(manual, report):
    from timezonefinder import TimezoneFinder

    countries = {c["code"]: c["name"] for c in read_csv("countries.csv")}
    routes = route_counts()
    sel = manual["select"]
    global YEARS
    first = sel.get("first_year", YEARS.start)
    YEARS = range(first, first + 10)
    include = set(sel.get("include", []))
    exclude = set(sel.get("exclude", []))
    approx_ok = set(manual.get("approximate", {}).get("codes", []))

    rows = {}
    for a in read_csv("airports.csv"):
        code = a["iata_code"].strip()
        if not re.fullmatch(r"[A-Z]{3}", code) or code in exclude:
            continue
        big = a["type"] == "large_airport" and a["scheduled_service"] == "yes"
        if big or code in include:
            # Bei doppelten IATA-Codes den grösseren Flughafen nehmen
            if code not in rows or big:
                rows[code] = a

    missing = include - rows.keys()
    if missing:
        raise SystemExit(f"Pflichtcodes nicht in den Daten: {sorted(missing)}")

    tf = TimezoneFinder()
    profiles = {}
    ranked = sorted(rows, key=lambda c: (c not in include, -routes.get(c, 0), c))
    chosen, dropped = [], []
    for code in ranked:
        if len(chosen) >= sel["count"] and code not in include:
            break
        a = rows[code]
        tz = tf.timezone_at(lat=float(a["latitude_deg"]), lng=float(a["longitude_deg"]))
        if tz is None:
            dropped.append((code, "keine Zeitzone gefunden"))
            continue
        if tz not in profiles:
            profiles[tz] = zone_profile(tz)
        prof = profiles[tz]
        fit = classify(prof)
        note = ""
        if fit is None:
            if code not in approx_ok:
                if code in include:
                    raise SystemExit(f"Pflichtcode {code} ({tz}) passt zu keinem DST-Typ: "
                                     f"in [approximate] aufnehmen oder aus include streichen")
                dropped.append((code, f"{tz}: Sommerzeit passt zu keinem Typ"))
                continue
            typ, std, dst, bad = approximate(prof)
            fit = (typ, std, dst)
            note = f" – ANGENÄHERT, ~{bad} Tage/Jahr falsch ({tz})"
        chosen.append({
            "code": code, "tz": tz, "typ": fit[0], "std": fit[1], "dst": fit[2],
            "note": note, "row": a, "routes": routes.get(code, 0),
            "country": countries.get(a["iso_country"], a["iso_country"]),
        })

    if len(chosen) < sel["count"]:
        report.append(f"Nur {len(chosen)} von {sel['count']} Flughäfen verfügbar.")

    # --- Städtenamen -------------------------------------------------
    codes = {c["code"] for c in chosen}
    auto = defaultdict(set)
    for c in chosen:
        for raw in re.split(r"[/,]", c["row"]["municipality"]):
            k = city_key(raw)
            if k:
                auto[k].add(c["code"])
    blocked = set(manual.get("no_alias", {}).get("keys", []))
    manual_aliases = manual.get("aliases", {})
    aliases = {}
    for k, cs in auto.items():
        if k in blocked:
            continue
        if len(cs) == 1:
            aliases[k] = next(iter(cs))
            continue
        # mehrere Flughäfen: klar dominanter (>= 2x Verbindungen) gewinnt
        order = sorted(cs, key=lambda x: -routes.get(x, 0))
        if routes.get(order[0], 0) >= 2 * max(1, routes.get(order[1], 0)):
            aliases[k] = order[0]
        elif k not in manual_aliases:
            report.append(f"Stadtname '{k}' mehrdeutig {sorted(cs)} – weggelassen "
                          f"(in manual.toml [aliases] festlegen)")
    for k, code in manual_aliases.items():
        if city_key(k) != k:
            raise SystemExit(f"manual.toml: Schlüssel '{k}' nicht normalisiert")
        if code not in codes:
            report.append(f"Alias '{k}' -> {code}: Code nicht in der Auswahl, weggelassen")
            aliases.pop(k, None)
            continue
        aliases[k] = code

    for code, why in dropped:
        report.append(f"weggelassen {code}: {why}")
    return chosen, aliases


def render(chosen, aliases, manual):
    tzver = "?"
    try:
        import importlib.metadata as md
        tzver = md.version("tzdata")
    except Exception:
        pass
    today = dt.date.today().isoformat()
    L = []
    w = L.append
    w("// Airport Database mit Timezone-Informationen – ForEx_2_2_1")
    w("// Gespeichert im PROGMEM um RAM zu sparen")
    w("//")
    w("// *** GENERIERT von tools/airportgen/gen_airports.py – nicht von Hand ändern. ***")
    w("// Änderungen gehören in tools/airportgen/manual.toml, danach neu erzeugen.")
    w(f"// Stand {today}, tzdata {tzver}, geprüfte Jahre {YEARS.start}–{YEARS.stop - 1}.")
    w("// Daten: OurAirports (Public Domain), Rangfolge nach Linienverbindungen aus")
    w("// OpenFlights routes.dat (ODbL), Zeitzonen per timezonefinder/tz-Datenbank.")
    w("// Aufgenommen sind nur Zonen, deren Sommerzeit tagesgenau einem Typ 0–4")
    w("// entspricht; Ausnahmen sind im Kommentar als ANGENÄHERT markiert.")
    w("")
    w("#ifndef AIRPORT_DATABASE_H")
    w("#define AIRPORT_DATABASE_H")
    w("")
    w("// DST Typen:")
    w("// 0 = Kein DST")
    w("// 1 = EU DST (letzter Sonntag März bis letzter Sonntag Oktober)")
    w("// 2 = US DST (zweiter Sonntag März bis erster Sonntag November)")
    w("// 3 = AU DST (erster Sonntag Oktober bis erster Sonntag April)")
    w("// 4 = NZ DST (letzter Sonntag September bis erster Sonntag April)")
    w("")
    w("struct AirportTimezone {")
    w("  char code[4];            // 3-Buchstaben IATA Code")
    w("  int stdOffset;           // Standard UTC offset in Sekunden")
    w("  int dstOffset;           // DST UTC offset in Sekunden")
    w("  byte dstType;            // DST Typ (siehe oben)")
    w("};")
    w("")
    w(f"// {len(chosen)} Flughäfen, nach Region und Land sortiert")
    w("const AirportTimezone AIRPORT_DATABASE[] PROGMEM = {")
    by_region = defaultdict(list)
    for c in chosen:
        by_region[c["row"]["continent"]].append(c)
    first = True
    for reg, title in REGIONS:
        items = sorted(by_region.get(reg, []), key=lambda c: (c["country"], c["code"]))
        if not items:
            continue
        if not first:
            w("")
        first = False
        w(f"  // {title}")
        for c in items:
            entry = f'  {{"{c["code"]}", {c["std"]}, {c["dst"]}, {c["typ"]}}},'
            city = safe_comment(c["row"]["municipality"]) or safe_comment(c["row"]["name"])
            cmt = safe_comment(f"{city}, {c['country']}{c['note']}")
            w(f"{entry:<34}// {cmt}")
    w("};")
    w("")
    w("const int AIRPORT_DATABASE_SIZE = sizeof(AIRPORT_DATABASE) / sizeof(AirportTimezone);")
    w("")
    w("// ============================================================")
    w("// STÄDTEVERZEICHNIS für das Diktat \"<Stadt> auf <Position>\"")
    w("//")
    w("// Schlüssel sind normalisiert: Kleinbuchstaben, Akzente/Umlaute auf den")
    w("// Grundbuchstaben reduziert (ü→u, ã→a, é→e), Bindestriche als Leerzeichen,")
    w("// genau ein Leerzeichen zwischen Wörtern. Jeder Schlüssel kommt genau")
    w("// einmal vor (wird vom Host-Test geprüft) – es gibt also keine")
    w("// mehrdeutigen Namen. Der Code muss in AIRPORT_DATABASE stehen.")
    w("// Bei Städten mit mehreren Flughäfen steht hier der bevorzugte Code")
    w("// (z.B. Tokio → HND, New York → JFK); die übrigen bleiben per")
    w("// \"TZ <Pos> <Code>\" erreichbar.")
    w("// ============================================================")
    w(f"#define CITY_KEY_LEN {CITY_KEY_LEN}")
    w("#if !defined(SMS_CITY_PARSER) || SMS_CITY_PARSER")
    w("struct CityAlias {")
    w("  char key[CITY_KEY_LEN];  // normalisierter Name, nullterminiert")
    w("  char code[4];            // bevorzugter IATA-Code")
    w("};")
    w("")
    w(f"// {len(aliases)} Namen, alphabetisch")
    w("const CityAlias CITY_ALIASES[] PROGMEM = {")
    for k in sorted(aliases):
        w(f'  {{"{k}", "{aliases[k]}"}},')
    w("};")
    w("")
    w("const int CITY_ALIASES_SIZE = sizeof(CITY_ALIASES) / sizeof(CityAlias);")
    w("#endif")
    w("")
    w("#endif")
    return "\n".join(L) + "\n"


def utc_str(sec):
    sign = "+" if sec >= 0 else "-"
    h, m = divmod(abs(sec) // 60, 60)
    return f"UTC{sign}{h}" + (f":{m:02d}" if m else "")


def render_md(chosen, aliases):
    names = defaultdict(list)
    for k in sorted(aliases):
        names[aliases[k]].append(k)
    L = ["# Flughäfen und Städtenamen – ForEx_2_2_1", "",
         "*Generiert von `tools/airportgen/gen_airports.py` – nicht von Hand ändern.*", "",
         f"{len(chosen)} Flughäfen, {len(aliases)} Diktat-Namen. DST: EU, US, AU, NZ "
         "oder – (keine Sommerzeit). *Angenähert* = Sommerzeitregel passt zu keinem "
         "Firmware-Typ, Fehltage in der Spalte Ort.", ""]
    by_region = defaultdict(list)
    for c in chosen:
        by_region[c["row"]["continent"]].append(c)
    for reg, title in REGIONS:
        items = sorted(by_region.get(reg, []), key=lambda c: (c["country"], c["code"]))
        if not items:
            continue
        L += [f"## {title}", "", "| Code | Ort | Land | Standard | DST | Diktat-Namen |",
              "|---|---|---|---|---|---|"]
        for c in items:
            city = safe_comment(c["row"]["municipality"] or c["row"]["name"]).replace("|", "/")
            note = c["note"].replace(" – ", " – *").rstrip() + "*" if c["note"] else ""
            dstname = DST_NAMES[c["typ"]] if c["typ"] else "–"
            L.append(f"| `{c['code']}` | {city}{note} | {safe_comment(c['country'])} | "
                     f"{utc_str(c['std'])} | {dstname} | {', '.join(names[c['code']]) or '–'} |")
        L.append("")
    return "\n".join(L)


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--md", type=Path, default=DEFAULT_OUT.with_name("Flughaefen.md"))
    ap.add_argument("--manual", type=Path, default=HERE / "manual.toml")
    ap.add_argument("--check", action="store_true", help="nur Bericht, nichts schreiben")
    ap.add_argument("--refresh", action="store_true", help="Rohdaten neu herunterladen")
    args = ap.parse_args()

    fetch(args.refresh)
    manual = tomllib.loads(args.manual.read_text(encoding="utf-8"))
    report = []
    chosen, aliases = build(manual, report)

    for line in report:
        print(line)
    types = defaultdict(int)
    for c in chosen:
        types[DST_NAMES[c["typ"]]] += 1
    print(f"\n{len(chosen)} Flughäfen ({dict(types)}), {len(aliases)} Städtenamen, "
          f"Rohdaten ~{len(chosen) * 16 + len(aliases) * 22} Byte")

    text = render(chosen, aliases, manual)
    if args.check:
        return
    args.out.write_text(text, encoding="utf-8", newline="\n")
    args.md.write_text(render_md(chosen, aliases), encoding="utf-8", newline="\n")
    print(f"geschrieben: {args.out}, {args.md}")


if __name__ == "__main__":
    main()
