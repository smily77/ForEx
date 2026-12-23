#!/usr/bin/env python3
"""Schreibt dst_expected.h: Sommerzeit-Umstellungen aus der tz-Datenbank.

Sollwerte für test_dst.cpp, unabhängig von der Firmware-Logik.
Aufruf (aus diesem Ordner):  python -P gen_dst_expected.py
Benötigt: Python >= 3.9 mit tzdata.
"""

import datetime as dt
import importlib.metadata as md
from pathlib import Path
from zoneinfo import ZoneInfo

YEARS = range(2026, 2046)
# (Zone, Firmware-Typ) – je Typ mehrere Offsets, damit die Ortszeitregel
# und nicht zufällig eine UTC-Stunde geprüft wird.
ZONES = [
    ("Europe/London", 1), ("Europe/Zurich", 1), ("Europe/Helsinki", 1),
    ("America/New_York", 2), ("America/Chicago", 2), ("America/Denver", 2),
    ("America/Los_Angeles", 2), ("America/Anchorage", 2), ("America/Halifax", 2),
    ("Pacific/Honolulu", 0), ("America/Phoenix", 0),
    ("Australia/Sydney", 3), ("Australia/Adelaide", 3), ("Australia/Hobart", 3),
    ("Pacific/Auckland", 4),
]


def transitions(name):
    zi = ZoneInfo(name)
    utc = dt.timezone.utc
    t = dt.datetime(YEARS.start, 1, 1, tzinfo=utc)
    stop = dt.datetime(YEARS.stop, 1, 1, tzinfo=utc)
    off = lambda x: int(x.astimezone(zi).utcoffset().total_seconds())
    first = off(t)
    out, prev = [], first
    while t < stop:
        nxt = t + dt.timedelta(hours=1)
        if off(nxt) != prev:
            u = t
            while off(u) == prev:          # minutengenau
                u += dt.timedelta(minutes=1)
            out.append((int(u.timestamp()), off(u)))
            prev = off(u)
        t = nxt
    return first, out


def main():
    L = ["// GENERIERT von gen_dst_expected.py – nicht von Hand ändern.",
         f"// tzdata {md.version('tzdata')}, Jahre {YEARS.start}–{YEARS.stop - 1}.",
         "#pragma once", "",
         "struct DstTransition { int64_t utc; int32_t offset; };",
         "struct DstZone { const char* name; uint8_t type; int32_t firstOffset;",
         "                 const DstTransition* tr; int n; };", ""]
    zones = []
    for i, (name, typ) in enumerate(ZONES):
        first, tr = transitions(name)
        L.append(f"static const DstTransition TR{i}[] = {{")
        L += [f"  {{{u}, {o}}}," for u, o in tr] or ["  {0, 0},"]
        L.append("};")
        zones.append(f'  {{"{name}", {typ}, {first}, TR{i}, {len(tr)}}},')
    L += ["", "static const DstZone DST_ZONES[] = {"] + zones + ["};",
          f"static const int64_t DST_RANGE_START = {int(dt.datetime(YEARS.start, 1, 1, tzinfo=dt.timezone.utc).timestamp())};",
          f"static const int64_t DST_RANGE_END   = {int(dt.datetime(YEARS.stop, 1, 1, tzinfo=dt.timezone.utc).timestamp())};", ""]
    Path(__file__).with_name("dst_expected.h").write_text("\n".join(L), encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
