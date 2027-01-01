"""Build or verify the self-contained melee trainer from live portable rules.

    python -B Art/CheckEdgeArts.py --build
    python -B Art/CheckEdgeArts.py
    python -B Art/CheckEdgeArts.py --browser [--shots]

Uses a C++20 compiler and Pillow with WebP support. The optional browser
check uses Playwright and a fresh, offline Chromium context. No game
profile is opened. Build intermediates stay in Saved under the project.
"""
from pathlib import Path
import argparse
import base64
import hashlib
import io
import json
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from PIL import Image

sys.dont_write_bytecode=True
ART=Path(__file__).resolve().parent
ROOT=ART.parent
PROJECT=ROOT if (ROOT/'Source/Flux/EdgeLaw.h').exists() else ROOT.parents[2]
sys.path.insert(0,str(PROJECT/'Rounds'))
from VerifyMotion import environment

FAMILIES,VARIANTS,TIERS=30,12,7
WEAPONS,FORMS=FAMILIES*VARIANTS,FAMILIES*2
FITS=FAMILIES*sum(2<<i for i in range(TIERS))

def require(flag,reason):
    if not flag:
        raise ValueError(reason)

def run_native():
    env=environment()
    work=PROJECT/'Saved/ArmatureChecks/Techniques'
    work.mkdir(parents=True,exist_ok=True)
    roots=list(dict.fromkeys([ROOT/'Source/Flux',PROJECT/'Source/Flux']))
    with tempfile.TemporaryDirectory(dir=work,prefix='trainer-') as directory:
        env.update(TEMP=directory,TMP=directory)
        if os.name=='nt':
            compiler=shutil.which('cl',path=env.get('Path',env.get('PATH')))
            require(compiler,'C++20 compiler missing')
            binary=Path(directory)/'Study.exe'
            args=[compiler,'/nologo','/std:c++20','/O2','/W4','/WX','/UNDEBUG','/EHsc',
                  *('/I'+str(p) for p in roots),'/Fe:'+str(binary)]
        else:
            binary=Path(directory)/'Study'
            args=['c++','-std=c++20','-O2','-UNDEBUG',*('-I'+str(p) for p in roots),'-o',str(binary)]
        subprocess.run([*args,str(ART/'EdgeArtsStudy.cpp')],cwd=directory,env=env,check=True)
        report=subprocess.check_output([str(binary),'--training'],cwd=directory,env=env,text=True,encoding='utf8')
    first,*data=report.splitlines()
    require(first=='PASS weapons=360 choices=420 routes=46080 profiles=6948 guards=1080 angles=260640 poses=28920 locks=2304',first)
    print(first)
    return data

def names():
    source=(PROJECT/'Source/Flux/EdgeCatalog.cpp').read_text(encoding='utf-8-sig')
    def block(function,length):
        content=source.split('const TCHAR* '+function+'(',1)[1].split('};',1)[0]
        values=re.findall(r'TEXT\("([^"]+)"\)',content)
        require(len(values)==length and len(set(values))==length,function+' catalog changed or duplicate name')
        return values
    return dict(items=block('Name',WEAPONS),families=block('Family',FAMILIES),tabs=block('Tab',FAMILIES),traits=block('Trait',FAMILIES),
                grades=block('Grade',6),perks=block('Perk',VARIANTS))

