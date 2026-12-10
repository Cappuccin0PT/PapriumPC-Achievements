"""Original vector badge artwork, built from editable geometry. No game assets.
Run with Python 3, then render_icons.ps1 on Windows for PNG exports/contact sheet.
Code GPL-3.0-or-later; generated artwork CC0-1.0 (see ICONS_README.txt).
"""
from pathlib import Path
import json, math, re, html
root = Path(__file__).resolve().parents[1]
out = Path(__file__).resolve().parent / 'icons'
source = (root / 'targets/pc/pc_achievements_game.c').read_text()
bosses = [('boss_'+n, 'Boss: '+name) for n,name in re.findall(r'B\("(\d\d)", "([^"]+)"\)',source)]
others = re.findall(r'\{"([a-z0-9_]+)", "[a-z0-9_]+", "([^"]+)", 1, 1\}',source)
catalogue = bosses + others
assert len(catalogue) == 51 and len(set(x[0] for x in catalogue)) == 51
out.mkdir(parents=True,exist_ok=True)
recipes=[]

def badge(identifier,title,index,locked=False):
    category = 'boss' if index<24 else 'route' if index<30 else 'finish' if index<34 else 'story' if index<38 or index>=49 else 'secret' if index<48 else 'challenge'
    accents={'boss':'#FF786E','route':'#53D4CB','finish':'#F3CC76','story':'#BCA0FF','secret':'#72C9F4','challenge':'#FFC85B'}
    accent=accents[category]; white='#EAF1FC'; dim='#52677F'; dark='#111C2C'
    cmds=[]
    def rect(x,y,w,h,fill='none',stroke=accent,sw=2.5,r=0):cmds.append(dict(kind='rect',x=x,y=y,w=w,h=h,fill=fill,stroke=stroke,sw=sw,r=r))
    def line(points,color=accent,sw=3):cmds.append(dict(kind='line',points=points,stroke=color,sw=sw,fill='none'))
    def poly(points,fill=accent,stroke='none',sw=2):cmds.append(dict(kind='poly',points=points,fill=fill,stroke=stroke,sw=sw))
    def circle(x,y,r,fill='none',stroke=accent,sw=2.5):cmds.append(dict(kind='circle',x=x,y=y,r=r,fill=fill,stroke=stroke,sw=sw))
    def text(x,y,value,size=9,color=white):cmds.append(dict(kind='text',x=x,y=y,text=value,size=size,fill=color,stroke='none'))
    def arc(x,y,r,a,b,color=accent,sw=3):line([[x+r*math.cos(math.radians(t)),y+r*math.sin(math.radians(t))] for t in range(a,b+1,8)],color,sw)
    rect(4,4,120,120,'#0B1220','none',r=23)
    rect(8,8,112,112,dark,accent,1.8,20)
    rect(13,13,102,102,'none','#25374D',1,16)
    line([[23,24],[37,24]],accent,2);line([[91,24],[105,24]],accent,2)
    text(64,24,category.upper(),7,accent)
    line([[25,98],[103,98]],'#314359',1)

    def building():
        rect(34,39,60,48,'none',white,2.5,2)
        for x in (43,58,73):rect(x,47,8,10,accent,'none')
        rect(57,66,15,21,accent,'none');line([[30,87],[98,87]],white)
    def door():
        rect(40,38,44,50,'none',white,3,2);rect(47,44,30,44,'none',accent,2,1);circle(70,67,2,accent,'none')
        line([[84,87],[91,87],[91,80],[98,80],[98,73]],accent,3)
    def badge_star():
        pts=[[64+(27 if i%2==0 else 13)*math.cos(math.pi*i/5-math.pi/2),63+(27 if i%2==0 else 13)*math.sin(math.pi*i/5-math.pi/2)] for i in range(10)]
        poly(pts,'none',white,2.5);circle(64,64,9,accent,'none')
    def crate(x=36,y=48):
        rect(x,y,38,35,'none',white,2.5,2);line([[x,y],[x+38,y+35],[x+38,y],[x,y+35]],accent,2)
    def tree():
        line([[61,68],[61,86]],white,5);circle(60,53,18,accent,'none');circle(45,60,12,accent,'none');circle(75,61,13,accent,'none')
        line([[33,86],[94,86]],white,2.5)
    def ladder():
        line([[46,86],[46,38]],white,4);line([[80,86],[80,38]],white,4)
        for y in (45,57,69,81):line([[46,y],[80,y]],accent,3)
    def bottle():
        rect(43,38,13,12,'none',accent,2.5,1);rect(38,49,23,37,'none',white,2.5,4);rect(42,62,15,12,accent,'none')
        line([[75,56],[88,56],[86,85],[77,85],[75,56]],white,2.5);line([[77,65],[86,65]],accent)
    def waves():
        for y in (49,64,79):line([[31,y],[43,y-5],[55,y],[67,y+5],[79,y],[91,y-5]],accent,3)
    def microphone():
        rect(52,36,23,38,'none',white,3,11);line([[44,58],[44,67],[50,79],[64,84],[77,78],[83,66],[83,58]],accent,3)
        line([[64,84],[64,91]],white,3)
    def heart(x=64,y=61,s=24):
        poly([[x,y+s],[x-s,y],[x-s,y-s*.45],[x-s*.45,y-s*.7],[x,y-s*.25],[x+s*.45,y-s*.7],[x+s,y-s*.45],[x+s,y]],accent)
    def sax():
        line([[51,40],[65,40],[70,48],[63,73],[67,84],[78,85],[85,78],[85,58]],white,7)
        poly([[76,54],[97,54],[92,66],[82,66]],accent);circle(64,53,2,accent,'none');circle(62,62,2,accent,'none')
        line([[36,59],[36,43],[46,39]],accent,2.5);circle(32,61,4,accent,'none')
    glyph = index+1 if index<24 else identifier
    if glyph==1:building()
    elif glyph==2:
        rect(31,43,43,31,'none',white,2.5,5);poly([[41,74],[41,84],[54,74]],white);arc(77,51,13,-55,55);arc(77,51,22,-55,55)
    elif glyph==3:
        rect(38,37,52,48,'none',white,3,10);rect(45,47,38,19,accent,'none',r=3);circle(48,76,3,accent,'none');circle(80,76,3,accent,'none');line([[46,86],[40,93]],white);line([[82,86],[88,93]],white)
    elif glyph==4:
        rect(34,53,61,32,'none',white,2.5);poly([[32,51],[38,38],[91,38],[98,51]],accent);rect(43,62,14,23,accent,'none');rect(66,62,20,13,'none',white,2)
    elif glyph==5:
        line([[27,74],[65,44],[102,74]],white,4);line([[38,74],[38,87],[92,87],[92,74]],accent);line([[65,44],[65,34]],accent);arc(65,35,13,-160,-20)
    elif glyph==6:badge_star()
    elif glyph==7:
        for a in range(0,360,60):
            v=math.radians(a);x,y=64+27*math.cos(v),63+27*math.sin(v);line([[64,63],[x,y]],white,3)
        circle(64,63,7,accent,'none')
    elif glyph==8:
        rect(33,38,62,48,'none',white,3,3)
        for x in (44,57,70,83):line([[x,40],[x,85]],accent,3)
    elif glyph==9:
        line([[30,87],[30,59],[46,67],[46,50],[63,59],[63,43],[88,43],[88,87],[30,87]],white)
        rect(69,30,10,12,accent,'none');rect(39,73,9,8,accent,'none');rect(57,73,9,8,accent,'none')
    elif glyph==10:tree()
    elif glyph==11:poly([[55,36],[73,36],[73,53],[91,53],[91,72],[73,72],[73,90],[55,90],[55,72],[37,72],[37,53],[55,53]],accent)
    elif glyph==12:
        circle(64,42,7,'none',white);line([[64,49],[64,86],[47,81],[35,66]],white,4);line([[64,86],[82,81],[94,66]],white,4);line([[47,60],[81,60]],accent,3);poly([[30,66],[41,64],[37,75]],accent);poly([[98,66],[87,64],[93,75]],accent)
    elif glyph==13:
        poly([[29,66],[99,66],[85,86],[43,86]],'none',white,3);rect(43,47,38,18,'none',accent);rect(54,36,15,10,accent,'none');line([[26,91],[39,87],[52,91],[65,87],[78,91],[96,87]],accent,2)
    elif glyph==14:crate();crate(63,39)
    elif glyph==15:waves();poly([[53,56],[67,49],[80,56],[67,62]],white);poly([[80,56],[89,50],[89,62]],white)
    elif glyph==16:bottle()
    elif glyph==17:
        rect(42,45,43,39,'none',white,3,5);rect(52,37,24,8,accent,'none');line([[49,59],[78,59]],accent,3);line([[52,71],[60,66],[69,71],[77,66]],white,2)
    elif glyph==18:
        line([[33,42],[33,77],[46,77],[46,50],[81,50],[81,85]],white,7);circle(81,68,12,dark,accent);line([[81,57],[81,79]],accent,2);line([[70,68],[92,68]],accent,2)
    elif glyph==19:
        line([[32,48],[32,86]],white,4);line([[32,74],[96,74],[96,87]],white,4);rect(38,57,18,13,accent,'none',r=3);rect(59,54,30,16,'none',accent,2,2);line([[64,36],[64,47]],accent);line([[59,41],[69,41]],accent)
    elif glyph==20:waves();line([[45,43],[41,36],[46,30]],white,2);line([[66,43],[62,36],[67,30]],white,2);line([[86,43],[82,36],[87,30]],white,2)
    elif glyph==21:microphone()
    elif glyph==22:
        rect(33,36,62,54,'none',white,3,5);circle(64,63,20,'none',accent,3);circle(64,63,6,accent,'none')
        for a in range(0,360,90):v=math.radians(a);line([[64+8*math.cos(v),63+8*math.sin(v)],[64+17*math.cos(v),63+17*math.sin(v)]],white,3)
    elif glyph==23:
        line([[53,36],[75,36]],white,3);poly([[57,36],[57,54],[38,84],[90,84],[71,54],[71,36]],'none',white,3);poly([[48,71],[80,71],[86,80],[42,80]],accent);circle(62,65,3,accent,'none')
    elif glyph==24:
        circle(64,55,17,'none',accent,3);line([[29,87],[29,71],[64,37],[99,71],[99,87]],white,3);line([[64,37],[64,87]],white,2);line([[45,56],[45,87]],white,2);line([[83,56],[83,87]],white,2);line([[29,73],[99,73]],white,2)
    elif category=='route':
        variant=index-24;line([[34,83],[34,63],[64,63],[64,42],[91,42]],white,4);line([[64,63],[90,83]],accent,3);circle(34,83,6,accent,'none');circle(91,42,7,'none',accent,3);circle(90,83,4,white,'none');text(64,85,['MID','LOW','UND','SKY','ROY','FUN'][variant],10,accent)
    elif category=='finish':
        level=index-29;poly([[44,38],[84,38],[80,63],[72,75],[56,75],[48,63]],'none',white,3);line([[44,44],[34,44],[37,60],[47,64]],accent);line([[84,44],[94,44],[91,60],[81,64]],accent);line([[64,75],[64,87]],white,4);line([[50,89],[78,89]],white,4)
        for k in range(level):circle(49+(3-level)*5+k*10,52,2.5,accent,'none')
    elif identifier=='block_888':building();poly([[79,68],[87,77],[101,57]],'none','#73E5AC',5)
    elif identifier=='recruit_lektra':poly([[68,33],[43,65],[60,65],[52,92],[87,53],[69,53]],accent);circle(94,77,8,'none',white,2);line([[94,72],[94,82]],white,2);line([[89,77],[99,77]],white,2)
    elif identifier=='recruit_baba':
        circle(64,61,17,'none',white,3);circle(64,61,7,accent,'none');line([[47,61],[31,51],[31,39]],accent,3);line([[81,61],[97,51],[97,39]],accent,3);line([[47,61],[34,79]],white,3);line([[81,61],[94,79]],white,3);circle(31,38,5,accent,'none');circle(97,38,5,accent,'none')
    elif identifier=='first_throne':
        poly([[42,83],[42,42],[54,48],[64,34],[74,48],[86,42],[86,83]],'none',white,3);rect(47,64,34,13,accent,'none');line([[36,59],[36,87]],accent,5);line([[92,59],[92,87]],accent,5);line([[42,85],[86,85]],white,4)
    elif identifier=='sax_pacifist':sax();heart(38,79,8)
    elif identifier=='secret_rooftop':ladder()
    elif identifier=='secret_mart':door();text(61,56,'%',19,accent)
    elif identifier=='secret_police':door();circle(59,57,8,accent,'none')
    elif identifier=='secret_park':
        for y in (46,59,72):
            for x in (32,49,66,83):rect(x,y,15,11,'none',dim,1.5)
        poly([[57,40],[80,51],[69,63],[84,79],[53,90],[45,68]],dark);line([[61,45],[55,57],[66,67],[57,82]],accent,4)
    elif identifier=='secret_aquaworld':
        poly([[32,44],[92,44],[102,64],[42,64]],'none',white,2.5);line([[64,44],[58,51],[73,55],[61,64]],accent,3);line([[64,72],[64,89]],white,3);poly([[57,82],[64,92],[71,82]],accent)
    elif identifier=='secret_juvenium':door();line([[50,60],[71,60]],accent,3);line([[60,50],[60,70]],accent,3)
    elif identifier=='secret_ktv':door();text(62,58,'VIP',10,accent)
    elif identifier=='secret_reformatory':
        line([[33,84],[94,84]],white,3);rect(35,45,12,30,accent,'none');rect(53,34,15,41,'none',white,2);rect(76,51,17,24,accent,'none');line([[50,89],[60,82],[69,89],[79,82]],accent,2)
    elif identifier=='secret_storage':
        poly([[28,85],[51,57],[70,85]],'none',white,3);poly([[53,85],[82,48],[103,85]],'none',accent,3);circle(42,43,8,accent,'none');line([[37,91],[92,91]],white,2)
    else:door()
    label = ('B'+str(index+1).zfill(2)) if index<24 else ['I','II','III','IV'][index-30] if category=='finish' else 'DISCOVER' if category=='secret' else 'NO KILL' if category=='challenge' else 'UNLOCK'
    label = {'route_mid':'MID','route_low':'LOW','route_underground':'UNDER','route_skyline':'SKYLINE','route_royale':'ROYALE','route_funiculus':'FUNICULUS',
             'block_888':'BLOCK 888','recruit_lektra':'L.EKTRA','recruit_baba':'BA BA','first_throne':'THRONE',
             'secret_block':'STAIRS','secret_mart':'MART','secret_rooftop':'LADDER','secret_police':'POLICE',
             'secret_park':'WALL','secret_aquaworld':'GLASS','secret_juvenium':'WARD','secret_ktv':'VIP',
             'secret_reformatory':'STREETS','secret_storage':'DESERT'}.get(identifier,label)
    if category=='secret': label='DISCOVER'
    if category=='route': label='UNLOCK'
    label={'recruit_spinal':'SPINAL','recruit_rondo':'RONDO'}.get(identifier,label)
    text(64,107,label,9,accent)
    if locked:
        def grey(c):
            if not c.startswith('#'):return c
            v=[int(c[i:i+2],16) for i in (1,3,5)];g=int((v[0]*.21+v[1]*.72+v[2]*.07)*.62);return '#'+('%02X'%g)*3
        for c in cmds:
            for k in ('fill','stroke'):c[k]=grey(c.get(k,'none'))
        circle(94,91,16,'#111C2C','#8493A8',1.8);rect(86,88,16,13,'#8493A8','none',r=2);arc(94,88,5,180,360,'#8493A8',2.5);circle(94,94,1.7,'#111C2C','none')
    def svg(c):
        common=f'fill="{c.get("fill","none")}" stroke="{c.get("stroke","none")}" stroke-width="{c.get("sw",0)}" stroke-linejoin="round" stroke-linecap="round"'
        if c['kind']=='rect':return f'<rect x="{c["x"]}" y="{c["y"]}" width="{c["w"]}" height="{c["h"]}" rx="{c["r"]}" {common}/>'
        if c['kind']=='circle':return f'<circle cx="{c["x"]}" cy="{c["y"]}" r="{c["r"]}" {common}/>'
        if c['kind']=='text':return f'<text x="{c["x"]}" y="{c["y"]}" fill="{c["fill"]}" font-size="{c["size"]}" font-family="Consolas,monospace" font-weight="bold" text-anchor="middle" dominant-baseline="central">{html.escape(c["text"])}</text>'
        tag='polygon' if c['kind']=='poly' else 'polyline';pts=' '.join(f'{x:.2f},{y:.2f}' for x,y in c['points']);return f'<{tag} points="{pts}" {common}/>'
    state='locked' if locked else 'unlocked';folder=out/'svg'/state;folder.mkdir(parents=True,exist_ok=True)
    (folder/(identifier+'.svg')).write_text('<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 128 128">\n<title>'+html.escape(title)+'</title>\n'+'\n'.join(map(svg,cmds))+'\n</svg>\n',encoding='utf-8')
    recipes.append(dict(id=identifier,state=state,title=title,commands=cmds))
    return category

manifest=[]
for i,(identifier,title) in enumerate(catalogue):
    category=badge(identifier,title,i)
    badge(identifier,title,i,True)
    manifest.append(dict(id=identifier,title_en=title,category=category,
        svg=f'svg/unlocked/{identifier}.svg',svg_locked=f'svg/locked/{identifier}.svg',
        png_128=f'png128/unlocked/{identifier}.png',png_256=f'png256/unlocked/{identifier}.png',
        png_locked_128=f'png128/locked/{identifier}.png',png_locked_256=f'png256/locked/{identifier}.png'))
(out/'manifest.json').write_text(json.dumps({'format':'paprium-local-icon-map-v1','count':len(manifest),'artwork_license':'CC0-1.0','launcher_import_format':False,'icons':manifest},indent=2),encoding='utf-8')
(out/'render-recipes.json').write_text(json.dumps(recipes,separators=(',',':')),encoding='utf-8')
print('Created',len(manifest),'original badge pairs (SVG + render recipes).')
