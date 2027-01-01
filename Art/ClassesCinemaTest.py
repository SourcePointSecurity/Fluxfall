"""Cross-check 3D rehearsals against the native painter and exercise the 120-class roster.

Build Rounds/ClassPlanner.cmd --check first. The browser runs headless and offline.
Use --page with an extracted Handbook/Classes.html to verify the packaged page.
"""
from __future__ import annotations
import argparse
import os
from pathlib import Path
import subprocess
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / 'Saved/HighSeas/ClassPlanner/ClassScreenProbe.exe'

def require(ok,why):
    if not ok:
        raise ValueError(why)

def compare_frames(page, native):
    if not native.is_file():
        raise FileNotFoundError(f'Build Rounds/ClassScreenProbe.cpp as C++20 first: {native}')
    raw = subprocess.check_output([native.resolve()], encoding='ascii', timeout=240)
    samples = {}
    for item in raw.splitlines():
        key, frame, width, fingerprint, *color = item.split()
        entry = key, int(frame), int(width)
        require(entry not in samples and len(color)==96, f'Invalid native sample {entry}')
        samples[entry] = int(fingerprint), list(map(int,color))
    require(len(samples)==4301, f'Expected 4,301 samples, got {len(samples)}')
    # Compare every marker. Also seek to both ends of the longest entries
    # and to demonstrated actions at full size. Opaque RGBA bytes, no PNGs.
    page.evaluate("""async()=>{
      await nativeCinema.load();
      for(const key of ['power22','power120','power024','path68','path360','echo344','echo1800','skill413','skill2160','form137','form720','x'])
       if(nativeCinema.view(key,45,640))throw Error('Accepted '+key);
      for(const [frame,width] of [[-1,640],[84,640],[45,639],[45,1279],[1.5,640]])
       if(nativeCinema.view('power24',frame,width))throw Error('Invalid camera input');
      window.sampleCinema=(entries)=>entries.map(([key,n,w])=>{
       const image=nativeCinema.view(key,n,w);
       if(!image||image.width!==w||image.height!==w*9/16)throw Error('Bad image '+key);
       const h=image.height,pixels=new Uint32Array(image.data.buffer,image.data.byteOffset,w*h);
       const sums=new Uint32Array(96);
       let check=2166136261;
       for(let y=0;y<h;y++){
        const row=8*Math.floor(4*y/h);
        for(let x=0;x<w;x++){
         const p=pixels[x+y*w];
         if((p>>>24)!==255)throw Error('Transparency '+key);
         const i=3*(row+Math.floor(8*x/w));
         sums[i]+=p&255;sums[i+1]+=(p>>>8)&255;sums[i+2]+=(p>>>16)&255;
         check=Math.imul(check^p,16777619);
        }
       }
       return [check>>>0,...sums];
      });
    }""")
    exact = 0
    worst = 0.0
    markers, signatures = set(), set()
    keys = sorted(samples)
    for start in range(0,len(keys),80):
        chunk = keys[start:start+80]
        actual = page.evaluate('batch=>sampleCinema(batch)',chunk)
        require(len(chunk)==len(actual),'Missing browser sample')
        for entry,(checksum,*color) in zip(chunk,actual):
            key,frame,width=entry
            want,sums = samples[entry]
            require(len(color)==len(sums),'Pixel table is incomplete')
            if width==640:
                require(frame==45,'Unexpected effect marker')
                markers.add(key)
                signatures.add(checksum)
            if checksum==want:
                require(color==sums,'Checksums matched different samples')
                exact+=1
            else:
                pixels=width*(width*9//16)//32
                errors=[abs(x-y)/pixels for x,y in zip(color,sums)]
                require(max(errors)<2 and sum(errors)/96<.1, f'Frame mismatch {entry}, peak {max(errors):.3f}')
                worst=max(worst,max(errors))
        if start and start%800==0:
            print('Matched',start+len(chunk),'frames',flush=True)
    require(len(markers)==4171 and len(signatures)==4171,'Non-distinct live marker images')
    print(f'PASS native vs browser {len(samples)} images, {exact} matching checksums, '
          f'{len(markers)} distinct action markers, peak cell error {worst:.4f}/255',flush=True)

def catalog(page):
    # Quantitative equipment bonuses come from the native rank table. Verify
    # the browser can expose every matching set and preserve every build code.
    report=page.evaluate("""()=>{
      const verify=(ok,why)=>{if(!ok)throw Error(why)};
      let skills=0,forms=0,kits=0,chains=0,paths=0;
      const edges=new Map(),marks=new Set(),structures=new Set();
      for(let i=0;i<roles.length;i++){
       const r=roles[i],kit=r.kit;
       verify(!!r.chain===(i>=23),'Signature '+i);
       if(r.chain){
        chains++;structures.add(r.chain.pattern);
        verify(r.chain.prompt===r.highlight.caption&&r.highlight.frame===45,'Incorrect transformation '+i);
        verify(r.chain.pet===[r.chain.first,r.chain.then].includes('Pet assist'),'Partner '+i);
       }
       verify(kit.melee.length===4&&kit.guns.length===2&&kit.spells.length===2,'Equipment '+i);
       marks.add(kit.crest);
       for(const edge of kit.melee){
        edges.set(edge,(edges.get(edge)||0)+1);
        verify(preview(i,hot(edge),-1).show,'Melee search '+i);
       }
       for(let n=0;n<33;n++){
        const match=preview(i,hot(nodeAt(r,n).name),-1);
        verify(match.show&&match.n===n&&!match.mode,'Skill search '+i+'/'+n);skills++;
       }
       for(let k=0;k<3;k++){
        const series=r.lanes[k].sequence||[];
        verify(series.length===(i>=96?2:0),'Manual path steps '+i);
        for(const [index,step] of series.entries())
         verify(preview(i,(index?'finish ':'reply ')+hot(step.name),-1).n===k,'Follow-up search '+step.name);
        const tree=path(20,k),ext=nextMastery({m:30,p:20,n:30+k,forms:automatic()},tree,k);
        const max={op:20,m:30,p:20,r:tree,pins:Plan.pin(tree,automatic(),k),...ext};
        const code=Plan.encode(i,max),again=Plan.decode(code);
        verify(again&&again.id===i&&Plan.encode(i,again)===code&&code.length<=78,'Mastery code '+i+'/'+k);
        paths++;
        for(let j=1;j<=2;j++){
         const hit=preview(i,'form '+hot(r.lanes[k].forms[j-1].name),-1);
         verify(hit.show&&hit.n%3===k&&hit.mode===j,'Form search '+i+'/'+k+'/'+j);forms++;
        }
        for(let m=1;m<=30;m++)for(let mask=0;mask<16;mask++){
         const picks=[1,2,4,8].map(p=>!!(mask&p)),v=gearSetup(i,m,picks,tree);
         const count=picks.filter(Boolean).length;
         const expected=m<5||count<2?0:m<15?3:m<30?6:9;
         const damage=m<2?0:m<8?3:m<16?5:m<25?7:9;
         verify(count===v.matches&&v.crest===expected&&v.damage===damage&&v.armor===Math.ceil(damage/2),'Affinity');
         verify(Math.abs(v.wait-v.rest*(1-expected/100))<1e-6,'Crest cooldown');
         kits++;
        }
       }
      }
      verify(chains===97&&structures.size===14&&edges.size===30&&marks.size===120,'Class library incomplete');
      verify(skills===3960&&paths===360&&forms===720&&kits===172800,'Search count');
      return {classes:roles.length,skills,forms,paths,chains,kits,families:edges.size};
    }""")
    print('PASS exact searches, signature sequences, equipment and codes',report,flush=True)

def controls(page,views):
    js,wait,button = page.evaluate,page.wait_for_function,page.locator
    key=page.keyboard.press
    def press(*bits):
        js('bits=>hardware.buttons.forEach((b,i)=>b.pressed=bits.includes(i))',bits)
        wait('bits=>ready&&savedKeys.every((down,i)=>down===bits.includes(i))',arg=bits)
    def tap(*bits):
        press(*bits)
        press()
    def screen(name,width,height):
        page.set_viewport_size(dict(width=width,height=height))
        wait('()=>document.documentElement.scrollWidth<=innerWidth+1')
        if views:
            page.screenshot(path=views/(name+'.png'),animations='disabled')
    def loaded(expected):
        wait('k=>player.key===k&&canSeek()&&film.readyState>=2',arg=expected)
        require(js("film===rehearsal&&!$('rehearsal').hidden&&video.hidden&&film.key===player.key"),expected)
    def remain(baseline):
        require(js('JSON.stringify(books)')==baseline,'Playback or gear selection edited a skill')
    def change(key):
        js("key=>{location.hash='#play/'+key}",key)
        loaded(key)
    start=js('JSON.stringify(books)')
    button('#roles [data-id="3"]').focus()
    for who in (27,51,75,99,3):
        key('PageDown')
        require(js("id===+document.activeElement.dataset.id&&id")==who,f'Sheet {who}')
    key('PageUp')
    require(js('id')==99,'Reverse sheet')
    key('/')
    page.keyboard.type('Stormpilot')
    key('Enter')
    require(js('id===119&&document.activeElement.dataset.id==="119"'),'Search final class')
    button('#showAll').click()
    button('#classSheets button').nth(1).click()
    require(js("id===24&&$('chainOrder').textContent==='Spell → Gun hit'"),'Water sheet')
    screen('WaterDesk',1440,900)
    button('#classSheets button').nth(3).click()
    require(js("id===72&&role().chain.pet"),'Companion sheet')
    screen('CompanionDesk',390,844)
    key('g')
    require(js("$('gearDesk').open&&document.activeElement===gearButtons[0]"),'Gear shortcut')
    key('ArrowDown');key('Enter')
    require(js("outfits[72].join(',')==='false,true,false,false'"),'Match melee only')
    key('Escape')
    remain(start)
    page.set_viewport_size(dict(width=1366,height=768))
    js("connected=true")
    wait('ready')
    press(8);press(8,13);press(8);press()
    require(js("id===96&&role().lanes[0].sequence.length===2"),'Controller High Seas page')
    screen('HighSeasDesk',1366,768)
    press(8);press(8,13);press(8);press()
    require(js('id===0'),'Controller sheet wrap')
    press(8);press(8,12);press(8);press()
    require(js('id===96'),'Reverse High Seas page')
    press(8);press(8,12);press(8);press()
    require(js('id===72'),'Controller reverse sheet')
    # Releasing X after View + X must never refund a point.
    press(2);press(2,8);press(2);press()
    require(js("$('gearDesk').open"),'Controller kit')
    tap(3)
    require(js('outfits[72].every(Boolean)'),'All gear')
    tap(13);tap(0)
    require(js('!outfits[72][1]&&outfits[72][0]'),'Controller category')
    tap(1)
    wait("!$('gearDesk').open")
    remain(start)
    button('#mastery').select_option('30')
    tap(8,2)
    wait("$('gearDesk').open")
    tap(3)
    require(js("$('gearWait').textContent.includes('−9%')&&$('gearBuff').textContent.includes('5%')"),'Full crest')
    screen('Crest',390,844)
    tap(1)
    wait("!$('gearDesk').open")
    baseline=js('JSON.stringify(books)')
    tap(6,3)
    loaded('power72')
    require(js("film.paused&&film.currentTime===0&&$('clipDetail').textContent.includes('Equip a companion')"),'Reduced motion start')
    tap(5)
    require(js('player.atCue&&film.frame===45'),'Controller marker')
    screen('CompanionMotion',1366,768)
    tap(9)
    require(js('film.paused&&film.playbackRate===.5'),'Controller half speed')
    tap(2)
    wait('!film.paused&&film.frame>46')
    tap(2)
    wait('film.paused')
    tap(5)
    for code,number in [('.',46),(',',45),(',',44)]:
        key(code)
        require(js('film.frame')==number,'Single-frame seek')
    wait('scrub.armed')
    js("hardware.axes[2]=.98")
    wait("scrub.axis==='seek'&&film.frame>=47")
    js("hardware.axes[2]=0")
    wait('!scrub.axis&&scrub.armed')
    tap(3,5);loaded('path218')
    tap(13);loaded('skill1298')
    tap(12);loaded('echo1094')
    tap(11);loaded('path218')
    tap(10);loaded('skill1296')
    remain(baseline)
    tap(1);wait('!sheet.open&&!player.key')
    js("connected=false");wait("!ready")
    for name,w,h in [('WaterRehearsal',1440,900),('WaterMobile',320,640)]:
        if js('player.key')!='power24':change('power24')
        key('v')
        screen(name,w,h)
        require(js("film.paused&&film.frame===45&&player.atCue"),'Water cue')
    page.set_viewport_size(dict(width=1440,height=900))
    for item in ('power23','power25','power26','power48','power72','power79','power95',
                 'path69','path287','form138','form575','skill414','skill1727','echo345','echo1439',
                 'power96','path288','form576','skill1728','echo1440','power119','path359','form719','skill2159','echo1799'):
        change(item)
        require(js('film.paused&&film.currentTime===0'),'Reduced-motion switch '+item)
        button('#cueClip').click()
        require(js('player.atCue&&film.frame===45'),'Pointer marker '+item)
        button('#filmSeek').focus()
        key('Home')
        require(js('film.frame===0'),'Seek to start '+item)
        key('End')
        require(js('film.frame===83'),'Seek to end '+item)
        key('v')
        require(js('film.frame===45'),'Keyboard marker '+item)
        if item=='echo1439':screen('Shipwright',1280,720)
    remain(baseline)
    page.emulate_media(reduced_motion='no-preference')
    change('power26')
    wait('!film.paused&&film.frame>=2')
    page.emulate_media(reduced_motion='reduce')
    wait('film.paused')
    js("location.hash='#play/path09'")
    wait("film===video&&canSeek()&&film.paused&&player.key==='path09'")
    change('skill1727')
    require(js("film===rehearsal&&film.paused&&film.frame===0&&!video.getAttribute('src')"),'Legacy transition')
    key('Escape')
    wait('!sheet.open&&film===video&&rehearsal.readyState===0&&rehearsal.canvas.hidden')
    remain(baseline)
    print('PASS five sheets, controller shortcuts, crest preview, reduced motion, seeking, legacy fallback and unchanged drafts',flush=True)

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--page',type=Path,default=ROOT/'Previews/Classes.html')
    cli.add_argument('--native',type=Path,default=BIN)
    cli.add_argument('--views',type=Path)
    modes=cli.add_mutually_exclusive_group()
    modes.add_argument('--pixels-only',action='store_true')
    modes.add_argument('--controls-only',action='store_true')
    args=cli.parse_args()
    if args.views:args.views.mkdir(parents=True,exist_ok=True)
    with sync_playwright() as pw:
        choices=[os.environ.get('BROWSER_BIN',''), 'C:/Program Files/Google/Chrome/Application/chrome.exe',
                 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',pw.chromium.executable_path]
        executable=next((path for path in choices if Path(path).is_file()),None)
        browser=pw.chromium.launch(headless=True,executable_path=executable,
                                    args=['--disable-gpu','--disable-background-networking'])
        try:
            page=browser.new_page(viewport={'width':1440,'height':900},offline=True,reduced_motion='reduce')
            issues=[]
            page.set_default_timeout(12000)
            page.on('pageerror',lambda e:issues.append(str(e)))
            page.on('request',lambda r:None if r.url.startswith(('file:','data:')) else issues.append(r.url))
            page.add_init_script("""window.connected=false;
             window.hardware={index:1,id:'Class probe',connected:true,mapping:'standard',
              buttons:Array.from({length:17},()=>({pressed:false,value:0})),axes:[0,0,0,0]};
             Object.defineProperty(navigator,'getGamepads',{value:()=>connected?[null,hardware]:[]});""")
            page.goto(args.page.resolve().as_uri(),wait_until='load')
            if not args.pixels_only:
                catalog(page)
                controls(page,args.views)
            if not args.controls_only:compare_frames(page,args.native)
            require(not issues,issues)
        finally:
            browser.close()

if __name__=='__main__':
    main()
