"""Every ability the Gen 4 and Gen 5-7 packs can give, with its status in this game and the Pokemon that have it (0.9.7).

  python tools/n3ds/ability_status.py --gen57 <Gen 5-7 pack> [--gen4 <Gen 4 pack>] --md docs/GEN57_ABILITIES.md --txt <out.txt>

Status sources (no game data is written, only names and numbers that are public facts):
  - Gen 5-7 abilities (124-233): tools/n3ds/gen57_abilities.py TABLE (full / partial) plus the ones whose effect is the port's own code
    (games/xd/src/gen57_pack.cpp PortCodeAbility: the battle forms, Heavy / Light Metal, Turboblaze / Teravolt) and the ally-only ones;
  - Gen 4 abilities (76-123 in XD's numbers): games/xd/src/gen4_ability_effects.cpp (all built with the Gen 4 rules; Honey Gather has no battle effect);
  - Gen 1-3 abilities (1-77): the game's own.
Which Pokemon: the pack's report.json (Gen 5-7 species: first, second, hidden), forms_report.json (form rows), battle/hidden_abilities.json (hidden
abilities of the older species by National Dex number) and the Gen 4 pack's species rows. Abilities are counted in the later games' numbers
(76 Air Lock, 77 Tangled Feet; XD swaps those two).
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen57_abilities as GA

NAMES = """Stench|Drizzle|Speed Boost|Battle Armor|Sturdy|Damp|Limber|Sand Veil|Static|Volt Absorb|Water Absorb|Oblivious|Cloud Nine|Compound Eyes|Insomnia|
Color Change|Immunity|Flash Fire|Shield Dust|Own Tempo|Suction Cups|Intimidate|Shadow Tag|Rough Skin|Wonder Guard|Levitate|Effect Spore|Synchronize|Clear Body|
Natural Cure|Lightning Rod|Serene Grace|Swift Swim|Chlorophyll|Illuminate|Trace|Huge Power|Poison Point|Inner Focus|Magma Armor|Water Veil|Magnet Pull|Soundproof|
Rain Dish|Sand Stream|Pressure|Thick Fat|Early Bird|Flame Body|Run Away|Keen Eye|Hyper Cutter|Pickup|Truant|Hustle|Cute Charm|Plus|Minus|Forecast|Sticky Hold|
Shed Skin|Guts|Marvel Scale|Liquid Ooze|Overgrow|Blaze|Torrent|Swarm|Rock Head|Drought|Arena Trap|Vital Spirit|White Smoke|Pure Power|Shell Armor|Air Lock|
Tangled Feet|Motor Drive|Rivalry|Steadfast|Snow Cloak|Gluttony|Anger Point|Unburden|Heatproof|Simple|Dry Skin|Download|Iron Fist|Poison Heal|Adaptability|
Skill Link|Hydration|Solar Power|Quick Feet|Normalize|Sniper|Magic Guard|No Guard|Stall|Technician|Leaf Guard|Klutz|Mold Breaker|Super Luck|Aftermath|
Anticipation|Forewarn|Unaware|Tinted Lens|Filter|Slow Start|Scrappy|Storm Drain|Ice Body|Solid Rock|Snow Warning|Honey Gather|Frisk|Reckless|Multitype|
Flower Gift|Bad Dreams|Pickpocket|Sheer Force|Contrary|Unnerve|Defiant|Defeatist|Cursed Body|Healer|Friend Guard|Weak Armor|Heavy Metal|Light Metal|Multiscale|
Toxic Boost|Flare Boost|Harvest|Telepathy|Moody|Overcoat|Poison Touch|Regenerator|Big Pecks|Sand Rush|Wonder Skin|Analytic|Illusion|Imposter|Infiltrator|
Mummy|Moxie|Justified|Rattled|Magic Bounce|Sap Sipper|Prankster|Sand Force|Iron Barbs|Zen Mode|Victory Star|Turboblaze|Teravolt|Aroma Veil|Flower Veil|
Cheek Pouch|Protean|Fur Coat|Magician|Bulletproof|Competitive|Strong Jaw|Refrigerate|Sweet Veil|Stance Change|Gale Wings|Mega Launcher|Grass Pelt|Symbiosis|
Tough Claws|Pixilate|Gooey|Aerilate|Parental Bond|Dark Aura|Fairy Aura|Aura Break|Primordial Sea|Desolate Land|Delta Stream|Stamina|Wimp Out|Emergency Exit|
Water Compaction|Merciless|Shields Down|Stakeout|Water Bubble|Steelworker|Berserk|Slush Rush|Long Reach|Liquid Voice|Triage|Galvanize|Surge Surfer|Schooling|
Disguise|Battle Bond|Power Construct|Corrosion|Comatose|Queenly Majesty|Innards Out|Dancer|Battery|Fluffy|Dazzling|Soul-Heart|Tangling Hair|Receiver|
Power of Alchemy|Beast Boost|RKS System|Electric Surge|Psychic Surge|Misty Surge|Grassy Surge|Full Metal Body|Shadow Shield|Prism Armor|Neuroforce"""
NAME = {i + 1: n.strip() for i, n in enumerate(NAMES.replace('\n', '').split('|'))}
assert NAME[233] == 'Neuroforce' and NAME[124] == 'Pickpocket' and NAME[163] == 'Turboblaze'


PORT_CODE = {
    134: ('partial', "doubles the weight for Heavy Slam / Heat Crash and for Low Kick / Grass Knot aimed at it (mod_battle.cpp WeightOf / PortXD_LowKickWeight, 0.9.7); the trainer AI's damage guess for Low Kick still uses the plain weight"),
    135: ('partial', "halves the weight for Heavy Slam / Heat Crash and for Low Kick / Grass Knot aimed at it"),
    163: ('full', "Mold Breaker's effect (the foe's ability is ignored; with the Gen 4 rules, which every Gen 5-7 rule set includes) + its entry words (0.9.7)"),
    164: ('full', "Mold Breaker's effect (the foe's ability is ignored; with the Gen 4 rules, which every Gen 5-7 rule set includes) + its entry words (0.9.7)"),
}
ALLY_ONLY = {131, 132, 140, 165, 166, 180, 217, 222, 223}
MISSING = {
    233: "no Pokemon has it here: Ultra Necrozma (its only owner) is a battle-only form the pack does not make (Ultra Burst needs Z-moves)",
}
GEN4_NOTES = {118: ('none', 'no battle effect in the games either (it finds Honey after battle); the item part is not built')}


def status_of(aid):
    if aid <= 77:
        return 'built', "the game's own (Gen 3)"
    if aid <= 123:
        if aid in GEN4_NOTES:
            return GEN4_NOTES[aid]
        return 'built', 'Gen 4 rules (gen4_ability_effects.cpp / gen4_moves.cpp)'
    if aid in MISSING:
        return 'missing', MISSING[aid]
    if aid in ALLY_ONLY:
        return 'ally only', 'acts only on an ally: nothing to do in single battles (as in the games; double battles have no ally abilities built)'
    if aid in PORT_CODE:
        s, n = PORT_CODE[aid]
        return ('built' if s == 'full' else 'partial'), n
    if aid in GA.TABLE:
        _, _, s, n = GA.TABLE[aid]
        return ('built' if s == 'full' else 'partial'), n
    return 'missing', 'no entry'


def xd_to_later(a):
    return {76: 77, 77: 76}.get(a, a)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--gen57', required=True)
    ap.add_argument('--gen4')
    ap.add_argument('--md')
    ap.add_argument('--txt')
    ap.add_argument('--moves-md')
    a = ap.parse_args()
    dex = []
    for line in open(os.path.join(HERE, 'dexnames.txt'), encoding='utf-8'):
        dex += line.split()
    owners = {}

    def add(aid, who):
        if aid:
            owners.setdefault(aid, [])
            if who not in owners[aid]:
                owners[aid].append(who)

    for r in json.load(open(os.path.join(a.gen57, 'report.json'), encoding='utf-8')):
        ab = r['abilities']
        for k, aid in enumerate(ab):
            if k == 2 and aid in ab[:2]:
                continue
            add(aid, r['name'] + (' (hidden)' if k == 2 else ''))
    fr = os.path.join(a.gen57, 'forms_report.json')
    if os.path.exists(fr):
        for r in json.load(open(fr, encoding='utf-8')):
            ab = r.get('abilities') or []
            for k, aid in enumerate(ab):
                if k == 2 and aid in ab[:2]:
                    continue
                add(aid, r['key'] + (' (hidden)' if k == 2 else ''))
    hp = os.path.join(a.gen57, 'battle', 'hidden_abilities.json')
    if os.path.exists(hp):
        for nat, aid in json.load(open(hp, encoding='utf-8'))['hidden_abilities'].items():
            n = int(nat)
            add(aid, (dex[n - 1] if n <= len(dex) else '#%d' % n) + ' (hidden)')
    if a.gen4:
        sp = json.load(open(os.path.join(a.gen4, 'data', '02_species.json'), encoding='utf-8'))['add']['pokemon']
        for name, row in sp.items():
            for aid in row.get('tokuseiDataId', []):
                add(xd_to_later(aid), name)
    ids = sorted(set(owners) | set(range(124, 234)))
    ids = [i for i in ids if i >= 76]
    rows = []
    for aid in ids:
        s, note = status_of(aid)
        who = owners.get(aid, [])
        rows.append((aid, NAME.get(aid, '#%d' % aid), s, note, who))
    counts = {}
    for r in rows:
        counts[r[2]] = counts.get(r[2], 0) + 1
    if a.txt:
        with open(a.txt, 'w', encoding='utf-8') as f:
            f.write('abilities of the Gen 4 / Gen 5-7 packs (later games\' numbers): ' + ', '.join('%s %d' % kv for kv in sorted(counts.items())) + '\n')
            for aid, name, s, note, who in rows:
                f.write('%d\t%s\t%s\t%s\t%d Pokemon: %s\n' % (aid, name, s, note, len(who), ', '.join(who)))
    if a.md:
        out = ['# Abilities of the Gen 4 and Gen 5-7 packs: what works (0.9.7)', '',
               'Generated by `tools/n3ds/ability_status.py` from the test packs (the Pokemon are the packs\' own; do not edit by hand, run the tool again).',
               'Every ability a Pokemon of the Gen 4 pack or the Gen 5-7 pack can have, in the later games\' numbers (XD swaps 76 Air Lock / 77 Tangled Feet).',
               '**built** = works as in the mainline games in the single battles XD has; **partial** = works with the limit in the note; **ally only** = does',
               'nothing in a single battle, as in the games; **missing** = no effect; **none** = no battle effect in the games either.',
               'Gen 1-3 abilities (1-75) are the game\'s own and are not listed. What the summary and the save editor say: the ability\'s own words when it is',
               'built / partial (games/xd/src/gen57_pack.cpp `Implemented`), "Works in double battles only." for the ally-only ones,',
               '"Its effect isn\'t in the game yet." for a missing one with a Gen 5-7 rule set, "No effect with the XD rules." with the rules off.', '',
               'Totals: ' + ', '.join('%s %d' % kv for kv in sorted(counts.items())), '',
               '| No. | Ability | Status | Note | Pokemon |', '|---|---|---|---|---|']
        for aid, name, s, note, who in rows:
            w = ', '.join(who[:12]) + (' and %d more' % (len(who) - 12) if len(who) > 12 else '')
            out.append('| %d | %s | %s | %s | %s |' % (aid, name, s, note.replace('|', '/'), w or '(none)'))
        open(a.md, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
    print(counts)
    if a.moves_md:
        write_moves(a, dex)


GEN4_MOVES = """## Gen 4 pack (113 moves, docs/GEN4.md 13.11)

