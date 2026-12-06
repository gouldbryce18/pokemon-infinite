#!/usr/bin/env python3
"""Pokémon Universe: every layout's metatile ids against its tilesets' sizes (metatiles and
attributes; the primary/secondary split by layout_version: 640 for frlg and gs, else 512). A map
using a metatile past its tileset's end reads past that table (found by the sanitized build at
the Violet Gym, 2026-12-05). Prints the layouts that do; exit 1 if any."""
import json,re,os,struct,glob,sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
found=0
src=''.join(open(f).read() for f in glob.glob('src/data/tilesets/headers*.h'))
mt=''.join(open(f).read() for f in glob.glob('src/data/tilesets/metatiles*.h'))
paths=dict(re.findall(r'const u(?:16|32) (gMetatile\w+)\[\]\s*=\s*INCBIN_U(?:16|32)\("([^"]+)"\)',mt))
ts={}
for name,body in re.findall(r'const struct Tileset (\w+)\s*=\s*\{(.*?)\};',src,re.S):
    m=re.search(r'\.metatiles\s*=\s*(\w+)',body); a=re.search(r'\.metatileAttributes\s*=\s*(\w+)',body)
    if m and a and m.group(1) in paths and a.group(1) in paths:
        ts[name]=(os.path.getsize(paths[m.group(1)])//16, os.path.getsize(paths[a.group(1)]))
lays=json.load(open('data/layouts/layouts.json'))['layouts']
for l in lays:
    if 'blockdata_filepath' not in l: continue
    v=l.get('layout_version','emerald')
    p,s=l['primary_tileset'],l['secondary_tileset']
    if p not in ts or s not in ts: continue  # a tileset with no metatiles of its own
    prim=640 if v in ('frlg','gs') else 512; asz=4 if v=='frlg' else 2
    cp=min(ts[p][0],ts[p][1]//asz); cs=min(ts[s][0],ts[s][1]//asz)
    d=open(l['blockdata_filepath'],'rb').read()
    ids=set(struct.unpack('<H',d[i:i+2])[0]&0x3ff for i in range(0,len(d),2))
    over=sorted(i for i in ids if (i<prim and i>=cp) or (i>=prim and i-prim>=cs))
    if over:
        found+=1
        print('%s (%s): %s %d metatiles, %s %d: %d ids past the end: %s' % (l['id'],v,p,ts[p][0],s,ts[s][0],len(over),over[:8]))
sys.exit(1 if found else 0)
