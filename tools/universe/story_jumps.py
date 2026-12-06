#!/usr/bin/env python3
"""Pokémon Universe: story jumps for play-testing (docs/plans/story-jumps.md).

Reads tools/universe/story_jumps/<region>.txt (the scenes of a region's story, in order) and
writes data/scripts/story_jumps.inc (one script a scene) and src/data/story_jumps.h (the debug
menu's lists: Story jump... > region > scene).

  story_jumps.py           write both files
  story_jumps.py --check   only say whether they are up to date (exit 1 if not)
  story_jumps.py --sets LABEL [MAPDIR]
                           help for writing a scene's `after`: every flag and var the script
                           LABEL, and what it calls or jumps to, can set (all branches)
  story_jumps.py --after LABEL [MAPDIR]
                           a first draft of that `after`: the same, followed in script order,
                           as lines for the list (a battle becomes settrainerflag, a gift
                           additem; a flag or var set twice keeps its last value). Read it
                           against the script: a branch the play-through does not take is in it

A region's file:

  region JOHTO                     the REGION_ name, once at the top
  teamstage 1                      a team: one Pokémon a line, SPECIES LEVEL [MOVE ...]
    CYNDAQUIL 5
    PIDGEY 4
  chapter New Bark Town            a chapter: the scenes after it, a menu of their own (the
                                   debug menu shows at most 20 lines, so a region with more
                                   than 20 scenes is cut into chapters)
  scene Elm's lab: the starter     a scene (its name in the menu: keep it under 22 characters)
    at MAP_NEW_BARK_TOWN_LAB 4 3   where the player stands before it (a warp holds x and y up
                                   to 127; past that, `at MAP warp N`: on the map's warp N)
    team 1                         the team stage it gives (none: no Pokémon)
    before                         optional: what the way to the scene leaves set (the Gym
      settrainerflag TRAINER_ABE   trainers on the path): applied to this scene and the later ones
    after                          what the scene leaves set: script lines, to the next scene
      setvar VAR_NEWBARKTOWN_LABSTATE, 2
      setflag FLAG_SYS_POKEMON_GET

`#` starts a comment.
"""
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
LISTS = os.path.join(ROOT, 'tools', 'universe', 'story_jumps')
OUT_INC = os.path.join(ROOT, 'data', 'scripts', 'story_jumps.inc')
OUT_H = os.path.join(ROOT, 'src', 'data', 'story_jumps.h')
# The journey's order (docs/UNIVERSE_DECISIONS.md); the debug menu lists regions in it.
REGION_ORDER = ['KANTO', 'JOHTO', 'HOENN']
MAX_NAME = 22
# src/debug.c's DEBUG_MAX_MENU_ITEMS: the most lines a debug menu list holds.
MAX_LINES = 20


class Region:
    def __init__(self, path):
        self.path = path
        self.name = None
        self.stages = {}   # number -> [(species, level, [moves])]
        self.scenes = []   # dicts: name, at, team, before, after, line, chapter
        self.chapters = [] # (name, line)


def fail(path, line, message):
    sys.exit('story_jumps: %s:%d: %s' % (os.path.relpath(path, ROOT), line, message))


