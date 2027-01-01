"""Exercise the actual offline companion planner under mouse, touch and Xbox input.

python -B Art/PartnerBrowserTest.py [--screens]
Keeps the page offline. The browser runs with an isolated user directory and
the Gamepad API is replaced before the first document script runs.
"""
import argparse
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
PAGE = ROOT / "Previews/Partners.html"
SAMPLES = ROOT / "Saved/Verification/Partners"
PADS = """
const pad={buttons:Array.from({length:17},()=>({pressed:false,value:0})),
 axes:[0,0,0,0],index:3,connected:true,mapping:'standard'};
const frames=async (n=2)=>{for(let i=0;i<n;i++)await new Promise(release=>requestAnimationFrame(release))};
const contact=async (key,state,n=2)=>{
 pad.buttons[key]={pressed:state,value:Number(state)};
 await frames(n);
};
const strike=async (...keys)=>{for(const k of keys){await contact(k,true);await contact(k,false)}};
const attach=async (state=true)=>{
 pad.connected=state;
 window.dispatchEvent(new Event(state?'gamepadconnected':'gamepaddisconnected'));
 await frames();
};
Object.assign(window,{fluxFrames:frames,fluxContact:contact,fluxAttach:attach,fluxStrike:strike});
Object.defineProperty(navigator,'getGamepads',{configurable:true,value:()=>pad.connected?[null,null,null,pad]:[]});
"""
CONTROLS = """
async ()=>{
 const {fluxFrames:frames,fluxContact:contact,fluxAttach:attach,fluxStrike:strike}=window;
 const guard=(ok,name)=>{if(!ok)throw Error(name)};
 await frames(3);
 guard(navigator.getGamepads()[3].mapping==='standard'&&document.hasFocus(),'fixture');
 const entries=document.querySelectorAll('[data-pet]');
 guard(entries.length===20&&learned()===0,'empty');
 await strike(5,15,0); // Gasket, middle tree
 guard(id===2&&rank(learned(),5)===1,'button navigation');
 await contact(0,true,32);
 guard(rank(learned(),5)===2,'single advance');
 await contact(0,false);
 await strike(2);
 guard(rank(learned(),5)===1,'refund');
 await strike(8);
 guard(rank(learned(),5)===2,'undo');
 await strike(13,0);
 const draft=learned();
 guard(!!rank(draft,6),'choice');
 await strike(3,15);
 guard(preview===1&&draft===learned(),'non destructive preview');
 await strike(1);
 guard(preview===-1&&draft===learned(),'cancel');
 await strike(0,0);
 guard(preview===-1&&route(learned())===1,'apply');
 await strike(7,14);
 guard(current().bond===11,'bond adjustment');
 await strike(7,12);
 guard(current().awards===11,'medals');
 await strike(7,15);
 guard($('scenario').value==='pack','scenario choose');
 await strike(7,5,5,5,5,3);
 guard(id===6&&$('link').checked&&$('schoolMatch').dataset.active==='true','first match');
 const first=$('school').value;
 await strike(3);
 guard(first!==$('school').value&&$('schoolMatch').dataset.active==='true','second match');
 await strike(0);guard(!$('link').checked,'disable link');
 await strike(0);guard($('link').checked,'enable link');
 await strike(7); // wrap to skills
 const code=learned();
 await attach(false);await contact(0,true);await attach();
 guard(learned()===code&&!$('padGuide').matches(':not([hidden])'),'reconnect held accept');
 await contact(0,false);await strike(12,0);
 guard(rank(learned(),5)===1,'neutral rearm');
 await contact(2,true);await attach(false);
 const prior=learned();
 await attach();guard(learned()===prior,'held refund');
 await contact(2,false);await strike(4,4,4,4);guard(id===2&&current().bond===11,'independent builds');
 for(let i=0;i<20;i++)await strike(5);
 guard(id===2,'roster wrap');
 await strike(9);
 guard($('rules').open,'help');
 await attach(false);
 return '20 companions, 6 tabs, edits, refunds, trigger wrap and reconnection';
}
"""
PAIRINGS = """
()=>{
 let total=0;
 for(let i=1;i<=20;i++){
  document.querySelector('[data-pet="'+i+'"]').click();
  if(id!==i||!$('name').textContent||!$('portrait').src.startsWith('data:image/png;base64,'))throw Error('pet '+i);
  for(let j=0;j<8;j++){
   $('school').selectedIndex=j;
   $('school').dispatchEvent(new Event('change'));
   const bonus=suits(pet(),j);
   const ready=$('schoolMatch').dataset.active==='true';
   if(bonus!==ready||!$('link').checked||!checklist().includes(schools[j]))throw Error('mismatch '+i+' '+j);
   if(bonus&&!$('schoolMatch').textContent.includes(pet().affinity.benefit))throw Error('bonus '+i+' '+j);
   total++;
  }
 }
 return total;
}
"""
LAYOUT = """
()=>{
 const tooWide=el=>el.scrollWidth>el.clientWidth+2&&el.clientWidth>0;
 return {
  width:document.documentElement.scrollWidth,
  buttons:[...document.querySelectorAll('button,select,#schoolBlock,#schoolMatch')].filter(tooWide).map(n=>n.id||n.textContent.slice(0,35)),
  slots:document.querySelectorAll('[data-cell]').length,
  selected:document.querySelectorAll('[data-pet][aria-pressed=true]').length
 };
}
"""

