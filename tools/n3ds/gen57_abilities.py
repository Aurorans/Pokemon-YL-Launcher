"""The Gen 5-7 abilities (USUM ids 124..232) as battle effects for the Gen 5-7 pack (docs/GEN57_MOVES.md).

  defs, report = build_all(u)    -> battle/abilities.json's "abilities" part, and one report line per ability

The numbers are the games' own ability numbers (the pack's species rows use them); what each does is written here as the building blocks
of docs/modding/battle-effects.md (events, damage factors, absorb, acts_as, conversion, auras...). The mechanics are public facts (Bulbapedia
/ Serebii: numbers of Generation 7); an ability that has no entry here has its name and words only and says so ("no effect in this game yet").
STATUS: 'full' = as the mainline games in the single battles XD has; 'partial' = built with the named limit; the rest have no entry.
"""

BITE = ['Bite', 'Crunch', 'Fire Fang', 'Ice Fang', 'Thunder Fang', 'Poison Fang', 'Psychic Fangs', 'Hyper Fang']
PULSE = ['Aura Sphere', 'Dark Pulse', 'Dragon Pulse', 'Heal Pulse', 'Origin Pulse', 'Water Pulse']
BALL = ['Acid Spray', 'Aura Sphere', 'Barrage', 'Bullet Seed', 'Egg Bomb', 'Electro Ball', 'Energy Ball', 'Focus Blast', 'Gyro Ball', 'Ice Ball',
        'Magnet Bomb', 'Mist Ball', 'Mud Bomb', 'Octazooka', 'Rock Wrecker', 'Searing Shot', 'Seed Bomb', 'Shadow Ball', 'Sludge Bomb',
        'Weather Ball', 'Zap Cannon', 'Pollen Puff']
POWDER = ['Cotton Spore', 'Magic Powder', 'Poison Powder', 'Powder', 'Rage Powder', 'Sleep Powder', 'Spore', 'Stun Spore']
HEALING = ['Recover', 'Softboiled', 'Roost', 'Heal Order', 'Moonlight', 'Morning Sun', 'Synthesis', 'Milk Drink', 'Slack Off', 'Shore Up', 'Heal Pulse',
           'Floral Healing', 'Absorb', 'Mega Drain', 'Giga Drain', 'Leech Life', 'Dream Eater', 'Drain Punch', 'Horn Leech', 'Parabolic Charge',
           'Draining Kiss', 'Oblivion Wing']


def st(stat, stages, target='user', **k):
    d = {'stat': stat, 'stages': stages}
    if target != 'user':
        d['target'] = target
    d.update(k)
    return d



NORMAL, FLYING, WATER, ELECTRIC, ICE, DARK, FAIRY = 0, 2, 11, 13, 15, 17, 18


def ate(type_from, type_to):
    return {'convert': [{'from': type_from, 'to': type_to, 'mult': 1.2}]}