def parse(path):
    region = Region(path)
    stage = None
    scene = None
    in_block = None
    for number, raw in enumerate(open(path, encoding='utf-8'), 1):
        text = raw.split('#', 1)[0].rstrip()
        if not text.strip():
            continue
        indented = text[0] in ' \t'
        words = text.split()
        if not indented:
            stage = scene = None
            in_block = None
            if words[0] == 'region' and len(words) == 2:
                region.name = words[1]
            elif words[0] == 'teamstage' and len(words) == 2:
                stage = int(words[1])
                region.stages[stage] = []
            elif words[0] == 'chapter' and len(words) >= 2:
                name = text.split(None, 1)[1].strip()
                if len(name) > MAX_NAME:
                    fail(path, number, 'chapter name longer than %d characters: %s' % (MAX_NAME, name))
                region.chapters.append((name, number))
            elif words[0] == 'scene' and len(words) >= 2:
                name = text.split(None, 1)[1].strip()
                if len(name) > MAX_NAME:
                    fail(path, number, 'scene name longer than %d characters: %s' % (MAX_NAME, name))
                scene = {'name': name, 'at': None, 'team': None, 'before': [], 'after': [], 'line': number,
                         'chapter': len(region.chapters) - 1}
                region.scenes.append(scene)
            else:
                fail(path, number, 'expected region, teamstage or scene')
        elif stage is not None:
            if len(words) < 2:
                fail(path, number, 'a team line is SPECIES LEVEL [MOVE ...]')
            region.stages[stage].append((words[0], int(words[1]), words[2:6]))
        elif scene is not None:
            if in_block and words[0] not in ('before', 'after'):
                scene[in_block].append(text.strip())
            elif words[0] == 'at' and len(words) == 4 and words[2] == 'warp':
                scene['at'] = (words[1], 'warp', int(words[3]))
            elif words[0] == 'at' and len(words) == 4:
                scene['at'] = (words[1], int(words[2]), int(words[3]))
                if not (0 <= scene['at'][1] <= 127 and 0 <= scene['at'][2] <= 127):
                    fail(path, number, 'a warp holds x and y up to 127: use `at MAP warp N`')
            elif words[0] == 'team' and len(words) == 2:
                scene['team'] = None if words[1] == 'none' else int(words[1])
            elif words[0] in ('before', 'after') and len(words) == 1:
                in_block = words[0]
            else:
                fail(path, number, 'expected at, team, before or after')
        else:
            fail(path, number, 'an indented line outside a teamstage or scene')
    if region.name is None:
        fail(path, 1, 'no region line')
    if region.chapters and region.scenes and region.scenes[0]['chapter'] < 0:
        fail(path, region.scenes[0]['line'], 'a scene before the first chapter')
    if len(region.chapters) > MAX_LINES:
        fail(path, region.chapters[MAX_LINES][1], 'more than %d chapters' % MAX_LINES)
    for index, (name, line) in enumerate(region.chapters or [(None, 1)]):
        count = sum(1 for s in region.scenes if s['chapter'] == (index if region.chapters else -1))
        if count > MAX_LINES:
            fail(path, line, 'more than %d scenes in one list: cut it into chapters' % MAX_LINES)
        if region.chapters and count == 0:
            fail(path, line, 'a chapter without scenes')
    for scene in region.scenes:
        if scene['at'] is None:
            fail(path, scene['line'], 'scene without `at`')
        if scene['team'] is not None and scene['team'] not in region.stages:
            fail(path, scene['line'], 'no teamstage %d' % scene['team'])
    return region


def species(name):
    return name if name.startswith('SPECIES_') else 'SPECIES_' + name


def move(name):
    return name if name.startswith('MOVE_') else 'MOVE_' + name


def label(region, kind, index):
    return 'StoryJump_%s_%s%02d' % (region.name.capitalize(), kind, index)


