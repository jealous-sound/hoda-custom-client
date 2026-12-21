#!/usr/bin/env python3
import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "data/hero_rarity.json"
CHARACTERS = ROOT / "client-additional-data/characters.json"
CUSTOM_HEROES = ROOT / "data/custom_heroes.json"
NEXUS_MAPS = ROOT / "data/nexus_maps.json"
PVP_RULES = ROOT / "data/pvp_rules.json"
CLI_DESCRIPTION = (
    "Check the hero rarity table: every hero has one row, Legendary stays under its cap, no character "
    "holds more than one Legendary form, the shipped catalog carries the same rarities, no reward "
    "from play hands out a Legendary, and every rarity a Nexus node rolls has a hero below Legendary "
    "shown at it, of the event's reward faction when it has one; a wisp event may roll Legendary wisps, an "
    "event with a hero reward pool rolls only obtainable heroes of that pool, Legendary included, and an event "
    "with its own hero list rolls only rarities a listed hero is shown at and may list any hero the game hands out."
)

RARITIES = ("Common", "Uncommon", "Rare", "Epic", "Legendary", "Mythic")
SUPPORTED_VERSION = 1
BORN_ONLY_RARITY = "Mythic"
CAPPED_RARITY = "Legendary"
MIN_FORMS_PER_CHARACTER = 2
UPGRADE_MATERIAL_GROUP = "Wisp"
GUARANTEED_LEGENDARY_VOUCHER = "bloodstone"
EVERY_FACTION = "All"
FACTIONS = ("White", "Red", "Blue", "Black")
DUAL_FACTION_SEPARATOR = "/"
WISP_REWARD_POOL = "wisps"


def catalog_heroes():
    heroes = json.loads(CHARACTERS.read_text(encoding="utf-8"))["characters"]
    heroes += json.loads(CUSTOM_HEROES.read_text(encoding="utf-8"))["characters"]
    return {hero["id"]: hero for hero in heroes}


def rarity_in_name(hero):
    words = re.findall(r"[A-Za-z]+", hero["name"])
    named = [word for word in words if word in RARITIES]
    return named[0] if named else None


def problems(table, catalog):
    found = []
    if table.get("version") != SUPPORTED_VERSION:
        found.append(f"version {table.get('version')!r}, want {SUPPORTED_VERSION}")
    rows = table.get("heroes", [])
    seen = collections.Counter(row.get("id") for row in rows)
    found += [f"{uid}: {count} rows" for uid, count in seen.items() if count > 1]
    found += [f"{uid}: not a hero in the catalog" for uid in seen if uid not in catalog]
    found += [f"{uid}: no row" for uid in catalog if uid not in seen]

    capped = 0
    legendary_forms = collections.Counter()
    forms = collections.Counter()
    for row in rows:
        hero = catalog.get(row.get("id"))
        if hero is None:
            continue
        uid, rarity = row["id"], row.get("rarity")
        if rarity not in RARITIES:
            found.append(f"{uid}: unknown rarity {rarity!r}")
            continue
        if not str(row.get("reason", "")).strip():
            found.append(f"{uid}: no reason")
        named_tier = rarity_in_name(hero)
        if named_tier and rarity != named_tier:
            found.append(f"{uid}: named {named_tier} but proposed {rarity}")
        if (rarity == BORN_ONLY_RARITY) != (hero["rarity"] == BORN_ONLY_RARITY):
            found.append(f"{uid}: {BORN_ONLY_RARITY} is only for heroes born {BORN_ONLY_RARITY}")
        if rarity == CAPPED_RARITY and not named_tier:
            capped += 1
        character = row.get("character")
        if character:
            forms[character] += 1
            legendary_forms[character] += rarity == CAPPED_RARITY

    cap = table.get("legendary_cap", 0)
    if capped > cap:
        found.append(f"{capped} {CAPPED_RARITY} heroes, cap is {cap}")
    found += [
        f"{character}: {count} {CAPPED_RARITY} forms, want at most one"
        for character, count in legendary_forms.items()
        if count > 1
    ]
    found += [
        f"{character}: a character key needs at least {MIN_FORMS_PER_CHARACTER} forms"
        for character, count in forms.items()
        if count < MIN_FORMS_PER_CHARACTER
    ]
    return found


def unapplied(table, catalog):
    return [
        f"{row['id']}: the catalog ships {catalog[row['id']]['rarity']}, the table says {row['rarity']}"
        for row in table.get("heroes", [])
        if row.get("id") in catalog and catalog[row["id"]]["rarity"] != row.get("rarity")
    ]


def prizes_in(node):
    if isinstance(node, dict):
        if "kind" in node and "id" in node:
            yield node
        for value in node.values():
            yield from prizes_in(value)
    elif isinstance(node, list):
        for value in node:
            yield from prizes_in(value)


def shown_rarity(hero):
    return hero.get("original_rarity") or hero["rarity"]


def hero_factions(hero):
    faction = hero.get("faction", "")
    return set(FACTIONS) if faction == EVERY_FACTION else set(faction.split(DUAL_FACTION_SEPARATOR))


def hero_reward_pool(hero):
    return hero.get("reward_pool", "")


def hero_reward_pools(catalog):
    return {hero_reward_pool(hero) for hero in catalog.values()} - {""}