TABLE = {
    124: ('Pickpocket', {'contact': [{'steal_item': True}]}, 'full', ''),
    170: ('Magician', {'hit_dealt': [{'steal_item': True}]}, 'full', ''),
    125: ('Sheer Force', {'remove_secondary': True, 'damage_dealt': [{'when': 'move_has_secondary', 'mult': 1.3}]}, 'full', ''),
    126: ('Contrary', {'contrary': True}, 'full', 'turns round every stat change of the owner, also the plain stat moves (Swords Dance lowers Attack by two; 0.9.8)'),
    128: ('Defiant', {'stat_dropped': [st('atk', 2)]}, 'full', "Attack +2 right after a foe's drop really lowered a stat (extra effects and plain stat moves; 0.9.8). The game's own Intimidate does not wake it yet"),
    129: ('Defeatist', {'stat_mods': [{'stat': 'atk', 'mult': 0.5, 'when': 'hp_below_half'}, {'stat': 'spa', 'mult': 0.5, 'when': 'hp_below_half'}]}, 'full', ''),
    133: ('Weak Armor', {'hit': [st('def', -1, when='physical'), st('spe', 2, when='physical')]}, 'full', ''),
    134: ('Heavy Metal', {}, 'partial', "doubles the weight for Heavy Slam / Heat Crash and for Low Kick / Grass Knot aimed at it; the trainer AI's Low Kick guess reads the attacker's weight inside the decomp's own AI code, which cannot be answered without changing that code"),
    135: ('Light Metal', {}, 'partial', "halves the weight for Heavy Slam / Heat Crash and for Low Kick / Grass Knot aimed at it; the trainer AI's guess as for Heavy Metal"),
    136: ('Multiscale', {'damage_taken': [{'when': 'full_hp', 'mult': 0.5}]}, 'full', ''),
    137: ('Toxic Boost', {'damage_dealt': [{'when': ['physical', 'user_status:poison'], 'mult': 1.5}]}, 'full', ''),
    138: ('Flare Boost', {'damage_dealt': [{'when': ['special', 'user_status:burn'], 'mult': 1.5}]}, 'full', ''),
    141: ('Moody', {'end_of_turn': [{'moody': True}]}, 'full', ''),
    143: ('Poison Touch', {'hit_dealt': [{'status': 'poison', 'target': 'target', 'chance': 30, 'when': 'contact'}]}, 'full', ''),
    144: ('Regenerator', {'switch_out': [{'heal': 33.3}]}, 'full', ''),
    145: ('Big Pecks', {'stat_drop_block': ['def']}, 'full', 'foes cannot lower its Defense: extra effects and plain moves such as Screech (0.9.8)'),
    146: ('Sand Rush', {'stat_mods': [{'stat': 'spe', 'mult': 2, 'when': 'weather:sand'}]}, 'full', ''),
    147: ('Wonder Skin', {'accuracy_against': [{'when': 'status_move', 'accuracy': 50}]}, 'full', ''),
    148: ('Analytic', {'damage_dealt': [{'when': 'slower_than_target', 'mult': 1.3}]}, 'full', "+30 % when it moves last this turn (every other Pokemon has already acted), whatever the priority (0.9.8); the trainer AI's estimate before the turn does not see it"),
    142: ('Overcoat', {'immune_moves': POWDER}, 'full', 'immune to powder / spore moves and to sandstorm and hail damage (0.9.8)'),
    203: ('Long Reach', {'no_contact': True}, 'full', "its moves make no contact: the pack's contact abilities, the game's own (Rough Skin, Static, Flame Body ...), Aftermath and Rocky Helmet do not answer (0.9.8)"),
    152: ('Mummy', {'contact': [{'set_ability': 152, 'target': 'target'}]}, 'full', ''),
    153: ('Moxie', {'ko': [st('atk', 1)]}, 'full', ''),
    154: ('Justified', {'hit': [st('atk', 1, when='type:dark')]}, 'full', ''),
    155: ('Rattled', {'hit': [st('spe', 1, when='type:dark'), st('spe', 1, when='type:ghost'), st('spe', 1, when='type:bug')]}, 'full', ''),
    156: ('Magic Bounce', {'reflect_status': True}, 'full', ''),
    157: ('Sap Sipper', {'absorb': [{'type': 'Grass', 'stat': 'atk', 'stages': 1}]}, 'full', ''),
    158: ('Prankster', {'priority': [{'when': 'status_move', 'add': 1}]}, 'full', ''),
    159: ('Sand Force', {'damage_dealt': [{'when': ['weather:sand', 'type:rock'], 'mult': 1.3}, {'when': ['weather:sand', 'type:ground'], 'mult': 1.3},
                                         {'when': ['weather:sand', 'type:steel'], 'mult': 1.3}]}, 'full', '+30 % Rock / Ground / Steel moves in a sandstorm; no sandstorm damage (0.9.8)'),
    160: ('Iron Barbs', {'contact': [{'hurt': 12.5, 'target': 'target'}]}, 'full', ''),
    162: ('Victory Star', {'accuracy_dealt': [{'mult': 1.1}]}, 'full', "its own moves and its partner's are 10 % more accurate (the partner's in double battles: the log line is checked, 0.9.8)"),
    168: ('Protean', {'before_move': [{'set_type': 'move'}]}, 'full', ''),
    169: ('Fur Coat', {'damage_taken': [{'when': 'physical', 'mult': 0.5}]}, 'full', ''),
    171: ('Bulletproof', {'immune_moves': BALL}, 'full', ''),
    172: ('Competitive', {'stat_dropped': [st('spa', 2)]}, 'full', "Sp. Atk +2 right after a foe's drop really lowered a stat (0.9.8). The game's own Intimidate does not wake it yet"),
    173: ('Strong Jaw', {'damage_dealt': [{'when': {'move_in': BITE}, 'mult': 1.5}]}, 'full', ''),
    174: ('Refrigerate', ate(NORMAL, ICE), 'full', ''),
    175: ('Sweet Veil', {'status_block': ['sleep']}, 'full', "it and, in double battles, its partner cannot fall asleep (stops the extra-effect sleep of moves; the partner part is checked in a double battle, 0.9.8)"),
    177: ('Gale Wings', {'priority': [{'when': ['type:flying', 'full_hp'], 'add': 1}]}, 'full', ''),
    178: ('Mega Launcher', {'damage_dealt': [{'when': {'move_in': PULSE}, 'mult': 1.5}]}, 'full', ''),
    179: ('Grass Pelt', {'stat_mods': [{'stat': 'def', 'mult': 1.5, 'when': 'terrain:grassy'}]}, 'full', ''),
    181: ('Tough Claws', {'damage_dealt': [{'when': 'contact', 'mult': 1.3}]}, 'full', ''),
    182: ('Pixilate', ate(NORMAL, FAIRY), 'partial', 'Fairy exists only with the choice "Modern types"; without it the moves stay Normal'),
    183: ('Gooey', {'contact': [st('spe', -1, 'target')]}, 'full', ''),
    184: ('Aerilate', ate(NORMAL, FLYING), 'full', ''),
    185: ('Parental Bond', {'parental_bond': True}, 'full', 'a damaging move hits a second time at a quarter of the power (Gen 7) with its own extra-effect roll and the words "Hit 2 times!"; not for multi-hit, two-turn or one-hit-KO moves; the trainer AI damage guess counts the second hit (0.9.8; built in the AI damage call, not seen in a battle: no check battle makes the AI ask)'),
    186: ('Dark Aura', {'aura': {'type': DARK, 'mult': 1.33}}, 'full', ''),
    187: ('Fairy Aura', {'aura': {'type': FAIRY, 'mult': 1.33}}, 'partial', 'Fairy exists only with the choice "Modern types"'),
    188: ('Aura Break', {'breaks_auras': True}, 'full', ''),
    189: ('Primordial Sea', {'strong_weather': 'rain'}, 'full', 'heavy rain while its owner is out (0.9.6): Fire moves fizzle out, Water moves x1.5 and every rain effect; no other weather can start; ends when no Pokemon with it is left'),
    190: ('Desolate Land', {'strong_weather': 'sun'}, 'full', 'extremely harsh sunlight while its owner is out (0.9.6): Water moves evaporate, Fire moves x1.5 and every sun effect; no other weather can start; ends when no Pokemon with it is left'),
    192: ('Stamina', {'hit': [st('def', 1)]}, 'full', ''),
    195: ('Water Compaction', {'hit': [st('def', 2, when='type:water')]}, 'full', ''),
    196: ('Merciless', {'crit_when': ['target_status:poison']}, 'full', ''),
    198: ('Stakeout', {'damage_dealt': [{'when': 'target_first_turn', 'mult': 2}]}, 'full', ''),
    199: ('Water Bubble', {'damage_dealt': [{'when': 'type:water', 'mult': 2}], 'damage_taken': [{'when': 'type:fire', 'mult': 0.5}], 'status_block': ['burn']}, 'full',
          'the burn is stopped only for extra effects of moves'),
    200: ('Steelworker', {'damage_dealt': [{'when': 'type:steel', 'mult': 1.5}]}, 'full', ''),
    201: ('Berserk', {'hit': [st('spa', 1, when='hp_crossed_half')]}, 'full', ''),
    202: ('Slush Rush', {'stat_mods': [{'stat': 'spe', 'mult': 2, 'when': 'weather:hail'}]}, 'full', ''),
    204: ('Liquid Voice', {'convert': [{'to': WATER, 'mult': 1.0, 'when': 'sound'}]}, 'full', ''),
    205: ('Triage', {'priority': [{'when': {'move_in': HEALING}, 'add': 3}]}, 'full', ''),
    206: ('Galvanize', ate(NORMAL, ELECTRIC), 'full', ''),
    207: ('Surge Surfer', {'stat_mods': [{'stat': 'spe', 'mult': 2, 'when': 'terrain:electric'}]}, 'full', ''),
    214: ('Queenly Majesty', {'blocks_priority': True}, 'full', ''),
    219: ('Dazzling', {'blocks_priority': True}, 'full', ''),
    215: ('Innards Out', {'fainted': [{'hurt_dealt': 100, 'target': 'target'}]}, 'full', ''),
    218: ('Fluffy', {'damage_taken': [{'when': 'contact', 'mult': 0.5}, {'when': 'type:fire', 'mult': 2}]}, 'full', ''),
    221: ('Tangling Hair', {'contact': [st('spe', -1, 'target')]}, 'full', ''),
    224: ('Beast Boost', {'ko': [st('best', 1)]}, 'full', ''),
    226: ('Electric Surge', {'switch_in': [{'terrain': 'electric'}]}, 'full', ''),
    227: ('Psychic Surge', {'switch_in': [{'terrain': 'psychic'}]}, 'full', ''),
    228: ('Misty Surge', {'switch_in': [{'terrain': 'misty'}]}, 'full', ''),
    229: ('Grassy Surge', {'switch_in': [{'terrain': 'grassy'}]}, 'full', ''),
    230: ('Full Metal Body', {'acts_as': 'Clear Body'}, 'full', ''),
    231: ('Shadow Shield', {'damage_taken': [{'when': 'full_hp', 'mult': 0.5}]}, 'full', ''),

    161: ('Zen Mode', {}, 'full', 'Darmanitan: Zen Mode form at half HP or less, Standard above it (when it comes in and at the end of each turn): forms_battle.cpp'),
    176: ('Stance Change', {}, 'full', 'Aegislash: Blade Forme before a damaging move, Shield Forme before Kings Shield: forms_battle.cpp'),
    197: ('Shields Down', {}, 'full', 'Minior: Core form at half HP or less, Meteor form above it; the Meteor form takes no status problems (0.9.8)'),
    208: ('Schooling', {}, 'full', 'Wishiwashi: School Form at level 20 and HP above a quarter, Solo Form below: forms_battle.cpp'),
    209: ('Disguise', {}, 'full', "Mimikyu: the first damaging hit does no damage, it loses 1/8 HP and is Busted until the battle ends; the trainer AI's damage guess goes through the same damage function, so it sees the stopped hit (read from the code, not tested on its own)"),
    216: ('Dancer', {'dancer': ['Swords Dance', 'Dragon Dance', 'Feather Dance', 'Teeter Dance', 'Petal Dance', 'Quiver Dance', 'Fiery Dance', 'Revelation Dance', 'Lunar Dance']}, 'full',
          "after another Pokemon uses a dance move every Dancer of the others copies it at once, the fastest first, with the move's own script (its own message, PP line and effects); a dance move that missed, was blocked or had no effect is not copied; one that failed (\"But it failed\", \"Attack won't go higher\" ...) is not either (checked with Sleep Talk, Swords Dance at +6, Poison Sting on a Steel type; two Dancers at once both copy, checked)"),
    211: ('Power Construct', {}, 'partial', "Zygarde: Complete Forme (the form row from the dump) when its HP falls to half or less, checked when it comes in and at the end of each turn, kept for the rest of the battle: forms_battle.cpp; the Complete Forme keeps the base model: the pack holds no model of its own for it (the dump gives none); only reachable through the hidden ability (Gen 5-7 rule sets)"),
    210: ('Battle Bond', {}, 'full', 'Greninja: Ash-Greninja after a KO; as Ash-Greninja its Water Shuriken hits three times at power 20 (checked from the Ash form in a double battle; the KO change itself is the older forms code, 0.9.8)'),
    163: ('Turboblaze', {}, 'full', "the foe's ability is ignored as Mold Breaker does it (needs the Gen 4 rules, where Mold Breaker lives)"),
    164: ('Teravolt', {}, 'full', "the foe's ability is ignored as Mold Breaker does it (needs the Gen 4 rules, where Mold Breaker lives)"),
    213: ('Comatose', {'status_block': ['all']}, 'full', 'no sleep / poison / burn / freeze / paralysis (confusion works, as in the games) and it counts as asleep: Sleep Talk, Dream Eater, Hex, Wake-Up Slap, Bad Dreams (0.9.8). Rest and Nightmare answer through the same sleep check; not looked at one by one'),
    220: ('Soul-Heart', {'any_faint': [st('spa', 1)]}, 'full', 'Sp. Atk +1 when any Pokemon faints (hit, poison, weather, recoil ...; 0.9.8)'),

    131: ('Healer', {}, 'full', "in double battles a 30 % chance at the end of each turn to cure its partner's status problem (checked in a double battle with the 30 % forced by a test switch, 0.9.8)"),
    132: ('Friend Guard', {}, 'full', "in double battles the partner takes a quarter less damage (the log line is checked in a double battle, 0.9.8)"),
    140: ('Telepathy', {}, 'full', "in double battles it avoids the damaging moves of its partner (\"avoids attacks by its ally Pokemon!\"); the partner's status moves still work on it, as in the games (checked in a double battle, 0.9.8)"),
    165: ('Aroma Veil', {}, 'full', 'in double battles it and its partner cannot be hit by Disable, Attract, Encore, Torment, Taunt or Heal Block (the move fails with the veil words; checked in a double battle; nothing in single battles, as in the games; 0.9.8)'),
    166: ('Flower Veil', {}, 'full', 'in double battles the Grass-type Pokemon of its side (itself too) get no status problem and no stat drop from a foe (the veil words; checked in a double battle with Leer and Spore, 0.9.8)'),
    180: ('Symbiosis', {}, 'full', 'in double battles when its partner has used up its held item (a berry eaten, Natural Gift, Fling) it passes its own item on (checked in a double battle; 0.9.8)'),
    217: ('Battery', {}, 'full', "in double battles the partner's special moves are 30 % stronger (checked in a double battle, 0.9.8)"),
    222: ('Receiver', {}, 'full', "in double battles it takes on the ability of a partner that faints (not the ones the games exclude; checked in a double battle, 0.9.8)"),
    223: ('Power of Alchemy', {}, 'full', "in double battles it takes on the ability of a partner that faints (as Receiver; the same code as Receiver, which is the one checked; 0.9.8)"),

    127: ('Unnerve', {'unnerve': True}, 'full', "foes' berries have no effect while it is out (the foe's berry effect is read as none)"),
    130: ('Cursed Body', {'disable_on_hit': 30}, 'full', "30 % to Disable the move that hit it (the game's own Disable state on the attacker)"),
    139: ('Harvest', {'end_of_turn': [{'restore_berry': True, 'when': 'weather:sun', 'message': '{name} harvested its berry!'},
                                      {'restore_berry': True, 'chance': 50, 'when': '!weather:sun', 'message': '{name} harvested its berry!'}]}, 'full',
          'the berry it used up (the game remembers it, as Recycle does) comes back at the end of the turn: 50 %, always in sun'),
    167: ('Cheek Pouch', {'berry_eaten': [{'heal': 33.3}]}, 'full', 'a third of its HP back when it eats a berry; the heal follows the berry at the end of the move that made it eat'),
    149: ('Illusion', {'illusion': True}, 'full', 'sent out, it looks like (name, model, gauge face) the last Pokemon of its party that has not fainted; the first damaging hit from another Pokemon ends it with a message (the decomp shown-as)'),
    150: ('Imposter', {'switch_in': [{'transform': True, 'message': '{name} transformed into {foe}!'}]}, 'full',
          "the game's own Transform command on entering, the Transform move's own picture is played first (0.9.8), and the 3D model becomes the copied Pokemon's"),
    151: ('Infiltrator', {'infiltrator': True}, 'full', "its moves pass the foe's Reflect, Light Screen, Aurora Veil, Safeguard, Mist and Substitute: damage, status moves and extra effects (0.9.8)"),
    193: ('Wimp Out', {'half_hp': [{'switch_out': 'user'}]}, 'full', "when a hit takes it to half HP or less it goes back at the end of the move that hit it (Baton Pass's own switch-out, where U-turn's runs) and the replacement comes in (seen on the player's side; a wild Pokemon flees through the game's own forced-out script: written, not tested); the foe side's replacement was not seen"),
    194: ('Emergency Exit', {'half_hp': [{'switch_out': 'user'}]}, 'full', 'the same as Wimp Out (in the games the two abilities differ only in name; no other difference is known, 0.9.8)'),
    212: ('Corrosion', {'poison_any_type': True}, 'full', 'poison from its moves also works on Steel and Poison types'),
    191: ('Delta Stream', {'strong_weather': 'wind'}, 'full',
          "the game's 6th weather value (strong winds, the decomp 06fc3359) is on while it is out: no other weather can start (weather moves fail with its words), Flying's weaknesses (Rock, Ice, Electric) read as neutral; it ends when no Pokemon with it is left (0.9.6: words of its own, ended by heavy rain / harsh sunlight)"),
    225: ('RKS System', {'type_by_item': [{'item': '%s Memory' % n, 'type': t} for n, t in (
        ('Fighting', 1), ('Flying', 2), ('Poison', 3), ('Ground', 4), ('Rock', 5), ('Bug', 6), ('Ghost', 7), ('Steel', 8), ('Fire', 10), ('Water', 11),
        ('Grass', 12), ('Electric', 13), ('Psychic', 14), ('Ice', 15), ('Dragon', 16), ('Dark', 17), ('Fairy', 18))]}, 'full',
          'its type follows the Memory it holds (the 17 Memory items are in the pack and sold at the prize desk under the Gen 5-7 rules); Multi-Attack takes the same type'),
    232: ('Prism Armor', {'damage_taken': [{'when': 'super_effective', 'mult': 0.75}]}, 'full', ''),
}

