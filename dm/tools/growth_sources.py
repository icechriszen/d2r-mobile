"""Derive recipe inputs and positive drop-source membership from local game tables.
No probabilities or third-party guide text. Automatic equipment TCs are groups of 3 qlvls.
"""
import re
from functools import lru_cache

def generate(table, items, base, uniques, quote):
    recipes=[]
    for row in table('cubemain'):
        output=row.get('output','')
        if row.get('enabled')!='1' or not re.fullmatch(r'r\d{2}',output):continue
        first=re.fullmatch(r'(r\d{2}),qty=(\d+)',row.get('input 1',''))
        if not first or int(output[1:])!=int(first[1][1:])+1:continue
        gem=row.get('input 2','');assert not any(row.get('input '+str(i)) for i in range(3,8))
        assert not any(row.get(k) for k in ['op','param','value','ladder'])
        count=int(first[2]);assert count in [2,3] and int(row['numinputs'])==count+bool(gem)
        if gem:assert gem in base
        recipes.append({'input':int(first[1][1:])-1,'count':count,'output':int(output[1:])-1,'gem':gem,'version':int(row['version'])})
    recipes.sort(key=lambda r:r['output']);assert [r['output'] for r in recipes]==list(range(1,33))
    tc={r['Treasure Class']:r for r in table('treasureclassex') if r.get('Treasure Class')}
    @lru_cache(None)
    def contains(name,code,seen=()):
        name=name.split(',')[0]
        if name==code:return True
        if name in seen:return False
        row=tc.get(name)
        if row:
            return any(int(row.get('Prob'+str(i)) or 0)>0 and contains(row.get('Item'+str(i),''),code,seen+(name,)) for i in range(1,11))
        auto=re.fullmatch(r'(armo|weap)(\d+)',name)
        if auto and code in base:
            cat,item=base[code];level=int(item.get('level') or 0)
            return cat==('armor' if auto[1]=='armo' else 'weapon') and level>0 and ((level+2)//3)*3==int(auto[2])
        return False
    countess=[]
    for suffix in ['', ' (N)',' (H)']:
        countess.append(sum(1<<r for r in range(33) if contains('Countess Rune'+suffix,'r%02d'%(r+1))))
    assert all(countess) and countess[0]<=countess[1]<=countess[2]
    monsters={r['Id']:r for r in table('monstats') if r.get('Id')}
    levels={int(r['Id']):r for r in table('levels') if r.get('Id','').isdigit()}
    bosses=[('andariel',37),('duriel',73),('mephisto',102),('diablo',108),('baalcrab',132)]
    sources=[]
    for i,item in enumerate(items):
        for monster,area in (bosses if item['kind']=='unique' else []):
            m=monsters[monster]
            for difficulty,suffix in enumerate(['','(N)','(H)']):
                if not contains(m.get('TreasureClass'+suffix,''),item['base']):continue
                if item['kind']=='unique' and int(m.get('Level'+suffix) or 0)<int(uniques[item['key']].get('lvl') or 0):continue
                sources.append({'item':i,'difficulty':difficulty,'act':int(levels[area]['Act']), 'monster':m['NameStr'],'area':levels[area]['LevelName']})
        if item['kind']=='runeword':
            # Normal monsters can yield nonmagical bases; bosses with guaranteed magic quality cannot.
            for area in [2,6,7,41,43,80,104,111,129]:
                level=levels[area]
                for difficulty,suffix in enumerate(['','(N)','(H)']):
                    for n in range(1,11):
                        m=monsters.get(level.get(('mon' if difficulty==0 else 'nmon')+str(n),''))
                        if not m or m.get('boss')=='1':continue
                        if not contains(m.get('TreasureClass'+suffix,''),item['base']):continue
                        sources.append({'item':i,'difficulty':difficulty,'act':int(level['Act']),'monster':m['NameStr'],'area':level['LevelName']});break
    assert any(s['item']==len(items)-1 for s in sources)
    gems=sorted({r['gem'] for r in recipes if r['gem']});assert len(gems)<=32
    header=['static const char *const gg_gem_codes[]={'+','.join(quote(x) for x in gems)+'};', '#define GG_GEM_COUNT (sizeof gg_gem_codes/sizeof *gg_gem_codes)', 'typedef struct {int input,count,output;const char *gem;int version;} gg_recipe;', 'static const gg_recipe gg_recipes[]={']
    header += ['{%d,%d,%d,%s,%d},'%(r['input'],r['count'],r['output'],quote(r['gem']),r['version']) for r in recipes]
    header+=['};','static const uint64_t gg_countess_runes[]={'+','.join(hex(m)+'ull' for m in countess)+'};',
        'typedef struct {int item,difficulty,act;const char *monster,*area;} gg_source;', 'static const gg_source gg_sources[]={']
    header+=['{%d,%d,%d,%s,%s},'%(s['item'],s['difficulty'],s['act'],quote(s['monster']),quote(s['area'])) for s in sources]
    header+=['};','static const struct {int level,act;} gg_level_acts[]={']
    header+=['{%d,%d},'%(i,int(row['Act'])) for i,row in levels.items() if row.get('Act','').isdigit()]
    header+=['};','#define GG_RECIPE_COUNT (sizeof gg_recipes/sizeof *gg_recipes)','#define GG_SOURCE_COUNT (sizeof gg_sources/sizeof *gg_sources)']
    return header,{'recipes':recipes,'sources':sources,'countessRuneMasks':countess,'gems':gems,'levelActs':[{'level':i,'act':int(row['Act'])} for i,row in levels.items() if row.get('Act','').isdigit()]}
