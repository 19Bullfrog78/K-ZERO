#!/usr/bin/env python3
# K-Zero (K-036): le prove del sanitizer divise in parti che girano insieme nel controllo GitHub, e la verifica che le parti,
# insieme, abbiano eseguito tutte le prove. Cambia solo DOVE gira una prova, mai SE gira: il lavoro finale "sanitizer"
# controlla che l'unione delle prove eseguite e passate sia esattamente l'elenco completo (ctest -N).
#
# Uso:
#   parti_delle_prove.py parte <elenco.json> <numero delle parti> <parte, da 1>  > prove.txt
#       elenco.json = `ctest --show-only=json-v1`; scrive l'argomento per `ctest -I` (numeri delle prove della parte).
#   parti_delle_prove.py verifica <numero delle parti> <cartella>
#       la cartella ha, per ogni parte k, sanitizer-parte-k/elenco.json e sanitizer-parte-k/esito.xml (`ctest --output-junit`;
#       i file che il controllo GitHub scarica dalle parti): esce con 1 se
#       manca una parte, se gli elenchi completi delle parti non sono uguali, se una prova dell'elenco non e' stata
#       eseguita e passata in nessuna parte, o se una parte ha eseguito una prova che non e' nell'elenco o ne ha fallita una.
#
# La divisione: le prove legate da una preparazione (FIXTURES_SETUP / FIXTURES_REQUIRED) formano un gruppo, che sta tutto in una
# parte (cosi' nessuna preparazione gira due volte); i gruppi, nell'ordine in cui sono registrati, vanno alle parti a giro.
# Solo la libreria standard di Python.
import json
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


def prove(elenco):
    with open(elenco, encoding="utf-8") as f:
        return json.load(f)["tests"]


def gruppi(tests):
    padre = list(range(len(tests)))

    def radice(i):
        while padre[i] != i:
            padre[i] = padre[padre[i]]
            i = padre[i]
        return i

    primo = {}
    for i, t in enumerate(tests):
        for p in t.get("properties", []):
            if p["name"] in ("FIXTURES_SETUP", "FIXTURES_REQUIRED", "FIXTURES_CLEANUP"):
                for nome in p["value"]:
                    if nome in primo:
                        padre[radice(i)] = radice(primo[nome])
                    else:
                        primo[nome] = i
    per_radice = {}
    for i in range(len(tests)):
        per_radice.setdefault(radice(i), []).append(i)
    return sorted(per_radice.values(), key=lambda g: g[0])


def parte(elenco, n, k):
    tests = prove(elenco)
    if not 1 <= k <= n:
        sys.exit(f"parte {k} fuori da 1..{n}")
    scelti = []
    for j, g in enumerate(gruppi(tests)):
        if j % n == k - 1:
            scelti.extend(g)
    scelti.sort()
    if not scelti:
        sys.exit(f"la parte {k} di {n} non ha prove")
    # ctest -I Start,End,Stride,numero,numero...: con 0,0,0 solo i numeri elencati (numerati da 1, nell'ordine dell'elenco).
    print("0,0,0," + ",".join(str(i + 1) for i in scelti))


def esiti(xml):
    out = {}
    for c in ET.parse(xml).getroot().iter("testcase"):
        passata = c.get("status") == "run" and c.find("failure") is None and c.find("error") is None
        out[c.get("name")] = passata
    return out


def verifica(n, cartella):
    male = []
    completo = None
    passate = {}
    for k in range(1, n + 1):
        d = Path(cartella) / f"sanitizer-parte-{k}"
        if not (d / "elenco.json").is_file() or not (d / "esito.xml").is_file():
            male.append(f"parte {k}: mancano l'elenco o l'esito (parte non finita, annullata o non partita)")
            continue
        nomi = [t["name"] for t in prove(d / "elenco.json")]
        if len(set(nomi)) != len(nomi):
            male.append(f"parte {k}: nomi di prove ripetuti nell'elenco")
        if completo is None:
            completo = nomi
        elif nomi != completo:
            male.append(f"parte {k}: l'elenco completo e' diverso da quello della parte 1")
        insieme = set(nomi)
        for nome, ok in esiti(d / "esito.xml").items():
            if nome not in insieme:
                male.append(f"parte {k}: {nome} non e' nell'elenco completo")
            if not ok:
                male.append(f"parte {k}: {nome} non e' passata")
            passate[nome] = passate.get(nome, False) or ok
    if completo is not None:
        for nome in completo:
            if not passate.get(nome, False):
                male.append(f"{nome}: non eseguita o non passata in nessuna parte")
        print(f"elenco completo: {len(completo)} prove; eseguite e passate: {sum(1 for x in completo if passate.get(x))}")
    for m in male:
        print("ERRORE: " + m)
    sys.exit(1 if male or completo is None else 0)


if __name__ == "__main__":
    a = sys.argv[1:]
    if len(a) == 4 and a[0] == "parte":
        parte(a[1], int(a[2]), int(a[3]))
    elif len(a) == 3 and a[0] == "verifica":
        verifica(int(a[1]), a[2])
    else:
        sys.exit(__doc__ if __doc__ else "uso: parti_delle_prove.py parte|verifica ...")
