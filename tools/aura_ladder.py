#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

import build_intrinsic_passives as intrinsic
import hero_retier

CLI_DESCRIPTION = (
    'Give every hero the number of aura lines its card rarity allows: apply data/aura_ladder.json to '
    'client-additional-data/characters.json, or check that the catalog and its localization keep to it'
)
ROOT = Path(__file__).resolve().parents[1]
TABLE = ROOT / 'data/aura_ladder.json'
CATALOG = ROOT / 'client-additional-data/characters.json'
CUSTOM_HEROES = ROOT / 'data/custom_heroes.json'
ENGLISH_HERO_TEXT = ROOT / 'data/localization/heroes/Loc_ENG_US.txt'
PROJECT_KEY_PREFIX = 'HODA_'
AURA_COLORS = ('green', 'red')
UNRANKED_RARITY = 'Mythic'
STARRED_RARITY = 'Legendary'
CATALOG_INDENT = 2


def aura_lines(text: str) -> list[str]:
    text = re.sub(r'\bvs\.', 'vs', text or '', flags=re.I)
    return [line for color in AURA_COLORS for line in intrinsic._colored_sentences(text, color)]


def shown_rarity(row: dict) -> str:
    return row.get(hero_retier.ORIGINAL_RARITY_FIELD) or row['rarity']


def ranked(row: dict) -> bool:
    return bool(row.get('obtainable')) and shown_rarity(row) != UNRANKED_RARITY and hero_retier.fights_as_a_hero(row)


def rule_for(row: dict, rules: list[dict]) -> dict | None:
    rarity = shown_rarity(row)
    for rule in rules:
        if rule['rarity'] == rarity and rule.get('stars', row.get('stars', 0)) == row.get('stars', 0):
            return rule
    return None


def rule_problem(row: dict, rules: list[dict]) -> str | None:
    rule = rule_for(row, rules)
    if rule is None:
        return f'{row["id"]}: no aura rule for {shown_rarity(row)} {row.get("stars", 0)}-star'
    count = len(aura_lines(row.get('equipped_rune_text', '')))
    if count < rule.get('min', 0) or count > rule.get('max', count):
        bounds = f'{rule.get("min", 0)}-{rule["max"]}' if 'max' in rule else f'at least {rule.get("min", 0)}'
        return f'{row["id"]}: {count} aura lines, {shown_rarity(row)} {row.get("stars", 0)}-star allows {bounds}'
    return None


def project_texts(path: Path) -> dict[str, str]:
    texts = {}
    for line in path.read_text(encoding='utf-8-sig').splitlines():
        key, separator, value = line.partition('|')
        if separator:
            texts[key.upper()] = value
    return texts


def project_key(aura: str) -> str:
    return PROJECT_KEY_PREFIX + aura.upper()


def apply(rows: list[dict], heroes: list[dict], english: dict[str, str]) -> list[dict]:
    auras = {hero['id']: hero['aura'] for hero in heroes}
    applied = []
    for row in rows:
        aura = auras.get(row['id'])
        if aura is None:
            applied.append(row)
            continue
        text = english.get(project_key(aura))
        if text is None:
            raise SystemExit(f'{ENGLISH_HERO_TEXT.relative_to(ROOT)} has no {project_key(aura)} for {row["id"]}')
        applied.append({**row, 'equipped_rune': aura, 'equipped_rune_text': text})
    return applied


def line_problems(hero: dict, text: str) -> list[str]:
    lines = {line.casefold() for line in aura_lines(text)}
    problems = []
    for added in hero.get('added', []):
        if aura_lines(added['line'])[0].casefold() not in lines:
            problems.append(f'{hero["id"]}: added line missing from its text: {added["line"]}')
    for dropped in hero.get('dropped', []):
        if aura_lines(dropped)[0].casefold() in lines:
            problems.append(f'{hero["id"]}: dropped line still in its text: {dropped}')
    return problems


def problems(rows: list[dict], table: dict, english: dict[str, str]) -> list[str]:
    by_id = {row['id']: row for row in rows}
    found = []
    for hero in table['heroes']:
        row = by_id.get(hero['id'])
        if row is None:
            found.append(f'{hero["id"]}: not in the catalog')
            continue
        if row['equipped_rune'] != hero['aura']:
            found.append(f'{hero["id"]}: wears {row["equipped_rune"]}, not {hero["aura"]}')
        found.extend(line_problems(hero, english.get(project_key(hero['aura']), '')))
    found.extend(problem for row in rows if ranked(row) and (problem := rule_problem(row, table['rules'])))
    return found


def load_table() -> dict:
    return json.loads(TABLE.read_text(encoding='utf-8'))


def english_auras() -> dict[str, tuple[str, str]]:
    english = project_texts(ENGLISH_HERO_TEXT)
    return {hero['id']: (hero['aura'], english.get(project_key(hero['aura']), '')) for hero in load_table()['heroes']}


def apply_to_rows(rows: list[dict]) -> list[dict]:
    return apply(rows, load_table()['heroes'], project_texts(ENGLISH_HERO_TEXT))


def catalog_text(document: dict) -> str:
    return json.dumps(document, indent=CATALOG_INDENT, ensure_ascii=False)


def main() -> int:
    parser = argparse.ArgumentParser(description=CLI_DESCRIPTION)
    parser.add_argument('--check', action='store_true', help='fail when the catalog or a hero aura breaks the table')
    args = parser.parse_args()
    table = load_table()
    english = project_texts(ENGLISH_HERO_TEXT)
    document = json.loads(CATALOG.read_text(encoding='utf-8'))
    document['characters'] = apply(document['characters'], table['heroes'], english)
    text = catalog_text(document)
    custom = json.loads(CUSTOM_HEROES.read_text(encoding='utf-8'))['characters']
    found = problems(document['characters'] + custom, table, english)
    if args.check and CATALOG.read_text(encoding='utf-8') != text:
        found.insert(0, f'{CATALOG.relative_to(ROOT)} is out of date; run tools/aura_ladder.py')
    if not args.check:
        CATALOG.write_text(text, encoding='utf-8')
    for problem in found:
        print(problem, file=sys.stderr)
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main())
