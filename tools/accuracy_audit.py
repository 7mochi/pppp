#!/usr/bin/env python3
"""Capture and compare public Python results from two PPPP builds in separate processes."""
import argparse
import collections
import dataclasses
import gzip
import hashlib
import json
import math
import os
from pathlib import Path
import struct
import platform
import sys

ROOT = Path(__file__).resolve().parents[1]
MODES = {'osu': 0, 'taiko': 1, 'catch': 2, 'mania': 3}


def read_json(path):
    path = Path(path)
    if path.suffix == '.gz':
        with gzip.open(path, 'rt', encoding='utf-8') as f:
            return json.load(f)
    return json.loads(path.read_text(encoding='utf-8'))


def write_json(path, payload):
    path = Path(path)
    if path.suffix == '.gz':
        with gzip.open(path, 'wt', encoding='utf-8', compresslevel=3) as f:
            json.dump(payload, f, sort_keys=True, allow_nan=True)
    else:
        path.write_text(json.dumps(payload, sort_keys=True, allow_nan=True), encoding='utf-8')


def capture(args):
    library = Path(os.environ['PPPP_LIBRARY']).resolve(strict=True)
    os.environ['PPPP_LIBRARY'] = str(library)
    sys.path.insert(0, str(ROOT / 'python'))
    import pppp
    from pppp._ctypes import _native
    loaded = Path(_native._libs['pppp_c'].access['cdecl']._name).resolve(strict=True)
    if not loaded.samefile(library):
        raise RuntimeError('Loaded %s instead of %s' % (loaded, library))
    fixture_file = ROOT / 'tests/parity/parity.json'
    fixtures = json.loads(fixture_file.read_text(encoding='utf-8'))
    resources = ROOT / 'tests/resources'
    results = {}
    maps = {}
    inputs = {}

    def beatmap(path):
        if path not in maps:
            if isinstance(path, bytes):
                maps[path] = pppp.Beatmap.from_bytes(path)
            else:
                data = path.read_bytes()
                inputs[path.relative_to(resources).as_posix() if path.is_relative_to(resources) else hashlib.sha256(data).hexdigest()] = hashlib.sha256(data).hexdigest()
                maps[path] = pppp.Beatmap.from_bytes(data)
        return maps[path]

    def record(key, fn):
        try:
            results[key] = fn()
        except Exception as exc:
            results[key] = {'error': type(exc).__name__, 'message': str(exc)}
            print('ERROR', key, exc, file=sys.stderr)

    def difficulty(path, mode, mods, classic=False):
        b = beatmap(path)
        d = pppp.Difficulty(ruleset=mode, mods=mods, classic=classic)
        return {'difficulty': dataclasses.asdict(d.calculate(b)),
                'timed': [dataclasses.asdict(x) for x in d.calculate_timed(b)],
                'strains': dataclasses.asdict(d.calculate_strains(b))}

    def performance(path, mode, row):
        b = beatmap(path)
        mods, s = row['mods'], row['score']
        a = pppp.Difficulty(ruleset=mode, mods=mods).calculate(b)
        h = pppp.HitResult
        names = {'great': h.GREAT, 'ok': h.OK, 'meh': h.MEH, 'miss': h.MISS,
                 'good': h.GOOD, 'perfect': h.PERFECT, 'fruits': h.GREAT,
                 'droplets': h.LARGE_TICK_HIT, 'tiny_droplets': h.SMALL_TICK_HIT,
                 'tiny_misses': h.SMALL_TICK_MISS}
        stats = {names[k]: v for k, v in s.items() if k in names}
        if mode == 0:
            stats[h.SLIDER_TAIL_HIT] = a.slider_count
            acc = s['accuracy']
            if acc < 0:
                acc = (300*s['great'] + 100*s['ok'] + 50*s['meh']) / (300*sum(s[k] for k in ('great','ok','meh','miss')))
        elif mode == 1:
            acc = (300*s['great'] + 150*s['ok']) / (300*sum(s[k] for k in ('great','ok','miss')))
        elif mode == 2:
            acc = (s['fruits']+s['droplets']+s['tiny_droplets']) / sum(s[k] for k in ('fruits','droplets','tiny_droplets','tiny_misses','miss'))
        else:
            acc = sum(s[k]*w for k,w in [('perfect',305),('great',300),('good',200),('ok',100),('meh',50)]) / (305*sum(s[k] for k in ('perfect','great','good','ok','meh','miss')))
        p = pppp.Performance(mods=mods, max_combo=s['combo'] if mode == 0 else s['combo'] or a.max_combo,
                             accuracy=acc, statistics=stats, legacy_total_score=s.get('legacy_total_score') or None)
        out = {'performance': dataclasses.asdict(p.calculate(b,a))}
        if b.mode == mode:
            out['performance_recalculated'] = dataclasses.asdict(p.calculate(b))
        return out

    try:
        for mode, rows in fixtures['difficulty'].items():
            for i, row in enumerate(rows):
                record('fixture/difficulty/%s/%d/%s/%s' % (mode,i,row['map'],row['mods']),
                       lambda: difficulty(resources / row['map'], MODES[mode], row['mods']))
        for mode, rows in fixtures['performance'].items():
            for i, row in enumerate(rows):
                record('fixture/performance/%s/%d/%s/%s' % (mode,i,row['map'],row['mods']),
                       lambda: performance(resources / row['map'], MODES[mode], row))
        for path in sorted(resources.rglob('*.osu')):
            mode = beatmap(path).mode
            for mods, classic in ([('',False),('HD',False),('DT',False),('FL',False),('',True)] if mode == 0 else [('',False),('DT',False)]):
                record('resource/%s/%s/%s' % (path.relative_to(resources).as_posix(),mods,classic),
                       lambda: difficulty(path, mode, mods, classic))
        header = (b'osu file format v14\n\n[General]\nMode:0\nStackLeniency:0.3\n\n'
                  b'[Metadata]\nTitle:Audit edge\nArtist:Test\nCreator:Test\nVersion:Edge\n\n'
                  b'[Difficulty]\nHPDrainRate:5\nCircleSize:4\nOverallDifficulty:7\nApproachRate:8.3\n'
                  b'SliderMultiplier:1.6\nSliderTickRate:1\n\n[TimingPoints]\n0,500,4,2,1,50,1,0\n\n[HitObjects]\n')
        objects = [b'245,37,500,2,0,L|325:37,3,240', b'454,184,550,1,0,0:0:0:0:',
                   b'256,192,2000,8,0,3000,0:0:0:0:', b'300,250,2400,2,0,B|150:50|230:220,2,400',
                   b'454,184,5000,1,0,0:0:0:0:', b'256,192,6000,8,0,12000,0:0:0:0:']
        for i, lines in enumerate([[], objects[:1], objects[1:2], objects[2:3], objects, objects[:4], objects[2:]]):
            data = header + b'\n'.join(lines) + b'\n'
            inputs['edge/%d'%i] = hashlib.sha256(data).hexdigest()
            for mods, classic in [('',False),('HR',False),('DT',False),('HT',True),('FL',False),('',True)]:
                record('edge/%d/%s/%s' % (i,mods,classic), lambda: difficulty(data,0,mods,classic))
        for i,path in enumerate(args.map):
            path = Path(path).resolve(strict=True)
            mode = beatmap(path).mode
            record('extra/%d/%s' % (i,hashlib.sha256(path.read_bytes()).hexdigest()),
                   lambda: difficulty(path,mode,'',False))
    finally:
        for b in maps.values():
            b.close()
    payload = {'metadata': {'library_sha256': hashlib.sha256(library.read_bytes()).hexdigest(),
                           'environment': {k:os.environ.get(k) for k in ('FOSU_BACKEND','PPPP_MATH_ISA','PPPP_HARMONIC_ISA','PPPP_LOGISTIC_REUSE')},
                           'fixture_version': fixtures['version'], 'fixture_sha256': hashlib.sha256(fixture_file.read_bytes()).hexdigest(),
                           'inputs': inputs, 'python_bits': struct.calcsize('P')*8,
                           'platform': platform.platform(), 'parser': str(pppp.backend)}, 'results': results}
    write_json(args.output,payload)
    errors = sum('error' in r for r in results.values())
    print('Cases:',len(results),'errors:',errors,'timed entries:',sum(len(r.get('timed',[])) for r in results.values()))
    return int(bool(errors))