def collect(rows):
    db=names()
    db.update(weapons=[],tiers=[],profiles=[[] for _ in range(FAMILIES)],traces=[],cueIDs=[],banks=[],
              classes=[],flights=[None]*FORMS,
              nodes=[[[] for _ in range(TIERS)] for _ in range(FAMILIES)],runes=[[] for _ in range(FORMS)])
    fits=0
    def number(text):
        value=float(text)
        return int(value) if value.is_integer() else value
    for line in rows:
        tag,*parts=line.split('\t')
        if tag=='limits':
            require('limits' not in db and len(parts)==3,'missing secondary effect limits')
            db['limits']=list(map(number,parts))
        elif tag=='audio':
            family,start,count=map(int,parts)
            require(len(db['banks'])==family and count==(2 if family<12 else 4),'audio order')
            db['banks'].append([len(db['cueIDs']),count])
            db['cueIDs'].extend(range(start,start+count))
        elif tag=='classes':
            family=int(parts[0])
            roles=parts[1:]
            require(len(db['classes'])==family and len(set(roles))==len(roles) and all(roles),'class order')
            require(bool(roles) and (family<12 or len(roles)==(10 if family<24 else 20)),'affinity count')
            db['classes'].append(sorted(roles))
        elif tag=='tier':
            index,title,mk,threshold,hint=parts
            require(len(db['tiers'])==int(index),'tier order')
            db['tiers'].append([title,int(mk),int(threshold),hint])
        elif tag=='node':
            family,row,side=map(int,parts[:3])
            bucket=db['nodes'][family][row]
            require(len(bucket)==side and len(parts)==6 and all(parts[3:]),'node order')
            bucket.append(parts[3:])
        elif tag=='fit':
            family,row,code=map(int,parts[:3])
            builds=db['profiles'][family]
            if row==len(builds):
                builds.append([])
            require(len(builds[row])==code,'route order')
            values=list(map(number,parts[3:]))
            require(len(values)==13 and 1<=values[1]<=7 and 0<=values[2]<=6 and 2.5<=values[5]<7 and
                    .49<values[6]<1.2 and 0<=values[7]<=.27 and values[8] in (0,22,40) and
                    values[10]==2.6 and values[11]<=2.35 and values[12]<=1.88,'fit bounds')
            builds[row].append(values)
            fits+=1
        elif tag=='weapon':
            require(len(db['weapons'])==int(parts[0]) and len(parts)==16,'weapon order')
            weapon=list(map(number,parts[1:]))
            require(0<weapon[3]<500 and 0<weapon[4]<1 and 0<weapon[5]<90 and 1<=weapon[6]<=7 and
                    all(0<first<700 for first in weapon[7:]),'normal attack or diagram bounds')
            db['weapons'].append(weapon)
        elif tag=='rune':
            mode,branch=map(int,parts[:2])
            rule=list(map(number,parts[2:]))
            require(16<=mode<24 and branch==len(db['runes'][mode]) and len(rule)==7,'follow-up order')
            seconds,radius,power,counter,block,boss,cap=rule
            require(0<seconds<=3 and 0<=radius<=400 and 0<=power<=1.1 and abs(counter-power*.91)<.0001 and
                    0<=boss<=block<=60 and 0<=cap<=5 and bool(cap)==bool(power),'follow-up bounds')
            db['runes'][mode].append(rule)
        elif tag=='flight':
            mode,kind,delay,duration,radius,power,counter,limit,lanes,frames=map(number,parts)
            require(24<=mode<FORMS and mode%2 and db['flights'][mode] is None,'duplicate delayed strike')
            require(0<=kind<=6 and 0<=delay<=.4 and .1<=duration<=.9 and 1<=limit<=6 and
                    1<=lanes<=3 and frames==math.ceil(duration*72) and 0<radius<=550 and
                    0<power<=1.2 and abs(counter-.91*power)<.0001,'delayed strike bounds')
            db['flights'][mode]=dict(kind=kind,delay=delay,duration=duration,span=radius,
                                     power=power,riposte=counter,limit=limit,lanes=lanes,frames=frames,paths=[])
        elif tag=='motion':
            mode,lane=map(int,parts[:2])
            travel=db['flights'][mode]
            require(travel and len(travel['paths'])==lane,'motion order')
            coords=list(map(number,parts[2:]))
            require(len(coords)==3*(travel['frames']+1) and all(abs(v)<500 for v in coords),'sample bounds')
            travel['paths'].append(coords)
        elif tag=='trace':
            require(len(db['traces'])==int(parts[0]) and len(parts)==124,'trace order')
            db['traces'].append(list(map(number,parts[1:])))
        else:
            raise ValueError('unknown row '+tag)
    require(fits==FITS and all([len(t) for t in c]==[2,4,8,16,32,64,128] for c in db['profiles']),'progression coverage')
    require(len(db['weapons'])==WEAPONS and len(db['traces'])==FORMS and len(db['tiers'])==TIERS and
            all(len(t)==2 for c in db['nodes'] for t in c),'catalog completeness')
    require(len(set(t[0] for c in db['nodes'] for t in c[0]))==FORMS,'unique art names')
    require(db.get('limits')==[140,180,1.2] and
            all(len(rules)==(3 if 16<=i<24 else 0) for i,rules in enumerate(db['runes'])),'rune coverage')
    require(all((f is not None)==(i>24 and i%2==1) and (not f or len(f['paths'])==f['lanes'])
                for i,f in enumerate(db['flights'])),'mechanical effect coverage')
    require(db['cueIDs']==list(range(1496,1512))+list(range(1652,1660))+list(range(2364,2412))+list(range(2814,2838)),'art audio ids')
    roles=[name for values in db['classes'] for name in values]
    require(len(set(roles))==120 and all(roles.count(name)==4 for name in set(roles)),'120 class assignments')
    require([r[2] for r in db['tiers']]==[0,12,32,110,256,660,2120],'unlock thresholds')
    require('Contact(bool Heavy){return Heavy?.58f:.42f;}' in
            (PROJECT/'Source/Flux/BladeView.h').read_text(encoding='utf-8-sig'),'update contact preview')
    return db

