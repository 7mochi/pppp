#!/usr/bin/env python3

from __future__ import annotations

import json
import os
import subprocess
import xml.etree.ElementTree as ElementTree

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(os.path.dirname(HERE))
REFERENCE = os.path.join(PROJECT, "reference")
REFERENCE_DLL = os.path.join(REFERENCE, "bin", "Release", "net10.0", "Reference.dll")
REFERENCE_CSPROJ = os.path.join(REFERENCE, "Reference.csproj")

PARITY_JSON = os.path.join(HERE, "parity.json")

MODE_NAMES = {0: "osu", 1: "taiko", 2: "catch", 3: "mania"}

SCORE_FIELDS = {
    "osu": [("great", "count_great", "int"), ("ok", "count_ok", "int"), ("meh", "count_meh", "int"),
            ("miss", "count_miss", "int"), ("combo", "max_combo", "int"),
            ("legacy_total_score", "legacy_total_score", "int"), ("accuracy", "accuracy", "double")],
    "taiko": [("great", "count_great", "int"), ("ok", "count_ok", "int"), ("miss", "count_miss", "int"),
              ("combo", "max_combo", "int")],
    "catch": [("fruits", "count_great", "int"), ("droplets", "count_large_tick_hit", "int"),
              ("tiny_droplets", "count_small_tick_hit", "int"),
              ("tiny_misses", "count_small_tick_miss", "int"), ("miss", "count_miss", "int"),
              ("combo", "max_combo", "int")],
    "mania": [("perfect", "count_perfect", "int"), ("great", "count_great", "int"),
              ("good", "count_good", "int"), ("ok", "count_ok", "int"), ("meh", "count_meh", "int"),
              ("miss", "count_miss", "int"), ("combo", "max_combo", "int")],
}

_built = False


def reference_version():
    root = ElementTree.parse(REFERENCE_CSPROJ).getroot()
    node = root.find(".//UpstreamCommit")
    if node is None or not node.text:
        raise SystemExit("Reference.csproj doesn't pin UpstreamCommit")
    pin = node.text.strip()
    osu = os.path.join(REFERENCE, "upstream")
    try:
        actual = subprocess.run(
            ["git", "-C", osu, "rev-parse", "HEAD"],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            universal_newlines=True,
            check=True,
        ).stdout.strip()
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(
            "cannot read the commit of %s; check out ppy/osu pp-dev %s" % (osu, pin)
        ) from error
    if actual != pin:
        raise SystemExit("%s is at %s, expected pp-dev %s" % (osu, actual, pin))
    return pin


def dotnet(arguments):
    environment = dict(os.environ, DOTNET_ROLL_FORWARD="Major")
    return subprocess.run(
        ["dotnet"] + arguments,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        universal_newlines=True,
        check=True,
        env=environment,
    ).stdout


def run_reference():
    global _built
    if not _built:
        dotnet(["build", "-c", "Release", REFERENCE])
        _built = True

    return json.loads(dotnet([REFERENCE_DLL, "--parity"]))


def score_value(row, key):
    value = row["score"].get(key)
    if value is not None:
        return str(value)
    return "-1" if key == "accuracy" else "0"


def mods_spec(mods):
    return ",".join(mod if isinstance(mod, str)
                    else mod["acronym"] + "".join(":%s=%s" % (key, value) for key, value in mod["settings"].items())
                    for mod in mods)


def ordered(entries, values):
    return {entry["name"]: values.get(entry["name"]) for entry in entries}


def score(mode, row):
    out = {}
    for name, key, ctype in SCORE_FIELDS[mode]:
        value = score_value(row, key)
        out[name] = int(value.split(".")[0]) if ctype == "int" else float(value)
    return out


def tables(schema, rows):
    decode = [{"map": row["map"].lstrip("/"), "decode": ordered(schema["decode"], row["decode"])}
              for row in rows]
    difficulty = {}
    performance = {}
    for mode_id, mode in MODE_NAMES.items():
        difficulty[mode] = []
        performance[mode] = []
        for row in rows:
            if row["ruleset"] != mode_id:
                continue
            case = {"name": row["case"], "map": row["map"].lstrip("/"), "mods": mods_spec(row["mods"])}
            difficulty[mode].append(dict(case, attributes=ordered(schema["difficulty"][str(mode_id)],
                                                                  row["difficulty"])))
            if "performance" in row:
                performance[mode].append(dict(case, score=score(mode, row),
                                              attributes=ordered(schema["performance"][str(mode_id)],
                                                                 row["performance"])))
    return {"version": reference_version(), "decode": decode, "difficulty": difficulty,
            "performance": performance}


def main():
    data = run_reference()
    with open(PARITY_JSON, "w") as out:
        json.dump(tables(data["schema"], data["rows"]), out, indent=2)
        out.write("\n")


if __name__ == "__main__":
    main()