def ordered_bits(x):
    bits = struct.unpack('>Q',struct.pack('>d',x))[0]
    return (~bits & ((1<<64)-1)) if bits >> 63 else bits | (1<<63)


def compare(args):
    a,b = [read_json(p) for p in (args.reference,args.candidate)]
    for key in ('fixture_sha256','inputs'):
        if a['metadata'][key] != b['metadata'][key]:
            raise RuntimeError('Different audit inputs: '+key)
    if a['metadata']['library_sha256'] == b['metadata']['library_sha256']:
        print('NOTE: same DLL bytes; this checks kernel settings, not an upstream comparison.', file=sys.stderr)
    counts = collections.Counter()
    differences = {}
    examples = []
    def mismatch(case,path,field,x,y,kind):
        counts[kind] += 1
        if len(examples)<30: examples.append({'case':case,'path':path,'reference':x,'candidate':y,'kind':kind})
        d = differences.setdefault(field,{'count':0,'max_absolute':0,'max_relative':0,'max_ulp':0})
        d['count'] += 1
        if kind == 'finite_float':
            absolute = abs(x-y)
            relative = absolute / abs(x) if x else (0 if not absolute else math.inf)
            ulp = abs(ordered_bits(x)-ordered_bits(y))
            if absolute > d['max_absolute'] or 'worst_absolute' not in d:
                d['worst_absolute'] = {'case':case,'path':path,'reference':x,'candidate':y}
            d['max_absolute'] = max(d['max_absolute'],absolute)
            d['max_relative'] = max(d['max_relative'],relative)
            d['max_ulp'] = max(d['max_ulp'],ulp)
    def walk(case,path,field,x,y):
        if type(x) is not type(y): mismatch(case,path,field,x,y,'structural'); return
        if isinstance(x,dict):
            if x.keys()!=y.keys(): mismatch(case,path,field,list(x),list(y),'structural')
            for k in x.keys() & y.keys(): walk(case,path+'.'+k,field+'.'+k,x[k],y[k])
        elif isinstance(x,list):
            if len(x)!=len(y): mismatch(case,path,field,len(x),len(y),'structural')
            for i,(v,w) in enumerate(zip(x,y)): walk(case,path+'[%d]'%i,field+'[]',v,w)
        elif isinstance(x,float):
            counts['float_fields'] += 1
            if math.isnan(x) and math.isnan(y): counts['matching_nan'] += 1
            elif ordered_bits(x)==ordered_bits(y): counts['exact_float'] += 1
            else: mismatch(case,path,field,x,y,'finite_float' if math.isfinite(x) and math.isfinite(y) else 'nonfinite')
        else:
            counts['other_fields'] += 1
            if x!=y: mismatch(case,path,field,x,y,'discrete')
    ar,br=a['results'],b['results']
    for key in sorted(ar.keys() | br.keys()):
        if key not in ar or key not in br:
            mismatch(key,'','',key in ar,key in br,'structural');continue
        if 'error' in ar[key] or 'error' in br[key]:
            mismatch(key,'','',ar[key],br[key],'capture_error');continue
        before=sum(counts[k] for k in ('finite_float','nonfinite','structural','discrete'))
        walk(key,'','',ar[key],br[key])
        counts['cases']+=1
        counts['timed_entries']+=len(ar[key].get('timed',[]))
        if before==sum(counts[k] for k in ('finite_float','nonfinite','structural','discrete')): counts['exact_cases']+=1
    report={'reference':a['metadata'],'candidate':b['metadata'],'counts':dict(counts),'fields':differences,'examples':examples}
    Path(args.output).write_text(json.dumps(report,indent=2,sort_keys=True,allow_nan=True),encoding='utf-8')
    print(json.dumps(dict(counts),sort_keys=True))
    return int(bool(differences))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest='command',required=True)
    c=sub.add_parser('capture');c.add_argument('output');c.add_argument('--map',action='append',default=[])
    d=sub.add_parser('compare');d.add_argument('reference');d.add_argument('candidate');d.add_argument('output')
    args=p.parse_args()
    return capture(args) if args.command=='capture' else compare(args)


if __name__=='__main__':
    sys.exit(main())