def nexus_reward_rarities(catalog, faction=None):
    capped_rank = RARITIES.index(CAPPED_RARITY)
    return {
        RARITIES.index(shown_rarity(hero)) + 1
        for hero in catalog.values()
        if hero["rarity"] in RARITIES
        and RARITIES.index(hero["rarity"]) < capped_rank
        and not hero_reward_pool(hero)
        and (faction is None or faction in hero_factions(hero))
    }


def pool_reward_rarities(catalog, pool):
    return {
        RARITIES.index(shown_rarity(hero)) + 1
        for hero in catalog.values()
        if hero_reward_pool(hero) == pool and hero.get("obtainable") and hero["rarity"] != BORN_ONLY_RARITY
    }


def wisp_reward_rarities(catalog):
    return {
        RARITIES.index(shown_rarity(hero)) + 1
        for hero in catalog.values()
        if UPGRADE_MATERIAL_GROUP in hero.get("groups", []) and hero["rarity"] != BORN_ONLY_RARITY
    }


def nexus_event_problem(event, hero_pools):
    faction, pool = event.get("reward_faction"), event.get("reward_pool")
    if faction is not None and faction not in FACTIONS:
        return f"{event['id']}: the Nexus rewards heroes of an unknown faction {faction}"
    if pool is not None and pool != WISP_REWARD_POOL and pool not in hero_pools:
        return f"{event['id']}: the Nexus rewards from an unknown pool {pool}"
    if faction is not None and pool is not None:
        return f"{event['id']}: the Nexus rewards both the {faction} faction and the {pool} pool"
    if event.get("reward_heroes") and (faction is not None or pool is not None):
        return f"{event['id']}: the Nexus rewards both its own hero list and a faction or pool"
    return None


def handed_out(hero):
    return hero is not None and hero.get("obtainable", False) and hero["rarity"] != BORN_ONLY_RARITY


def listed_hero_problems(event, catalog):
    listed = event["reward_heroes"]
    found = [
        f"{event['id']}: the Nexus lists {uid} {count} times"
        for uid, count in collections.Counter(listed).items()
        if count > 1
    ]
    found += [
        f"{event['id']}: the Nexus lists {uid}, which is no hero the game hands out"
        for uid in dict.fromkeys(listed)
        if not handed_out(catalog.get(uid))
    ]
    return found


def listed_reward_rarities(event, catalog):
    return {
        RARITIES.index(shown_rarity(catalog[uid])) + 1
        for uid in event["reward_heroes"]
        if handed_out(catalog.get(uid))
    }


def play_reward_problems(nexus_maps, pvp_rules, catalog):
    found = []
    hero_pools = hero_reward_pools(catalog)
    for event in nexus_maps:
        problem = nexus_event_problem(event, hero_pools)
        if problem:
            found.append(problem)
            continue
        faction, pool = event.get("reward_faction"), event.get("reward_pool")
        if event.get("reward_heroes"):
            found += listed_hero_problems(event, catalog)
            givable, heroes = listed_reward_rarities(event, catalog), "hero on its own list"
        elif pool == WISP_REWARD_POOL:
            givable, heroes = wisp_reward_rarities(catalog), f"{UPGRADE_MATERIAL_GROUP} hero"
        elif pool is not None:
            givable, heroes = pool_reward_rarities(catalog, pool), f"obtainable {pool} hero"
        else:
            givable = nexus_reward_rarities(catalog, faction)
            heroes = f"{faction} hero below {CAPPED_RARITY}" if faction else f"hero below {CAPPED_RARITY}"
        for difficulty in event["difficulties"]:
            for node in difficulty["nodes"]:
                for number in sorted(set(node.get("reward_rarity", [])) - givable):
                    found.append(
                        f"{difficulty['id']} step {node['step']}: the Nexus rolls rarity {number}, "
                        f"and no {heroes} is shown at it"
                    )
    for prize in prizes_in(pvp_rules.get("events", {})):
        hero = catalog.get(prize["id"]) if prize["kind"] == "unit" else None
        if hero and hero["rarity"] == CAPPED_RARITY and UPGRADE_MATERIAL_GROUP not in hero.get("groups", []):
            found.append(f"{prize['id']}: a PvP prize hands out a {CAPPED_RARITY} hero")
        if prize["kind"] == "voucher" and prize["id"] == GUARANTEED_LEGENDARY_VOUCHER:
            found.append(f"a PvP prize hands out a {GUARANTEED_LEGENDARY_VOUCHER} voucher")
    return found


def shipped_play_reward_problems(catalog):
    nexus_maps = json.loads(NEXUS_MAPS.read_text(encoding="utf-8"))
    pvp_rules = json.loads(PVP_RULES.read_text(encoding="utf-8"))
    return play_reward_problems(nexus_maps, pvp_rules, catalog)


def summary(table):
    counts = collections.Counter(row["rarity"] for row in table["heroes"])
    return ", ".join(f"{rarity} {counts[rarity]}" for rarity in RARITIES)


def main():
    argparse.ArgumentParser(description=CLI_DESCRIPTION).parse_args()
    table = json.loads(TABLE.read_text(encoding="utf-8"))
    catalog = catalog_heroes()
    found = problems(table, catalog) or unapplied(table, catalog) or shipped_play_reward_problems(catalog)
    if found:
        for problem in found:
            print(f"hero rarity: {problem}", file=sys.stderr)
        return 1
    print(f"hero rarity ok: {summary(table)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
