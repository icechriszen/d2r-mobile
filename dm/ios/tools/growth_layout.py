"""Leveling guide uses original game widgets/art; no game assets are vendored."""
import json
from pathlib import Path
from cloud_layout import panel as options_panel

def panel():
    result=json.loads(json.dumps(options_panel()).replace('TouchCS_', 'TouchGG_').replace('@dmSyncTitle','@dmGrowthTitle'))
    # Retain the proven options input/scroll frame; guide artwork is game-local.
    catalog=json.loads((Path(__file__).resolve().parents[2]/'growth/generated/catalog.json').read_text())
    def add_row_icons(node):
        if node.get('name')=='TouchGG_Rows':
            # One preview travels with the description inside the scroll clip.
            # The host fits each *native* sprite into this row after loading.
            caption=_text('TouchGG_PreviewCaption',{'x':196,'y':0,'width':1420,'height':120})
            caption['fields'].update(fitToText=True)
            node['children'].insert(0,{'type':'Widget','name':'TouchGG_Preview','fields':{'rect':{'x':99999,'y':0,'width':1640,'height':220}},'children':[
                {'type':'ImageWidget','name':'TouchGG_PreviewImage','fields':{'rect':{'x':16,'y':8},'filename':catalog['items'][0]['image']}},caption]})
        if node.get('name','').startswith('TouchGG_Action'):
            i=node['name'].removeprefix('TouchGG_Action')
            node.setdefault('children',[]).append({'type':'ImageWidget','name':'TouchGG_GoalImage'+i,'fields':{'rect':{'x':99999,'y':22},'filename':catalog['items'][0]['image']}})
        for child in node.get('children',[]):add_row_icons(child)
    add_row_icons(result)
    def fit_content(node):
        name=node.get('name','')
        if name in ('TouchGG_Left','TouchGG_Right'):
            node['fields']['fitToText']=True
        elif name.startswith('TouchGG_Label') or name.startswith('TouchGG_SubLabel'):
            node['fields']['style/pointSize']=24 if name.startswith('TouchGG_SubLabel') else 28
            node['fields']['style/options']['lineWrap']=not name.startswith('TouchGG_SubLabel')
        elif name=='TouchGG_Back':
            node['fields'].update(pressedFrame=1,disabledFrame=2,priority=20100)
        for child in node.get('children',[]):fit_content(child)
    fit_content(result)
    return result

def _insert(source, children):
    # Original backgrounds must draw first. Appending also preserves template
    # child order when the native SkillSelectButtonWidget is cloned.
    at=source.rstrip().rfind(']')
    if at<0:raise ValueError('guide host has no children')
    prefix=source[:at].rstrip()
    if not prefix.endswith(('[',',')):prefix+=','
    return prefix+'\n'+','.join(json.dumps(c,ensure_ascii=False) for c in children)+','+source[at:]

def _text(name, rect):
    return {'type':'TextBoxWidget','name':name,'fields':{'rect':rect,'text':'','style':'$StyleSettingsText','style/pointSize':34,'style/options':{'lineWrap':True,'newlineHandling':'standard'}}}

def _point_controls(x,y):
    result=[]
    for i,name in enumerate(['TouchGG_PointToggle','TouchGG_PointLocate']):
        label=_text('TouchGG_PointLabel',{'x':50,'y':12,'width':480,'height':118})
        label['fields'].update({'style/pointSize':38,'style/alignment':{'h':'center','v':'center'}})
        result.append({'type':'ButtonWidget','name':name,'fields':{
            'rect':{'x':x,'y':y+i*112,'scale':0.7},'filename':'FrontEnd/HD/Final/FrontEnd_ButtonLarge',
            'pressedFrame':1,'disabledFrame':2,'hoveredFrame':3,'sound':'cursor_menu_select_hd',
            'onClickMessage':f'PanelManager:ClosePanel:{name}','focusOnMouseOver':True},
            'children':[label,{'type':'ImageWidget','name':'TouchGG_PointGlyph','fields':{
                'rect':{'x':-75,'y':25,'scale':1.5},'filename':'Controller/ControllerButtons/Switch/'+('ButtonTop' if i==0 else 'StickLeftButton')}}]})
    return result