def make_inc(regions):
    out = ['@ Generated by tools/universe/story_jumps.py from tools/universe/story_jumps/*.txt: do',
           '@ not edit (docs/plans/story-jumps.md).', '']
    for region in regions:
        cap = region.name.capitalize()
        out.append('@ ---- %s' % region.name)
        for number, members in sorted(region.stages.items()):
            out.append('StoryJump_%s_Team%02d:' % (cap, number))
            for spec, level, moves in members:
                line = '\tgivemon %s, %d, ITEM_NONE' % (species(spec), level)
                for slot, name in enumerate(moves, 1):
                    line += ', move%d = %s' % (slot, move(name))
                out.append(line)
            out.append('\treturn')
            out.append('')
        for index, scene in enumerate(region.scenes, 1):
            if scene['before']:
                out.append('%s: @ before "%s"' % (label(region, 'Before', index), scene['name']))
                out.extend('\t' + line for line in scene['before'])
                out.append('\treturn')
                out.append('')
            out.append('%s: @ after "%s"' % (label(region, 'After', index), scene['name']))
            out.extend('\t' + line for line in scene['after'])
            out.append('\treturn')
            out.append('')
        for index, scene in enumerate(region.scenes, 1):
            mapname, x, y = scene['at']
            out.append('%s:: @ %s' % (label(region, 'Scene', index), scene['name']))
            out.append('\tsetvar VAR_0x8004, REGION_%s' % region.name)
            out.append('\tspecial StoryJump_Start')
            for earlier in range(1, index + 1):
                if region.scenes[earlier - 1]['before']:
                    out.append('\tcall %s' % label(region, 'Before', earlier))
                if earlier < index:
                    out.append('\tcall %s' % label(region, 'After', earlier))
            if scene['team'] is not None:
                out.append('\tcall StoryJump_%s_Team%02d' % (cap, scene['team']))
            out.append('\tspecial StoryJump_End')
            if x == 'warp':
                out.append('\twarp %s, %d, 0, 0' % (mapname, y))  # x, y unused with a warp id
            else:
                out.append('\twarp %s, %d, %d' % (mapname, x, y))
            out.append('\twaitstate')
            out.append('\tend')
            out.append('')
    return '\n'.join(out)


def c_string(text):
    return text.replace('\\', '\\\\').replace('"', '\\"')


def make_h(regions):
    out = ['// Generated by tools/universe/story_jumps.py from tools/universe/story_jumps/*.txt: do',
           '// not edit (docs/plans/story-jumps.md). Included by src/debug.c.', '']
    for region in regions:
        for index in range(1, len(region.scenes) + 1):
            out.append('extern const u8 %s[];' % label(region, 'Scene', index))
    out.append('')

    def scene_list(name, region, chapter):
        out.append('static const struct DebugMenuOption %s[] =' % name)
        out.append('{')
        for index, scene in enumerate(region.scenes, 1):
            if scene['chapter'] == chapter:
                out.append('    { COMPOUND_STRING("%02d %s"), DebugAction_ExecuteScript, %s },'
                           % (index, c_string(scene['name']), label(region, 'Scene', index)))
        out.append('    { NULL }')
        out.append('};')
        out.append('')

    for region in regions:
        cap = region.name.capitalize()
        if not region.chapters:
            scene_list('sDebugMenu_StoryJump_%s' % cap, region, -1)
            continue
        for chapter in range(len(region.chapters)):
            scene_list('sDebugMenu_StoryJump_%s_Chapter%02d' % (cap, chapter + 1), region, chapter)
        out.append('static const struct DebugMenuOption sDebugMenu_StoryJump_%s[] =' % cap)
        out.append('{')
        for chapter, (name, _) in enumerate(region.chapters, 1):
            out.append('    { COMPOUND_STRING("%s"), DebugAction_OpenSubMenu, sDebugMenu_StoryJump_%s_Chapter%02d },'
                       % (c_string(name), cap, chapter))
        out.append('    { NULL }')
        out.append('};')
        out.append('')
    out.append('static const struct DebugMenuOption sDebugMenu_StoryJump_Regions[] =')
    out.append('{')
    for region in regions:
        cap = region.name.capitalize()
        out.append('    { COMPOUND_STRING("%s"), DebugAction_OpenSubMenu, sDebugMenu_StoryJump_%s },'
                   % (cap, cap))
    out.append('    { NULL }')
    out.append('};')
    return '\n'.join(out) + '\n'


