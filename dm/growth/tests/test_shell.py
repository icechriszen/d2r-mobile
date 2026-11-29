#!/usr/bin/env python3
"""Compile an asset-free catalog stub; verify missing/corrupt imports fail closed."""
import os,sys,tempfile,shutil,subprocess,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'dm/tools'))
import growth_shell

def run(cmd,**kw):return subprocess.run(cmd,check=True,**kw)
with tempfile.TemporaryDirectory(prefix='d2r-growth-shell-') as tmp:
    p=Path(tmp)
    for rel in ['dm/growth/dm_growth_core.h','dm/growth/dm_growth_catalog_runtime.h','dm/host/dm_derived_rt.h','dm/sync/dm_sync.h','dm/sync/vendor/cJSON.h']:
        dst=p/rel;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/rel,dst)
    catalog=ROOT/'dm/growth/generated/catalog.json'
    growth_shell.stub(catalog,p/'dm/growth/generated/catalog.h')
    growth_shell.data(catalog,p/'derived.tsv')
    d=json.loads(catalog.read_text())
    body=r'''#include "dm/growth/generated/catalog.h"
#include <assert.h>
int secondary_catalog(void);
int main(int argc,char **argv){
 (void)argv;assert(!gg_catalog_ready());int rc=dm_derived_reload();
 if(argc==1){assert(rc!=0&&!gg_catalog_ready());assert(!*gg_items[0].id);return 0;}
 assert(rc==0&&gg_catalog_ready()&&secondary_catalog());assert(dm_derived_nloaders==1);assert(GG_SKILL_COUNT==240&&GG_ROUTE_COUNT==8&&GG_ITEM_COUNT==15);
 assert(gg_routes[1].rule.steps&&gg_routes[1].rule.step_count>0);assert(gg_recipes[31].output==32);
 assert(gg_countess_runes[2]>gg_countess_runes[0]);assert(gg_skills[0].cap>0);assert(*gg_items[0].image);
 const char *before=gg_items[0].image;assert(dm_derived_reload()==0&&gg_items[0].image==before);return 0;
}
'''
    (p/'test.c').write_text(body)
    (p/'second.c').write_text('#include "dm/growth/generated/catalog.h"\nint secondary_catalog(void){return gg_catalog_ready();}\n')
    exe=p/'test'
    run(['clang','-D__OHOS__','-O1','-g','-fsanitize=address,undefined','-Wno-deprecated-declarations','-I'+str(p),str(p/'test.c'),str(p/'second.c'),str(ROOT/'dm/sync/dm_snapshot.c'),str(ROOT/'dm/sync/vendor/cJSON.c'),'-o',str(exe)])
    raw=exe.read_bytes()
    for item in d['items']:assert item['image'].encode() not in raw,'Game artwork path embedded in shell'
    env={**os.environ,'DM_DERIVED':str(p/'missing.tsv')};run([str(exe)],env=env)
    env['DM_DERIVED']=str(p/'derived.tsv');run([str(exe),'valid'],env=env)
    original=(p/'derived.tsv').read_text();(p/'bad.tsv').write_text(original.replace('3.3.94012','3.3.94011',1));env['DM_DERIVED']=str(p/'bad.tsv');run([str(exe)],env=env)
    (p/'truncated.tsv').write_text(original[:len(original)//2]);env['DM_DERIVED']=str(p/'truncated.tsv');run([str(exe)],env=env)
print('PASS: shell contains no equipment paths; valid, missing, changed and truncated catalogs; idempotent loader')