All 113 move rows of the Gen 4 pack work: 57 are plain data (a hit, a stat change, a status: the game's own scripts), 55 have port code
(`games/xd/src/gen4_moves.cpp`; Trick Room, U-turn, Stealth Rock, Tailwind, Healing Wish, Copycat, Me First, Pluck ...), and Judgment takes the type of the
held Plate (0.8.0). No Gen 4 move "does nothing" any more (the 29 class-d placeholders of 2026-11-12 were all built by 2026-11-13). Known limits, from GEN4.md:
Fling has power 10 for a berry and 30 for any other item and no item effects; Natural Gift uses Diamond / Pearl's berry table over XD's berries; Last Resort's
success case was not run in a test. All of them need the Gen 4 rules (every Gen 5-7 rule set includes them); without the rules the moves keep XD-style stand-ins.
"""


def write_moves(a, dex):
    rep = json.load(open(os.path.join(a.gen57, 'moves_report.json'), encoding='utf-8'))
    users = {}
    for r in json.load(open(os.path.join(a.gen57, 'report.json'), encoding='utf-8')):
        for _lv, mv in r.get('moves', []):
            users.setdefault(mv, set()).add(r['name'])
    tp = os.path.join(a.gen57, 'taught.txt')
    if os.path.exists(tp):
        for line in open(tp, encoding='utf-8'):
            p = line.split()
            if len(p) > 2 and p[0] == 'taught':
                for mv in p[2:]:
                    if mv.isdigit():
                        users.setdefault(int(mv), set()).add(p[1])
    zmove = lambda m: any('Z-move' in n for n in m['notes'])
    real = [m for m in rep if not zmove(m)]
    z = [m for m in rep if zmove(m)]
    word = {'full': 'built', 'partial': 'partial', 'damage only': 'damage only', 'name only': 'does nothing'}
    counts = {}
    for m in real:
        counts[word[m['status']]] = counts.get(word[m['status']], 0) + 1
    out = ['# Moves of the Gen 4 and Gen 5-7 packs: what works (0.9.7)', '',
           'Generated by `tools/n3ds/ability_status.py --moves-md` from the test packs (statuses: the Gen 5-7 pack\'s moves_report.json, made by the converter from',
           '`tools/n3ds/gen57_moves.py` / `gen57_move_plan.py`; Gen 4: docs/GEN4.md). The abilities: [GEN57_ABILITIES.md](GEN57_ABILITIES.md).', '',
           '**Totals.** Gen 4 pack: 113 moves, all built (a few with small limits, below). Gen 5-7 pack: %d moves (%d Z-moves left aside: rows only, no Z-crystals in this game): %s.'
           % (len(rep), len(z), ', '.join('%s %d' % kv for kv in sorted(counts.items()))), '',
           '**built** = as in the mainline games in single battles; **partial** = works with the limit in the note; **damage only** = hits with its power and type but',
           'its extra effect is missing; **does nothing** = the move exists (so numbers stay stable) but has no effect. "Learnt by" = species of the pack that learn it',
           'by level or are taught it (TM / tutor lists); the most learnt ones first: the order to fix them in.', '', GEN4_MOVES,
           '## Gen 5-7 pack: moves that are not fully built', '', '| Move | Status | Learnt by | Note |', '|---|---|---|---|']
    rest = [m for m in real if m['status'] != 'full']
    rest.sort(key=lambda m: (-len(users.get(m['id'], ())), m['name']))
    for m in rest:
        out.append('| %s | %s | %d | %s |' % (m['name'], word[m['status']], len(users.get(m['id'], ())), '; '.join(m['notes']).replace('|', '/') or '-'))
    out += ['', 'Z-moves (rows only): ' + ', '.join(sorted({m['name'].replace(' (2)', '') for m in z})) + '.', '']
    open(a.moves_md, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
    print('moves', counts, 'z', len(z))


if __name__ == '__main__':
    main()