def check_landings(regions):
    """Every scene's `at` must be on its map, on a tile the player can stand on (the layout's
    collision bits clear). A person standing there (unless hidden by a flag) is a warning."""
    import json
    import struct
    maps = {}
    for name in os.listdir(os.path.join(ROOT, 'data', 'maps')):
        path = os.path.join(ROOT, 'data', 'maps', name, 'map.json')
        if os.path.exists(path):
            data = json.load(open(path, encoding='utf-8'))
            maps[data['id']] = data
    layouts = {l['id']: l for l in json.load(open(os.path.join(ROOT, 'data', 'layouts', 'layouts.json'),
                                                   encoding='utf-8'))['layouts'] if 'id' in l}
    problems = []
    for region in regions:
        for index, scene in enumerate(region.scenes, 1):
            mapname, x, y = scene['at']
            where = '%s:%d: %02d %s' % (os.path.relpath(region.path, ROOT), scene['line'], index, scene['name'])
            if mapname not in maps:
                problems.append('%s: no map %s' % (where, mapname))
                continue
            if x == 'warp':
                warps = maps[mapname].get('warp_events') or []
                if y >= len(warps):
                    problems.append('%s: %s has no warp %d' % (where, mapname, y))
                    continue
                x, y = warps[y]['x'], warps[y]['y']
            layout = layouts.get(maps[mapname]['layout'])
            if not layout or 'blockdata_filepath' not in layout:
                continue
            width, height = layout['width'], layout['height']
            if not (0 <= x < width and 0 <= y < height):
                problems.append('%s: (%d,%d) is outside %s (%dx%d)' % (where, x, y, mapname, width, height))
                continue
            data = open(os.path.join(ROOT, layout['blockdata_filepath']), 'rb').read()
            block = struct.unpack_from('<H', data, 2 * (x + y * width))[0]
            if block & 0x0C00:
                problems.append('%s: (%d,%d) on %s is a tile the player cannot stand on' % (where, x, y, mapname))
            elif block >> 12 == 1:
                problems.append('%s: (%d,%d) on %s is water' % (where, x, y, mapname))
            for obj in maps[mapname].get('object_events') or []:
                if obj.get('x') == x and obj.get('y') == y and obj.get('flag') in (None, '0', 0):
                    print('story_jumps: note: %s: %s stands on (%d,%d)' % (where, obj.get('graphics_id'), x, y))
    if problems:
        sys.exit('story_jumps: landing problems:\n  ' + '\n  '.join(problems))


def load_regions():
    found = {}
    for name in sorted(os.listdir(LISTS)):
        if name.endswith('.txt'):
            region = parse(os.path.join(LISTS, name))
            found[region.name] = region
    unknown = [name for name in found if name not in REGION_ORDER]
    if unknown:
        sys.exit('story_jumps: regions not in the journey order: %s' % ', '.join(unknown))
    return [found[name] for name in REGION_ORDER if name in found]


# ---- --sets: help for writing a scene's `after` ------------------------------------------------

SETTERS = re.compile(r'^\s*(setflag|clearflag|setvar|addvar|subvar|settrainerflag|cleartrainerflag|'
                     r'trainerbattle\w*|removeobject|addobject|giveitem|additem|setrespawn)\b(.*)')
JUMPS = re.compile(r'^\s*(?:goto|call|goto_if_\w+|call_if_\w+)\s+(.*)$')


def script_files(mapdir):
    first = os.path.join(ROOT, 'data', 'maps', mapdir, 'scripts.inc') if mapdir else None
    if first:
        yield first
    for base in ('data/scripts', 'data/maps'):
        for dirpath, _, files in os.walk(os.path.join(ROOT, base)):
            for name in files:
                path = os.path.join(dirpath, name)
                if name.endswith('.inc') and path != first:
                    yield path


def find_labels(mapdir):
    labels = {}
    for path in script_files(mapdir):
        try:
            lines = open(path, encoding='utf-8').read().split('\n')
        except OSError:
            continue
        current = None
        for text in lines:
            match = re.match(r'^(\w+)::?\s*(@.*)?$', text)
            if match:
                current = match.group(1)
                labels.setdefault(current, (path, []))
                continue
            if current is not None and labels[current][0] == path:
                labels[current][1].append(text)
    return labels