FILMS = """
async (key)=>{
 const ready=()=>new Promise((resolve,reject)=>{
  const m=$('filmScreen');
  let t=performance.now();
  function check(){
   if(m.error||performance.now()-t>7500){reject(Error('Missing or late '+key+' '+m.src+' '+m.error?.message));return}
   if(m.readyState>=2&&!m.seeking&&m.currentSrc.endsWith(key+'.mp4')){
    if(m.videoWidth!==1280||m.videoHeight!==720||Math.abs(m.duration-84/18)>.015)reject(Error('bad video '+key));
    else resolve();
   }else requestAnimationFrame(check);
  }
  check();
 });
 const k=key.startsWith('pet')?'pet':'spell',i=parseInt(key.slice(-2),10);
 if(k==='pet'){
  document.querySelector('[data-pet="'+(i+1)+'"]').click();
 }else{
  $('school').value=i;$('school').onchange();
 }
 const start=id,original=learned(),currentSchool=$('school').value;
 $(k==='pet'?'watchPet':'watchSpell').click();
 await ready();
 if(!film.open()||!$('filmScreen').paused||!$('filmNote').hidden||
   !$('filmTitle').textContent.includes(k==='pet'?pet().name:schools[i]))throw Error('view '+key);
 $('filmPos').value=44;
 $('filmPos').dispatchEvent(new Event('input'));
 await ready();
 if($('filmRead').textContent!=='45 / 84')throw Error('cue '+key);
 $('filmClose').click();await fluxFrames();
 if(film.open()||$('filmScreen').hasAttribute('src')||id!==start||learned()!==original||
    $('school').value!==currentSchool)throw Error('restore '+key);
}
"""
FILM_PAD = """
async ()=>{
 const assert=(ok,name)=>{if(!ok)throw Error('Film '+name)};
 const m=$('filmScreen');
 const ready=async()=>{
  for(let count=0;count<240&&(m.readyState<2||m.seeking);count++)await fluxFrames(1);
  assert(m.readyState>=2,'ready');
 };
 const base=id,spell=$('school').value,prior=preview,code=learned();
 await fluxFrames(3);await fluxStrike(11);await ready();
 assert(film.open()&&m.paused&&!m.loop&&m.currentSrc.endsWith('pet10.mp4'),'reduce');
 await fluxStrike(14);await ready();assert($('filmRead').textContent==='84 / 84','wrap left');
 await fluxStrike(15);await ready();assert($('filmRead').textContent==='01 / 84','wrap right');
 await fluxStrike(2,0);await fluxFrames(15);
 assert(m.playbackRate===.5&&!m.paused&&m.currentTime>.02,'half');
 await fluxStrike(0);assert(m.paused,'pause');
 await fluxStrike(4);await ready();assert(m.currentSrc.endsWith('pet09.mp4'),'browse');
 await fluxStrike(3);await ready();assert(m.currentSrc.endsWith('spell0'+spell+'.mp4'),'spell');
 await fluxStrike(3);await ready();assert(m.currentSrc.endsWith('pet10.mp4'),'pet');
 await fluxStrike(1);await fluxFrames();
 assert(!film.open()&&id===base&&$('school').value===spell&&preview===prior&&learned()===code,'intact');
}
"""

def watch(page, condition):
    # Keep the packaged page's script restrictions in force, including no eval.
    page.evaluate("async()=>{const t=performance.now();while(!("+condition+")){"
                  "if(performance.now()-t>8000)throw Error('replay timeout '+$('filmScreen').currentSrc);"
                  "await fluxFrames(1)}}")