NOT_BUILT_WHY = {
127: 'foes eating berries: berries are not tracked', 130: 'disabling the attacker: Disable is not a block',
    131: 'ally only', 132: 'ally only', 139: 'berries are not tracked', 140: 'ally only', 142: 'powder / weather immunity not built', 149: 'disguise as a party member (not built: needs the model and name of another party member)',
    150: 'Transform on entry', 151: 'passes screens and Substitute', 161: 'form change', 163: 'ignoring abilities needs the Gen 4 rules', 164: 'ignoring abilities needs the Gen 4 rules',
    165: 'ally only', 166: 'ally only', 167: 'berries are not tracked', 176: 'form change', 180: 'ally only', 191: 'no strong-wind weather',
    197: 'form change', 203: 'moves that never make contact', 208: 'form change', 209: 'form change',
    210: 'form change', 211: 'form change', 213: 'never wakes up', 216: 'copying dance moves', 217: 'ally only',
220: 'reacting to every faint', 222: 'ally only', 223: 'ally only', 225: 'form change',
}




FORM_TRIGGERS = {
    161: 'Zen Mode (Darmanitan): Zen Mode form when HP is half or less at the end of a turn, back to normal above half',
    176: 'Stance Change (Aegislash): Blade Forme when it uses a damaging move, Shield Forme when it uses King\'s Shield',
    197: 'Shields Down (Minior): Core form (shell broken) when HP falls to half or less; Meteor form above half; no status problems while in Meteor form',
    208: 'Schooling (Wishiwashi): School Form when level 20 or more and HP above a quarter, Solo Form at a quarter or less, checked on entering and at the end of a turn',
    209: 'Disguise (Mimikyu): Busted Form after the first damaging hit (the hit does no damage, it loses 1/8 of its HP instead); stays Busted until the battle ends',
    210: 'Battle Bond (Greninja): Ash-Greninja after it knocks out a foe',
    211: 'Power Construct (Zygarde): Complete Forme when HP is half or less at the end of a turn',
    225: 'RKS System (Silvally): type follows the memory item held',
    181: 'Tough Claws, 184 Aerilate, 185 Parental Bond (Mega Kangaskhan / Mega Pinsir / Mega Gyarados abilities): built, the form only has to give the ability number',
    189: 'Primordial Sea (Primal Kyogre) / 190 Desolate Land (Primal Groudon): built as the strong weathers heavy rain / extremely harsh sunlight (0.9.6); the Primal form change itself is the forms machinery\'s',
}


def build_all(u):
    defs, report = {}, []
    for aid in range(124, u.ability_count()):
        name = u.ability_name(aid, 'en')
        if aid in TABLE:
            tname, d, status, note = TABLE[aid]
            defs[tname] = dict({'id': aid}, **d)
            report.append(dict(id=aid, name=name, status=status, note=note))
        else:
            report.append(dict(id=aid, name=name, status='none', note=NOT_BUILT_WHY.get(aid, 'not built')))
        if aid in FORM_TRIGGERS:
            report[-1]['form_trigger'] = FORM_TRIGGERS[aid]
    return defs, report