def show_sets(start, mapdir):
    labels = find_labels(mapdir)
    if start not in labels:
        sys.exit('story_jumps: no label %s' % start)
    seen, todo = set(), [start]
    while todo:
        name = todo.pop()
        if name in seen or name not in labels:
            continue
        seen.add(name)
        path, lines = labels[name]
        sets = []
        for text in lines:
            text = text.split('@', 1)[0]
            match = SETTERS.match(text)
            if match:
                sets.append(match.group(1) + match.group(2))
            jump = JUMPS.match(text)
            if jump:
                for word in re.split(r'[,\s]+', jump.group(1)):
                    if word in labels and word not in seen:
                        todo.append(word)
            # falls through into the next label when the block has no end, return or goto
        if sets:
            print('%s (%s)' % (name, os.path.relpath(path, ROOT)))
            for line in sets:
                print('    ' + line.strip())


def draft_after(start, mapdir):
    labels = find_labels(mapdir)
    if start not in labels:
        sys.exit('story_jumps: no label %s' % start)
    order, value = [], {}
    seen = set()

    def put(key, line):
        if key not in value:
            order.append(key)
        value[key] = line

    def walk(name):
        if name in seen or name not in labels:
            return
        seen.add(name)
        for text in labels[name][1]:
            text = text.split('@', 1)[0].strip()
            words = re.split(r'[,\s]+', text)
            if not words or not words[0]:
                continue
            op = words[0]
            if op in ('setflag', 'clearflag') and len(words) > 1:
                put(words[1], '%s %s' % (op, words[1]))
            elif op in ('setvar', 'addvar') and len(words) > 2 and re.match(r'VAR_(0x8|RESULT|TEMP|LAST|FACING)', words[1]):
                pass  # the script's own scratch vars
            elif op in ('setvar', 'addvar') and len(words) > 2:
                put(words[1] + op, '%s %s, %s' % (op, words[1], words[2]))
            elif op in ('settrainerflag', 'cleartrainerflag') and len(words) > 1:
                put(words[1], '%s %s' % (op, words[1]))
            elif op.startswith('trainerbattle') and len(words) > 1:
                put(words[1], 'settrainerflag %s' % words[1])
                for word in words[2:]:   # the script after the battle
                    walk(word)
            elif op in ('giveitem', 'additem') and len(words) > 1:
                count = ', %s' % words[2] if len(words) > 2 and re.match(r'^\d+$', words[2]) else ''
                put('item ' + words[1], 'additem %s%s' % (words[1], count))
            elif op == 'setrespawn' and len(words) > 1:
                put('respawn', 'setrespawn %s' % words[1])
            elif op in ('givemon', 'giveegg') and len(words) > 1:
                put('mon ' + words[1], '# %s (give it in a teamstage)' % text)
            elif op in ('goto', 'call') or op.startswith('goto_if') or op.startswith('call_if'):
                for word in words[1:]:
                    walk(word)
            if op in ('end', 'return', 'goto', 'releaseall_end'):
                break

    walk(start)
    for key in order:
        print('    ' + value[key])


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == '--after':
        draft_after(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None)
        return
    if len(sys.argv) >= 3 and sys.argv[1] == '--sets':
        show_sets(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None)
        return
    regions = load_regions()
    check_landings(regions)
    wanted = {OUT_INC: make_inc(regions), OUT_H: make_h(regions)}
    if len(sys.argv) > 1 and sys.argv[1] == '--check':
        stale = [path for path, text in wanted.items()
                 if not os.path.exists(path) or open(path, encoding='utf-8').read() != text]
        if stale:
            sys.exit('story_jumps: out of date (run tools/universe/story_jumps.py): '
                     + ', '.join(os.path.relpath(p, ROOT) for p in stale))
        print('story_jumps: checked: %s' % ', '.join(
            '%s %d scenes' % (r.name.capitalize(), len(r.scenes)) for r in regions))
        return
    for path, text in wanted.items():
        with open(path, 'w', encoding='utf-8') as out:
            out.write(text)
    print('story_jumps: wrote %s' % ', '.join(
        '%s %d scenes' % (r.name.capitalize(), len(r.scenes)) for r in regions))


if __name__ == '__main__':
    main()