def films(page,touch,images):
    if not touch:
        for k,n in [('pet',20),('spell',8)]:
            for i in range(n):
                page.evaluate(FILMS,k+f'{i:02d}')
        page.locator('[data-pet="11"]').click()
        page.locator('#cycleMatch').click()
        page.locator('[data-pair="1"]').click()
        page.evaluate(FILM_PAD)
        page.locator('#watchPet').click()
        watch(page,"document.getElementById('filmScreen').readyState >= 2")
        page.keyboard.press("e")
        watch(page,"$('filmScreen').currentSrc.endsWith('pet11.mp4')&&$('filmScreen').readyState>=2")
        page.keyboard.press("j")
        watch(page,"$('filmScreen').currentSrc.includes('/spell')&&$('filmScreen').readyState>=2")
        page.keyboard.press("Escape")
        assert page.evaluate("!film.open()&&preview===1")
        page.emulate_media(reduced_motion="no-preference")
        page.keyboard.press("j")
        watch(page,"film.open()&&$('filmScreen').loop&&$('filmScreen').currentTime>.20")
        page.keyboard.press("k")
        assert page.evaluate("$('filmScreen').paused")
    else:
        page.locator('[data-pet="11"]').tap()
        page.locator('#watchPet').tap()
        watch(page,"film.open()&&$('filmScreen').readyState>=2")
        page.locator('#filmSpeed').tap()
        assert page.evaluate("$('filmScreen').playbackRate===.5")
    page.evaluate("$('filmPos').value=46;$('filmPos').dispatchEvent(new Event('input'))")
    watch(page,"!$('filmScreen').seeking&&$('filmScreen').readyState>=2&&$('filmRead').textContent==='47 / 84'")
    for w,h in ([(320,650),(390,844)] if touch else [(800,540),(1440,970)]):
        page.set_viewport_size({"width":w,"height":h})
        assert page.evaluate("$('film').scrollWidth<=$('film').clientWidth+1"),w
        if images and w in (390,1440):
            page.screenshot(path=str(SAMPLES/f"Replay{w}.png"))
    page.locator("#filmClose").click()
    page.reload()

def run(pw, images):
    engine = next((p for p in (Path(os.environ.get("BROWSER_BIN", "")),
        Path("C:/Program Files/Google/Chrome/Application/chrome.exe"),
        Path("C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"),
        Path(pw.chromium.executable_path)) if p.is_file()), None)
    browser = pw.chromium.launch(headless=True, executable_path=engine,
        args=["--disable-gpu", "--disable-background-networking", "--mute-audio", "--no-first-run"])
    if images:
        SAMPLES.mkdir(parents=True, exist_ok=True)
    errors = []
    try:
        for touch in [False, True]:
            context=browser.new_context(viewport={"width": 1440 if not touch else 390, "height": 970 if not touch else 844},
                has_touch=touch,offline=True,reduced_motion="reduce")
            context.add_init_script(script=PADS)
            page=context.new_page()
            page.on("pageerror", lambda exc: errors.append(str(exc)))
            page.on("request",lambda request:errors.append(request.url) if request.url.startswith(("http:", "https:")) else None)
            page.goto(PAGE.as_uri(), wait_until="load")
            if not touch:
                print("Controller",page.evaluate(CONTROLS),flush=True)
                page.reload()
                page.locator('[data-pet="1"]').focus()
                page.keyboard.press("ArrowLeft")
                assert page.locator('[aria-pressed="true"][data-pet]').get_attribute("data-pet")=="20"
                page.keyboard.press("e")
                assert page.locator('[aria-pressed="true"][data-pet]').get_attribute("data-pet")=="1"
            else:
                page.locator('[data-pet="19"]').tap()
                page.locator('#cycleMatch').tap()
                assert page.locator('#schoolMatch').get_attribute('data-active')=='true'
            films(page,touch,images)
            assert page.evaluate(PAIRINGS)==160
            page.locator('[data-pet="11"]').click()
            page.locator('#cycleMatch').click()
            page.locator('[data-pair="1"]').click()
            widths = [320,360,390,428,512,600] if touch else [720,768,865,960,1024,1130,1280,1440,1600,1920]
            for w in widths:
                page.set_viewport_size({"width":w,"height":844 if touch else 960})
                result=page.evaluate(LAYOUT)
                assert result=={"width":w,"buttons":[],"slots":15,"selected":1},(w,result)
                if images and w in (390,1440):
                    page.evaluate("window.scrollTo(0,0)")
                    page.screenshot(path=str(SAMPLES/f"Partner{w}.png"),full_page=True)
            assert not errors,errors[:3]
            context.close()
    finally:
        browser.close()
    print("Partner browser PASS 320 pairings, 16 widths, 28 films, frame steps, reduced motion, controller, keyboard, touch, offline")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--screens",action="store_true")
    with sync_playwright() as play:
        run(play,parser.parse_args().screens)
