"""Integration contract against local, original skill/stat layouts (no fixtures vendored)."""
import argparse,json,re,sys
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--romfs',required=True);a=p.parse_args()
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'ios/tools'))
import touch_layout as native
import growth_layout as guide

def parse(s):
    return json.loads(re.sub(r',\s*([}\]])',r'\1',re.sub(r'//[^\n]*','',s)))
def nodes(n):
    yield n
    for child in n.get('children',[]):yield from nodes(child)
panel=guide.panel();by_name={n['name']:n for n in nodes(panel) if 'name' in n}
rows=by_name['TouchGG_Rows'];scroll=by_name['TouchGG_Scroll'];assert scroll['fields']['clipChildrenDraw'] and rows in scroll['children']
assert by_name['TouchGG_Preview'] in rows['children'] and by_name['TouchGG_PreviewImage'] in by_name['TouchGG_Preview']['children']
assert not any(n.get('type')=='ImageWidget' and n['name'].startswith('TouchGG_Image') for n in panel['children'])
assert by_name['TouchGG_PreviewCaption']['fields']['fitToText']
for rel,skills in [('controller/skillstreepanelhd.json',True),('controller/characterstatspanelhd.json',False)]:
    _,source=native.read_layout(a.romfs,rel);result=guide.points(source,skills)
    before=parse(source);after=parse(result)
    originals={n['name']:n for n in before['children']}
    rendered={n['name']:n for n in after['children']}
    for name,node in originals.items():
        if name=='LevelUpInfo' and not skills:
            original_children = rendered[name]['children'][:-1]
            assert dict(rendered[name], children=original_children) == node
            marker = rendered[name]['children'][-1]
            assert marker['name']=='TouchGG_StatHighlight' and marker['type']=='ImageWidget'
            assert marker['fields']['enabled'] is False and marker['fields']['visible'] is False
            for button in original_children:
                if button.get('name','').endswith('PointButton'):
                    assert marker['fields']['filename']==button['fields']['focusIndicatorFilename']
        elif name!='CounterTemplate':assert rendered[name]==node,name
    buttons=[n for n in nodes(after) if n.get('name') in ('TouchGG_PointToggle','TouchGG_PointLocate')]
    assert len(buttons)==2
    for b in buttons:
        assert b['fields']['onClickMessage']=='PanelManager:ClosePanel:'+b['name']
        assert not any('UseSkillPoint' in str(n) or 'SpendStat' in str(n) for n in nodes(b))
    if skills:
        assert 'TouchGG_SkillBadge' in native._widget_block(result,'CounterTemplate')
        assert 'TouchGG_SkillBadge' not in native._widget_block(result,'ButtonTemplate')
        assert rendered['TouchGG_PointDetail']['fields']['rect']['x']<0 # left column, outside original tooltip
    else:
        for name in ('StrengthPointButton','DexPointButton','VitalityPointButton','EnergyPointButton'):
            assert native._widget_block(result,name)==native._widget_block(source,name)
        for i in range(4):assert f'TouchGG_Stat{i}Reason' in rendered
print('PASS: original allocation/navigation controls preserved; badges bind class counters; independent template messages; tooltip-safe details')