def embedded(source):
    return base64.b64encode(source).decode('ascii')

def cards():
    # Retain the full 720 × 360 inspection resolution and alpha cutout.
    # A single page can be moved anywhere without its source image folder.
    seen=set()
    result=[]
    for item in range(WEAPONS):
        path=ROOT/'Content/Portraits'/f'Tackle{item:02d}.png'
        with Image.open(path) as source:
            require(source.size==(720,360) and source.mode=='RGBA',path.name)
            mask=source.getchannel('A')
            require(mask.getextrema()==(0,255) and mask.getbbox() is not None,path.name+' alpha')
            encoded=io.BytesIO()
            source.save(encoded,format='WEBP',quality=88,method=4)
            raw=encoded.getvalue()
            signature=hashlib.sha256(raw).digest()
            require(signature not in seen,path.name+' duplicate image')
            seen.add(signature)
            result.append(embedded(raw))
    return result

def page(db):
    atlas=(ROOT/'Content/Portraits/EdgeArts.png').read_bytes()
    require(atlas.startswith(b'\x89PNG') and struct.unpack('>II',atlas[16:24])==(1024,3840) and atlas[25]==6,'atlas dimensions')
    cues=[(ROOT/'Content/Audio'/f'{cue}.pcm').read_bytes() for cue in db['cueIDs']]
    require(len(set(cues))==96 and all(12000<len(c)<96000 and len(c)%2==0 for c in cues),'sound cue files')
    db['cues']=list(map(embedded,cues))
    db['cards']=cards()
    source=(ART/'EdgeArts.html.in').read_text(encoding='utf-8-sig')
    require(source.count('@@DB@@')==1 and source.count('@@ATLAS@@')==1,'trainer placeholders')
    blob=json.dumps(db,separators=(',',':'),ensure_ascii=True,allow_nan=False).replace('<','\\u003c')
    content=source.replace('@@DB@@',blob).replace('@@ATLAS@@',embedded(atlas))
    require(not re.search(r'(?:src\s*=|https?:|fetch\s*\(|XMLHttpRequest|localStorage|sessionStorage|import\s*\(|\.\./|file:/{2})',source,re.I),'external reference or shared data')
    require(all('id="'+name+'"' in source for name in
        ('families','form','lesson','rank','floor','beats','guard','nodes','weapon','audio','watch','answer','readout',
         'scenarios','primary','alternate','afterNote','catalog','seek','weaponArt','largeArt','bench','bankA','bankB','bankC',
         'inspect','closeBench','prevWeapon','nextWeapon','classNames')),'incomplete trainer')
    # Includes 360 full-size cutouts, 96 mono clips and the 60-technique atlas.
    # Preserve the original 15 MB per 288 weapons, including their audio and badge sheet.
    require(len(content.encode('utf8'))<15_000_000*WEAPONS//288,'trainer byte budget')
    return content.replace('\r\n','\n').encode('utf8')

def browser_check(path,shots):
    from playwright.sync_api import sync_playwright
    widths=(1440,1280,1181,1180,1024,901,900,768,621,620,430,390,360,320)
    errors=[]
    with sync_playwright() as engine:
        options=[Path(os.environ.get('ProgramFiles',''))/'Google/Chrome/Application/chrome.exe',
                 Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
        exe=next((str(p) for p in options if p.is_file()),None)
        browser=engine.chromium.launch(headless=True,executable_path=exe,
            args=['--disable-gpu','--no-first-run','--disable-background-networking','--mute-audio'])
        screen=browser.new_page(offline=True,viewport={'width':1440,'height':980},reduced_motion='reduce')
        screen.set_default_timeout(5000)
        screen.on('pageerror',lambda e:errors.append(str(e)))
        screen.on('console',lambda m:errors.append(m.text[:160]) if m.type=='error' else None)
        screen.on('request',lambda r:errors.append(r.url[:120]) if not r.url.startswith(('file:','data:')) else None)
        screen.goto(path.resolve().as_uri()+'#fit/29/11/6/127')
        require(screen.locator('#name').inner_text()=='Red moon','direct link to last technique')
        require(screen.locator('#families button:visible').count()==6,'last six families only')
        screen.keyboard.press('PageUp')
        require(screen.evaluate('state.family===17'),'page switch should retain column')
        screen.keyboard.press('PageDown')
        screen.keyboard.press('e')
        require(screen.locator('#name').inner_text()=='Wake weave','keyboard family wrap')
        screen.keyboard.press('q')
        screen.locator('#inspect').click()
        screen.locator('#largeArt').wait_for(state='visible')
        screen.keyboard.press('ArrowRight')
        require(screen.evaluate("load.weapon===348&&$('inspectName').textContent===data.items[348]"),'inspect wrap')
        screen.keyboard.press('ArrowLeft')
        screen.keyboard.press('Escape')
        require(screen.locator('#bench').is_hidden() and screen.evaluate('load.weapon===359'),'modal exit')
        screen.locator('#audio').click()
        require(screen.evaluate('voices.length===5'),'layered movement, impact and delayed sound')
        screen.locator('#alternate').click()
        require(screen.locator('#phaseLabel').text_content()=='After contact','follow-up on pointer input')
        screen.locator('#cover').click()
        require(screen.locator('#scenarios').is_hidden(),'blocked contact still offers a follow-up')
        screen.locator('#reset').click()
        screen.locator('#watch').click()
        require(screen.evaluate('state.step===1&&!state.playing'),'reduced motion')
        if screen.locator('#jump').is_visible():
            screen.locator('#jump').click()
        screen.locator('#seek').fill('347')
        require(screen.evaluate('state.phase===.347&&!state.playing'),'scrub in reduced motion mode')
        screen.emulate_media(reduced_motion='no-preference')
        screen.locator('#watch',has_text='Continue').wait_for()
        screen.locator('#watch').click()
        screen.locator('#watch',has_text='Pause').wait_for()
        require(screen.evaluate('state.playing'),'start animation without reduced motion')
        screen.emulate_media(reduced_motion='reduce')
        screen.locator('#watch',has_text='Step through').wait_for()
        require(screen.evaluate('!state.playing&&state.phase===1'),'changing motion preference during playback')
        screen.locator('#catalog').select_option('166')
        require(screen.evaluate('load.weapon===166&&state.family===13'),'global weapon picker')
        for event,x in [('pointerdown',264),('pointerup',120)]:
            screen.dispatch_event('#inspect',event,dict(pointerType='touch',pointerId=14,isPrimary=True,clientX=x,clientY=190))
        require(screen.evaluate("load.weapon===167&&!$('bench').open"),'touch swipe through one family')
        screen.locator('#rank').select_option('6')
        screen.locator('#weapon').select_option('11')
        screen.reload()
        require(screen.locator('#rank').input_value()=='6' and screen.locator('#weapon').input_value()=='11','reload fit')
        require(screen.evaluate("""async ()=>{
          const img=new Image();
          img.src=getComputedStyle(document.querySelector('#crest')).backgroundImage.slice(5,-2);
          await img.decode();return img.naturalWidth===1024&&img.naturalHeight===3840;
        }"""),'browser atlas decode')
        require(screen.evaluate("""async ()=>{
          for(let i=0;i<data.cards.length;i++){
            const card=new Image();
            card.src='data:image/webp;base64,'+data.cards[i];await card.decode();
            if(card.naturalWidth!==720||card.naturalHeight!==360)return false;
          }
          return data.cards.length===360;
        }"""),'decode all 360 Blender images')
        # Inject a standard pad only on this offline test page. The first
        # sample is deliberately held across connect and must be ignored.
        require(screen.evaluate("""()=>{
          const pad={id:'local trainer',index:0,connected:true,mapping:'standard',axes:[.9,0,0,0],
            buttons:Array.from({length:16},()=>({pressed:false,value:0}))};
          Object.defineProperty(navigator,'getGamepads',{configurable:true,value:()=>[pad]});
          const id=load.weapon;
          window.dispatchEvent(new Event('gamepadconnected'));pollPad();
          if(load.weapon!==id)return false;
          pad.axes[0]=0;pollPad();pad.axes[0]=.89;pollPad();pollPad();
          if(load.weapon!==id-11)return false;
          pad.buttons[11].pressed=true;pollPad();
          if(!$('bench').open)return false;
          pad.buttons[11].pressed=false;pad.buttons[1].pressed=true;pollPad();
          if($('bench').open)return false;
          pad.buttons[1].pressed=false;pad.buttons[7].value=.85;pollPad();
          pad.buttons[7].value=.42;pollPad();pad.buttons[7].value=.85;pollPad();
          if(state.family!==25)return false;
          pad.buttons[7].value=0;pollPad();pad.buttons[7].value=.88;pollPad();
          if(state.family!==1)return false;
          pad.connected=false;window.dispatchEvent(new Event('gamepaddisconnected'));
          return !padLast;
        }"""),'controller connect, focus, stick, inspect and analog trigger')
        for width in widths:
            screen.set_viewport_size({'width':width,'height':980})
            issues=screen.evaluate("""()=>{
              const bad=[],id=x=>document.getElementById(x);
              const check=(mode,step)=>{
                for(const el of document.querySelectorAll('body,main,nav,button,select,.tier,.labels,.bar,.card,.caption,.legend,.steps,.facts,.tabs,.timeline,.bank,.itemmeta,.plinth,dialog')){
                  if(el.clientWidth&&el.scrollWidth>el.clientWidth+2)
                    bad.push([mode,step,el.id||el.className||el.innerText.slice(0,22),el.clientWidth,el.scrollWidth]);
                }
                const area=id('sweep').getBBox();
                if(area.width&&(area.x<0||area.y<0||area.x+area.width>700||area.y+area.height>374))bad.push([mode,step,'sweep']);
                if(/undefined|NaN|Infinity/.test(document.body.innerText))bad.push([mode,step,'copy']);
              };
              for(let mode=0;mode<60;mode++){
                id('families').children[mode>>1].click();
                id('reset').click();id('form').children[mode%2].click();
                check(mode,'start');
                id('nodes').lastElementChild.lastElementChild.click();
                id('finish').click();id('beats').children[2].click();
                check(mode,'contact');
                if(mode>=16&&(mode<24||mode%2)){
                  id('primary').click();check(mode,'primary');
                  id('alternate').click();check(mode,'alternate');
                }
                if(mode%2){
                  id('inspect').click();check(mode,'close-up');id('closeBench').click();
                }
              }
              return bad.slice(0,8);
            }""")
            if issues:errors.append([width,issues])
            if shots and width in (1440,768,390):
                folder=PROJECT/'Saved/ArmatureChecks/Techniques'
                for mode in ([0,16,19,23,25,27,31,37,39,41,43,45,47,49,51,53,55,57,59] if width==1440 else [27,45]):
                    screen.evaluate("""mode=>{
                      document.querySelector('#families').children[mode>>1].click();
                      document.querySelector('#form').children[mode%2].click();
                      if(load.follow)document.querySelector('#alternate').click();
                      window.scrollTo(0,0);
                    }""",mode)
                    screen.screenshot(path=folder/f'Trainer-{width}-{mode}.png',full_page=True)
        browser.close()
    require(not errors,f'{len(errors)} browser issues {errors[:8]}')
    print(f'PASS offline trainer browser, {len(widths)*FORMS} layouts, 360 images, 0 remote requests, pointer, keys, swipe, controller, audio, reduced motion, fit reload')

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build',action='store_true',help='Regenerate Previews/EdgeArts.html')
    ap.add_argument('--browser',action='store_true',help='Check the offline guide in headless Chromium')
    ap.add_argument('--shots',action='store_true',help='Also save browser proofs under Saved/ArmatureChecks/Techniques')
    cfg=ap.parse_args()
    expected=page(collect(run_native()))
    path=ROOT/'Previews/EdgeArts.html'
    if cfg.build:
        path.parent.mkdir(exist_ok=True)
        path.write_bytes(expected)
    require(path.read_bytes().replace(b'\r\n',b'\n')==expected,'training page has drifted, rerun with --build')
    print(f'PASS EdgeArts trainer, {FITS:,} fits, {WEAPONS} portraits, {FORMS} traces, 96 cues, 26 follow-ups, {len(expected):,} bytes')
    if cfg.browser or cfg.shots:browser_check(path,cfg.shots)

if __name__=='__main__':
    main()
