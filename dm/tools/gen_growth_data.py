#!/usr/bin/env python3
"""Validate authored route policies against local 3.3.94012 tables; never vendor game data."""
import argparse,csv,io,json,os,re,sys
from pathlib import Path
sys.dont_write_bytecode=True
import dmx
import growth_sources
ROOT=Path(__file__).resolve().parents[2]
DATA=ROOT/'dm/growth/data'
OUT=ROOT/'dm/growth/generated'
CLASS={'ama':0,'sor':1,'nec':2,'pal':3,'bar':4,'dru':5,'ass':6,'war':7}
CLASS_NAMES=['Amazon','Sorceress','Necromancer','Paladin','Barbarian','Druid','Assassin','Warlock']
def table(name):return list(csv.DictReader(io.StringIO(dmx.get(f'global/excel/{name}.txt').decode('utf-8-sig')),delimiter='\t'))
def jmap(name):return {k:v for row in json.loads(dmx.get(name)) for k,v in row.items()}
def cstr(s):return json.dumps(s,ensure_ascii=True)
def integer(row,key,default=0):return int(row.get(key) or default)
def generate():
 skills=[r for r in table('skills') if r.get('charclass') in CLASS and r.get('skilldesc')]
 desc={r['skilldesc']:r for r in table('skilldesc')};skill_by_name={r['skill']:r for r in skills}
 chars={r['class']:r for r in table('charstats') if r.get('str')}
 names={};
 for file in ['skills','item-names','item-runes','ui']:
  for r in json.loads(dmx.get(f'local/lng/strings/{file}.json').decode('utf-8-sig')):names[r['Key']]=r
 weapons=table('weapons');armor=table('armor');misc=table('misc')
 base={r['code']:(cat,r) for cat,rows in [('weapon',weapons),('armor',armor),('misc',misc)] for r in rows if r.get('code')}
 runes={r['Name']:r for r in table('runes') if r.get('complete')=='1'}
 uniques={r['index']:r for r in table('uniqueitems') if r.get('index')}
 assets=jmap('hd/items/items.json');uassets=jmap('hd/items/uniques.json')
 policy=json.loads((DATA/'routes.json').read_text());items=json.loads((DATA/'equipment.json').read_text())['items']
 assert policy['schema']==1 and policy['game']=='3.3.94012'
 assert len(policy['routes'])==8 and len({r['class'] for r in policy['routes']})==8
 header=['/* Generated from local game files. DO NOT COMMIT. */','#pragma once','#include "../dm_growth_core.h"',
 'typedef struct { int id; const char *name; int page,row,col; } gg_skill_text;',
 'typedef struct { const char *id,*name,*base,*image; int kind,level,strength,dexterity,sockets,nr,runes[6]; } gg_item_data;',
 'typedef struct { gg_route rule; const char *id,*name; int goals[16],goal_count; } gg_route_data;',
 'static inline int gg_catalog_ready(void){return 1;}','static const gg_skill gg_skills[]={']
 records=[]
 for r in skills:
  i=integer(r,'*Id');d=desc[r['skilldesc']];assert 0<=i<512 and d['str name'] in names
  req=[skill_by_name[r[k]]['*Id'] if r.get(k) else '-1' for k in ['reqskill1','reqskill2','reqskill3']]
  cap=integer(r,'maxlvl',20);assert cap>0
  header.append('{%s,%s,%s,%s,{%s}},'%(i,CLASS[r['charclass']],integer(r,'reqlevel'),cap,','.join(req)))
  records.append({'id':i,'class':CLASS[r['charclass']],'key':r['skill'],'nameKey':d['str name'],'level':integer(r,'reqlevel'),'cap':cap,'prerequisites':list(map(int,req)),'page':integer(d,'SkillPage'),'row':integer(d,'SkillRow'),'col':integer(d,'SkillColumn')})
 header+=['};','static const gg_skill_text gg_skill_texts[]={']
 header+=['{%d,%s,%d,%d,%d},'%(r['id'],cstr(r['nameKey']),r['page'],r['row'],r['col']) for r in records];header+=['};','static const gg_item_data gg_items[]={']
 item_records=[]
 for p in items:
  cat,b=base[p['base']];nr=[];kind=p['kind']=='unique';rr=uniques[p['key']] if kind else runes[p['key']]
  if kind:assert rr['code']==p['base']
  else:
   nr=[int(rr[f'Rune{k}'][1:])-1 for k in range(1,7) if rr.get(f'Rune{k}')];assert len(nr)>=2 and all(0<=x<33 for x in nr)
   max_sockets=integer(b,'gemsockets')
   if len(nr)>max_sockets:
    raise ValueError(f"{p['id']} needs {len(nr)} sockets, but {b['name']} ({p['base']}) supports at most {max_sockets}")
  assert p['key'] in names and p['base'] in assets
  unique_key=re.sub(r'[^a-z0-9]+','_',p['key'].lower().replace("'",'')).strip('_')
  asset=uassets[unique_key]['normal'] if kind else assets[p['base']]['asset'];path=f'items/{cat}/{asset}'
  dmx.get('hd/global/ui/'+path+'.sprite') # fail generation on missing or damaged images
  lv=max([integer(b,'levelreq'),integer(rr,'lvl req') if kind else 0]+[integer(base['r%02d'%(v+1)][1],'levelreq') for v in nr])
  record={**p,'runes':nr,'level':lv,'strength':integer(b,'reqstr'),'dexterity':integer(b,'reqdex'),'image':path,'invTransform':rr.get('invtransform','') if kind else '', 'exampleBase':not kind};item_records.append(record)
  header.append('{%s,%s,%s,%s,%d,%d,%d,%d,%d,%d,{%s}},'%(cstr(p['id']),cstr(p['key']),cstr(p['base']),cstr(path),kind,lv,record['strength'],record['dexterity'],len(nr),len(nr),','.join(map(str,nr+[0]*(6-len(nr))))))
 header+=['};'];route_records=[]
 for index,r in enumerate(policy['routes']):
  header.append('static const gg_skill_step gg_steps_%d[]={'%index);steps=[]
  for step in r['steps']:
   sk=skill_by_name[step['skill']];assert sk['charclass']==r['class'];assert 0<step['target']<=integer(sk,'maxlvl',20)
   lv=step['fromLevel'];assert 1<=lv<=99
   steps.append({**step,'id':integer(sk,'*Id')});header.append('{%d,%d,%d,0},'%(integer(sk,'*Id'),step['target'],lv))
  header.append('};');ch=chars[CLASS_NAMES[CLASS[r['class']]]];stats=[integer(ch,k) for k in ['str','dex','vit','int']]
  route_records.append({**r,'classId':CLASS[r['class']],'base':stats,'steps':steps})
 header.append('static const gg_route_data gg_routes[]={')
 for i,r in enumerate(route_records):
  goalids=[next(j for j,x in enumerate(items) if x['id']==id) for id in r['goals']]
  header.append('{{%d,%d,%d,{%s},%d,gg_steps_%d},%s,%s,{%s},%d},'%(i,r['classId'],3 if r['class']=='war' else 2,','.join(map(str,r['base'])),len(r['steps']),i,cstr(r['id']),cstr(r['nameKey']),','.join(map(str,goalids)),len(goalids)))
 header+=['};','#define GG_SKILL_COUNT (sizeof gg_skills/sizeof *gg_skills)','#define GG_ROUTE_COUNT (sizeof gg_routes/sizeof *gg_routes)','#define GG_ITEM_COUNT (sizeof gg_items/sizeof *gg_items)','']
 extra,source_data=growth_sources.generate(table,item_records,base,uniques,cstr);header+=extra
 return '\n'.join(header),{**source_data,'schema':1,'game':policy['game'],'revision':policy['revision'],'skills':records,'items':item_records,'routes':route_records}
def main():
 parser=argparse.ArgumentParser();parser.add_argument('--check',action='store_true');parser.add_argument('--romfs');args=parser.parse_args()
 romfs=Path(args.romfs or os.environ.get('DM_ROMFS_SRC') or Path(os.environ.get('DM_ROOT',Path.home()/'dm-work'))/'data/switch/3.3.94012/Update/RomFS');dmx.ROOT=str(romfs/'data')
 header,data=generate();files={'catalog.h':header,'catalog.json':json.dumps(data,ensure_ascii=False,indent=2)+'\n'}
 if args.check:
  for name,content in files.items():assert (OUT/name).read_text()==content,f'Stale growth data: {name}'
 else:
  OUT.mkdir(parents=True,exist_ok=True)
  for name,content in files.items():(OUT/name).write_text(content)
 print('Growth data verified: %d classes, %d skills, %d equipment goals'%(len(data['routes']),len(data['skills']),len(data['items'])))
if __name__=='__main__':main()