def points(source, skills):
    # Class skill buttons clone CounterTemplate; ButtonTemplate only supplies
    # common/item abilities. Bind via the counter's real button parent.
    # Host reads its bound skill ID; no assumed skill-tree grid coordinates.
    if skills:
        import touch_layout
        old=touch_layout._widget_block(source,'CounterTemplate')
        badge=_text('TouchGG_SkillBadge',{'x':0,'y':160,'width':210,'height':60})
        highlight={'type':'NineTileImageWidget','name':'TouchGG_SkillHighlight','fields':{'rect':{'x':99999,'y':0,'width':210,'height':164},'filename':'Controller/PANEL/ControllerSelector/ControllerSelectorBorder','tileScale':0.4,'backgroundColor':[0,0,0,0]}}
        badge['fields']['style/fontColor']='$FontColorGold'
        children=',\n"children":'+json.dumps([badge,highlight],ensure_ascii=False)
        source=source.replace(old,old.rstrip()[:-1]+children+'}',1)
        detail=_text('TouchGG_PointDetail',{'x':-440,'y':200,'width':415,'height':1100})
        detail['fields']['style/pointSize']=30
        return _insert(source,[_text('TouchGG_PointsSummary',{'x':-440,'y':200,'width':415,'height':1100}),detail,*_point_controls(1830,90)])
    # Keep the guide border in the same coordinate space as the native stat buttons.
    # The indicator is purely decorative. The original "+" retains all input.
    import touch_layout
    level_up = touch_layout._widget_block(source, 'LevelUpInfo')
    indicator = {
        'type': 'NineTileImageWidget', 'name': 'TouchGG_StatHighlight',
        'fields': {'rect': {'x': 99999, 'y': 0, 'width': 124, 'height': 122},
                   'visible': False, 'enabled': False, 'tileScale': 0.4,
                   'backgroundColor': [0, 0, 0, 0],
                   'filename': 'Controller/PANEL/ControllerSelector/ControllerSelectorBorder'},
    }
    source = source.replace(level_up, _insert(level_up, [indicator]), 1)
    children=[_text('TouchGG_PointsSummary',{'x':1400,'y':20,'width':1270,'height':145})]
    children.append(_text('TouchGG_StatBudget1',{'x':43,'y':505,'width':735,'height':46}))
    children.append(_text('TouchGG_StatBudget2',{'x':43,'y':553,'width':735,'height':46}))
    for row in children[1:]:row['fields']['style/pointSize']=28
    # The right column below resistances is unused by the original screen.
    # Keep all original stat buttons and CombinedPointsInfo (y=1353) unobstructed.
    children.extend(_point_controls(240,733))
    for i,y in enumerate([855,970,1085,1200]):
        for line in range(2):
            row=_text(f'TouchGG_Stat{i}Line{line}',{'x':1967,'y':y+line*36,'width':735,'height':36})
            row['fields']['style/pointSize']=26
            children.append(row)
        reason=_text(f'TouchGG_Stat{i}Reason',{'x':1967,'y':y+72,'width':735,'height':36})
        reason['fields']['style/pointSize']=24
        children.append(reason)
    return _insert(source,children)

def build_points(romfs, outdir, previous):
    import touch_layout
    result={}
    for rel,skills in [('controller/skillstreepanelhd.json',True),('controller/characterstatspanelhd.json',False)]:
        path,source=touch_layout.read_layout(romfs,rel)
        if path.lower() in previous:source=Path(previous[path.lower()]).read_text(encoding='utf-8-sig')
        output=Path(outdir)/('growth_'+Path(rel).name)
        output.write_text(points(source,skills),encoding='utf-8')
        result[path.lower()]=str(output)
    return result
