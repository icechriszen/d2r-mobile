#!/usr/bin/env python3
"""Public-shell adapter. Only sizes and a digest enter the stub; game records stay local."""
import argparse,hashlib,json
from pathlib import Path

def encoded(path):
    data=json.loads(Path(path).read_text())
    assert data['schema']==1 and data['game']=='3.3.94012'
    return data,json.dumps(data,ensure_ascii=True,separators=(',',':'))

def data(catalog,derived):
    _,payload=encoded(catalog)
    with Path(derived).open('a') as f:
        for i,start in enumerate(range(0,len(payload),3000)):
            f.write('GROWTH\t%d\t%s\n'%(i,json.dumps(payload[start:start+3000])))

def stub(catalog,output):
    d,payload=encoded(catalog)
    dims={'SKILL':len(d['skills']),'ITEM':len(d['items']),'ROUTE':len(d['routes']),'RECIPE':len(d['recipes']),'SOURCE':len(d['sources']),'GEM':len(d['gems']),'LEVEL':len(d['levelActs'])}
    lines=['/* Generated public-shell stub: no game records. */','#pragma once','#include "../dm_growth_core.h"']
    lines += ['#define GG_%s_COUNT %d'%(k,v) for k,v in dims.items()]
    lines += ['#define GG_CATALOG_HASH "%s"'%hashlib.sha256(payload.encode()).hexdigest(), '#include "../dm_growth_catalog_runtime.h"']
    out=Path(output);out.parent.mkdir(parents=True,exist_ok=True);out.write_text('\n'.join(lines)+'\n')

def audit(catalog,binary):
    d,_=encoded(catalog);blob=Path(binary).read_bytes()
    leaked=[x['id'] for x in d['items'] if x['image'].encode() in blob]
    if leaked:raise ValueError('Game equipment paths found in public binary: '+', '.join(leaked))
    print('Guide shell audit: no generated equipment artwork paths in binary')

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('action',choices=['data','stub','audit']);p.add_argument('catalog');p.add_argument('output');a=p.parse_args()
    {'data':data,'stub':stub,'audit':audit}[a.action](a.catalog,a.output)
