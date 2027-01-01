"""Test the offline class planner. Pass --views DIR for responsive screenshots."""
from pathlib import Path
import argparse, os, struct, tempfile
from playwright.sync_api import sync_playwright

ROOT=Path(__file__).resolve().parents[1]
cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('--page',type=Path,default=ROOT/'Previews/Classes.html')
cli.add_argument('--views',type=Path)
cli.add_argument('--quick',action='store_true')
cli.add_argument('--media',action='store_true',help='Require and cross-check all 5,160 routes, 989 files and 4,171 rendered rehearsals')
args=cli.parse_args()
if args.views:
    args.views.mkdir(parents=True,exist_ok=True)
# Keep the offline browser profile separate from the operator's browser.
with tempfile.TemporaryDirectory(prefix='class-qa-',dir=args.views or ROOT/'Saved') as scratch:
   os.environ['TEMP']=os.environ['TMP']=os.environ['TMPDIR']=str(Path(scratch).resolve())
   with sync_playwright() as pw:
    local=next((x for x in [Path(os.environ.get('BROWSER_BIN','')),Path('C:/Program Files/Google/Chrome/Application/chrome.exe'),
          Path('C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe'),
          Path(pw.chromium.executable_path)] if x.is_file()),None)
    if not local:
        raise SystemExit('Install Playwright Chromium or run this check with Edge available.')
    browser=pw.chromium.launch(headless=True,executable_path=str(local),timeout=30000,
                               args=['--disable-gpu','--disable-accelerated-video-decode'])
    ctx=browser.new_context(viewport=dict(width=1440,height=980),offline=True)
    page=ctx.new_page()
    page.set_default_timeout(8000)
    issues=[]
    page.on('pageerror',lambda err:issues.append(str(err)))
    page.on('request',lambda r:None if r.url.startswith(('file:','data:')) else issues.append(r.url))
    page.add_init_script("Object.defineProperty(navigator,'clipboard',{value:{writeText:async t=>{if(window.deny)throw Error('denied');window.clip=t;}}})")
    page.add_init_script("""window.hardware={mapping:'standard',index:1,id:'Planner test',connected:true,axes:[0,0,0,0],buttons:Array.from({length:17},()=>({pressed:false,value:0}))};
     window.attached=false;
     Object.defineProperty(navigator,'getGamepads',{value:()=>attached?[null,hardware]:[]});""")
    page.goto(args.page.resolve().as_uri())
    q=page.locator
    js=page.evaluate
    def shot(name,width,height):
        page.set_viewport_size(dict(width=width,height=height))
        if args.views:
            page.screenshot(path=args.views/(name+'.png'),full_page=True,animations='disabled')
        assert js('document.documentElement.scrollWidth <= window.innerWidth'),(name,'page overflow')
        assert not issues,issues
    assert q('#tree button').count()==18 and q('#roles button').count()==120,issues
    shot('Opening',1440,980)
    q('#branchTitles button').first.click()
    assert q('#powerSheet').is_visible() and q('#choices button').count()==6 and q('#artLock').inner_text()=='Unlocked'
    shot('Cast',1440,980)
    q('#choices button').first.click()
    assert js('book().pins.join("")')=='100' and js('Plan.focus(book().r,book().pins,0)')==0
    q('#choices button').first.click()
    assert js('book().pins.join("")')=='000' and js('Plan.focus(book().r,book().pins,0)')==15
    q('#nextPower').click()
    page.keyboard.press('ArrowRight')
    assert q('#choices button:disabled').count()==6 and 'Train' in q('#artLock').inner_text()
    shot('CastMobile',375,720)
    q('#closePower').click()
    q('[data-id="16"]').click()
    q('[data-n="16"]').click()
    shot('Time',1280,720)
    shot('Tablet',900,900)
    shot('Phone',375,720)
    shot('Narrow',320,640)
    def in_roster():
        assert js("""()=>{
           const list=$('roles'),sel=list.querySelector('[aria-pressed=true]');
           if(!sel)return false;
           const a=list.getBoundingClientRect(),b=sel.getBoundingClientRect();
           return b.left>=a.left-1&&b.right<=a.right+1&&b.top>=a.top-1&&b.bottom<=a.bottom+1;
        }""")
    q('#prevRole').click()
    assert js('id')==15
    in_roster()
    q('#nextRole').click()
    assert js('id')==16
    in_roster()
    q('#roles [data-id="16"]').focus()
    page.keyboard.press('End')
    assert js('id')==119
    in_roster()
    page.keyboard.press('ArrowRight')
    assert js('id')==0
    in_roster()
    q('#help').click()
    assert js("$('how').scrollTop===0 && document.activeElement===$('closeHow')")
    shot('HelpPhone',320,640)
    js("$('how').scrollTop=$('how').scrollHeight")
    q('#closeHow').click()
    q('#help').click()
    assert js("$('how').scrollTop===0")
    page.keyboard.press('Escape')
    q('[data-id="16"]').click()
    in_roster()
    if not args.quick:
        page.set_viewport_size(dict(width=1400,height=900))
        # Compare every native recommendation to the JS gate/refund logic.
        result=js("""()=>{
          function verify(x,w){if(!x)throw new Error(w)}
          let builds=0,removals=0,views=0,glyphs=0,focus=0;
          for(let i=0;i<roles.length;i++){
           id=i;draw();
           verify($('crest').querySelector('use').getBBox().width>48,'Class emblem '+i);
           for(let k=0;k<3;k++){
            openPower(k);
            const o=role(),power=o.lanes[k].cast;
            verify($('glyph').querySelector('use').getBBox().width>48,'Power emblem '+i+'/'+k);
            verify(power.id===3*i+k&&$('artTitle').textContent===power.name,'Active power');
            verify($('artGuide').textContent===power.guide&&$('artAfter').textContent===power.after,'Cast details');
            [...$('choices').children].forEach((b,j)=>{
             const n=j*3+k,r=book().r[n];
             verify(b.disabled===!r&&b.textContent.includes(o.nodes[n].focus[Math.max(r-1,0)]),'Cast effect '+i+'/'+n);
            });
            $('powerSheet').close();glyphs++;
           }
           for(let n=0;n<18;n++){
            book().n=n;grid();details();views++;
            verify($('skill').textContent===role().nodes[n].name,'Name '+i+'/'+n);
            verify($('imbue').textContent===role().nodes[n].focus[Math.max(book().r[n]-1,0)],'Preview '+i+'/'+n);
            verify($('tree').children[n].getAttribute('aria-pressed')==='true','Selection');
            verify($('tree').children[n].scrollWidth<=$('tree').children[n].clientWidth+1,'Cut label '+i+'/'+n);
           }
           for(let op=1;op<=20;op++)for(let m=1;m<=30;m++)for(let col=0;col<3;col++){
            const p=points(op,m),r=path(p,col),pins=Plan.pin(r,automatic(),col),save={op,m,p,r,pins};
            verify(p===Math.min(20,op+[3,6,10,15,21].filter(x=>m>=x).length),'Point budget');
            verify(total(r)===p&&Plan.legal(r,p)&&r.slice(15).indexOf(1)===(p>=12?col:-1),'Invalid route');
            const out=Plan.decode(Plan.encode(i,save).toLowerCase());
            verify(out&&out.id===i&&out.op===op&&out.m===m&&out.p===p&&same(out.r,r),'Copy code round trip');
            verify(same(out.pins,pins)&&Plan.focus(out.r,out.pins,col)===col,'Pinned plan');
            builds++;
            const passive=Plan.stats(i,r,false,m),active=Plan.stats(i,r,true,m);
            verify(active[7]>=ranks[m-1].strength&&passive.every((v,j)=>v<=active[j]),'Live stats');
            if(m===1)r.forEach((k,n)=>{
             if(!k)return;
             const v=Plan.refund(r,n,p);
             verify(total(v)<p&&v[n]<k&&Plan.legal(v,p)&&v.every((a,j)=>a<=r[j]),'Refund');
             const lock=Plan.pin(r,automatic(),n);
             verify(Plan.focus(r,lock,n%3)===n,'Pin');
             verify(Plan.pin(r,lock,n)[n%3]===0,'Restore auto');
             verify(Plan.clean(v,lock)[n%3]===(v[n]?row(n)+1:0),'Drop unearned pin');
             const expected=r.reduce((j,a,m)=>a&&m%3===n%3?m:j,-1);
             verify(Plan.focus(r,automatic(),n%3)===expected,'Auto');
             focus++;
             removals++;
            });
           }
          }
          const prior=Plan.decode('FC1-PALADIN-1-1-100-000-000-000-000-000');
          verify(prior&&prior.id===3&&same(prior.pins,automatic()),'Pre-focus plans');
          const bad=['','FC2-ROGUE-44-1-102-100-000-000-000-000-000',
           'FC2-ROGUE-44-1-700-100-000-000-000-000-000','FC2-ROGUE-44-1-00-100-000-000-000-000-000',
           'FC1-ROGUE-44-1-000-000-000-000-000-001',
           'FC1-ROGUE-1-1-222-000-000-000-000-000','FC1-ROGUE-44-31-000-000-000-000-000-000',
           'FC1-ROGUE-44-1-220-220-220-210-110-110','FC1-FALSE-44-1-000-000-000-000-000-000',
           'FC1-ROGUE-2-1-100-103-000-000-000-000','FC1-ROGUE-44-1-222-000-000-000-000-000-extra'];
          verify(bad.every(s=>Plan.decode(s)===null),'Reject bad plans');
          return {views,builds,removals,glyphs,focus};
        }""")
        print(result)
        page.reload()
        def click(name):
            q('#'+name).click()
        click('help')
        assert q('#how').is_visible()
        page.keyboard.press('Escape')
        q('#filter').fill('thunder spool')
        assert q('#roles button').count()==1
        q('#roles button').click()
        assert js('id===0 && book().n===0')
        q('#filter').fill('necromancer')
        assert q('#roles button').count()==1
        q('#roles button').click()
        assert q('#title').inner_text()=='Necromancer'
        q('#filter').fill('zzz')
        assert q('#roles button').count()==0
        click('showAll')
        q('#family').select_option('0')
        assert js("Array.from($('roles').children).every(b=>roles[b.dataset.id].base===0)")
        click('showAll')
        q('[data-id="3"]').click()
        click('clear')
        click('cancel')
        assert js('total(book().r)')==12
        click('clear')
        click('proceed')
        assert js('total(book().r)')==0
        q('[data-n="0"]').focus()
        page.keyboard.press('v')
        assert js('book().pins.join("")')=='000' and q('#pin').is_disabled()
        page.keyboard.press('Enter')
        page.keyboard.press('v')
        assert js('book().pins.join("")')=='100'
        page.keyboard.press('ArrowDown')
        page.keyboard.press('Enter')
        assert js('book().r.join("")')=='100100000000000000'
        assert js('Plan.focus(book().r,book().pins,0)')==0
        page.keyboard.press('ArrowUp')
        page.keyboard.press('r')
        assert q('#confirm').is_visible() and q('#loss li').count()==2
        click('proceed')
        assert js('book().pins.join("")')=='000'
        click('undo')
        assert js('total(book().r)')==2 and js('book().pins.join("")')=='100'
        q('#level').select_option('7')
        q('#mastery').select_option('21')
        assert js('book().p')==12 and js('book().m')==21
        q('[data-n="16"]').click()
        click('suggest')
        click('proceed')
        assert js('book().r[16]')==1
        q('[data-n="16"]').focus()
        page.keyboard.press('5')
        assert q('#powerSheet').is_visible()
        q('#choices button').last.click()
        assert js('book().pins[1]')==6
        page.keyboard.press('Escape')
        click('share')
        click('copy')
        page.wait_for_function("()=>Boolean(window.clip)")
        code=js("window.clip")
        # The new route drops the left root, so only its middle apex stays pinned.
        assert code.startswith('FC2-PALADIN-14-21-060-')
        js('window.deny=true')
        click('copy')
        assert 'Ctrl' in q('#copyStatus').inner_text()
        q('#paste').fill('FC1-PALADIN-44-1-000-000-000-000-000-100')
        assert q('#load').is_disabled()
        click('closeShare')
        q('#mastery').select_option('1')
        click('cancel')
        assert q('#mastery').input_value()=='21'
        q('#mastery').select_option('1')
        click('proceed')
        assert js('total(book().r)')==7 and js('book().r[16]')==0 and js('book().pins[1]')==0
        q('[data-id="11"]').click()
        assert q('#mastery').input_value()=='1'
        click('share')
        q('#paste').fill(code)
        click('load')
        click('proceed')
        assert js('Plan.encode(id,book())')==code
        click('undo')
        assert js('book().m')==1 and js('total(book().r)')==7
        q('#mastery').select_option('30')
        q('#level').select_option('20')
        assert js('book().p')==20 and 'Full' in q('#xp').inner_text()
        q('[data-n="17"]').click()
        click('suggest')
        click('proceed')
        assert js('book().r[17]')==1
        before=q('#stats').inner_text()
        click('live')
        assert q('#stats').inner_text()!=before
        click('live')
        shot('Mastery',1366,768)
        counts=js("""()=>{
         const verify=(q,m)=>{if(!q)throw Error(m)};
         const seen=new Set(),named=new Set(),traces=new Set();
         let routes=0,manuals=0,alt=0;
         for(let i=0;i<roles.length;i++){
          id=i;
          let s=book();
          Object.assign(s,{op:20,m:30,p:20,pins:automatic(),...zeroMastery()});
          for(let k=0;k<3;k++){
           s.r=path(20,k);s.n=k;
           for(let j=0;j<3;j++){
            openPower(k,j);
            const form=activeForm(role(),s,k,j);
            verify($('artTitle').textContent===form.name&&$('artGuide').textContent===form.guide,'Form '+i+'/'+k+'/'+j);
            verify($('forms').children[j].getAttribute('aria-pressed')==='true','Inspection marker');
            equip();
            verify(s.forms[k]===j&&$('equip').disabled,'Equip form');
            if(j)alt++;
            $('powerSheet').close();
           }
           for(let j=0;j<5;j++){
            s.n=18+3*j+k;
            const x=echoAt(role(),s.n);
            grid();details();manuals++;
            verify($('skill').textContent===x.name,'Manual skill name');
            verify($('effects').textContent===x.guide+x.effects.join(''),'Ordered event text');
            verify($('effects').querySelectorAll('.event use').length===2,'Two action badges');
            verify($('trace').children.length===12,'Stroke profile');
            verify($('tree').children[j*3+3+k].getAttribute('aria-pressed')==='true','Mastery selection');
            verify($('tree').children[j*3+3+k].scrollWidth<=$('tree').children[j*3+3+k].clientWidth+1,'Manual skill bounds');
            traces.add(JSON.stringify(x.ink));named.add(x.name);
            x.actions.forEach(a=>seen.add(a));
           }
          }
         }
         for(let op=1;op<=20;op++)for(let m=1;m<=30;m++)for(let k=0;k<3;k++){
          const p=points(op,m),r=path(p,k);
          const s={op,m,p,n:30+k,r,pins:automatic(),...zeroMastery()};
          const ext=nextMastery(s,r,k);
          let left=Math.floor(m/3),depth=automatic();
          for(let step=0;step<3;step++){
           const j=(k+step)%3;
           if(gate(r,j)){depth[j]=Math.min(left,5);left-=depth[j]}
          }
          verify(same(ext.depth,depth),'Native route allocation');
          for(let j=0;j<3;j++){
           ext.picks[j]=depth[j]?1:0;
           ext.forms[j]=r[12+j]?2:r[6+j]?1:0;
          }
          const save={...s,...ext},loaded=Plan.decode(Plan.encode(0,save));
          verify(loaded&&sameExtra(loaded,save)&&same(r,loaded.r),'Advanced code round trip');
          const demoted=cohere(r,1,save);
          verify(total(demoted.depth)===0&&total(demoted.picks)===0&&same(demoted.forms,save.forms),'Demotion');
          let base=r;while(base[k])base=Plan.refund(base,k,p);
          const reset=cohere(base,m,save);
          verify(!reset.forms[k]&&!reset.depth[k]&&!reset.picks[k],'Refund resets');
          routes++;
         }
         verify(named.size===1800&&traces.size===1800&&seen.size===24,'Full motion and action coverage');
         const valid='FC3-PALADIN-1-1-000-000-000-000-100-000-000-000-000-000';
         verify(Plan.decode(valid)&&['000-001-000','100-000-000','000-000-100','330-000-000','000-006-000',
           '000-00-000','040-000-000'].every(t=>!Plan.decode(valid.replace('-000-000-000-100-','-'+t+'-100-'))),'Illegal extensions');
         return {manuals,alt,routes,traces:traces.size,actions:seen.size};
        }""")
        print(counts)
        page.reload()
        page.set_viewport_size(dict(width=1440,height=980))
        q('#mastery').select_option('30')
        q('#level').select_option('20')
        q('[data-n="12"]').click()
        click('inspect')
        q('#forms button').last.click()
        click('equip')
        assert js('book().forms[0]===2&&inspectMode===2')
        shot('AltForm',1280,820)
        shot('AltFormPhone',375,720)
        click('goEncore')
        assert q('[data-n="18"]').is_visible()
        q('[data-n="30"]').click()
        click('learn')
        assert q('#confirm').is_visible() and '5 mastery' in q('#confirmText').inner_text()
        click('proceed')
        q('[data-n="21"]').click()
        click('pin')
        assert js('book().depth[0]===5&&book().picks[0]===2')
        code=js('Plan.encode(id,book())')
        assert code.startswith('FC3-PALADIN-') and '-200-500-200-' in code
        shot('SecondCast',1440,980)
        shot('SecondCastCompact',1280,720)
        shot('SecondCastPhone',375,720)
        shot('SecondCastNarrow',320,700)
        click('jump')
        assert js('$("details").getBoundingClientRect().top<innerHeight*.48')
        click('jump')
        assert js('$("tree").querySelector("[aria-pressed=true]").getBoundingClientRect().top<innerHeight*.7')
        click('traceButton')
        page.wait_for_timeout(85)
        assert js('!!$("trace").firstChild.getAttribute("transform")')
        click('refund')
        assert q('#loss li').count()==4
        click('proceed')
        assert js('book().depth[0]===1&&book().picks[0]===0')
        click('undo')
        q('#mastery').select_option('3')
        assert q('#loss li').count()==4
        click('proceed')
        assert js('book().depth[0]===1&&book().picks[0]===0&&book().forms[0]===2')
        click('share')
        q('#paste').fill(code)
        click('load')
        click('proceed')
        assert js('Plan.encode(id,book())')==code
        q('#filter').fill('Collapse Zone')
        assert q('#roles button').count()==1
        q('#roles button').click()
        assert q('#skill').inner_text()=='Collapse Zone'
        q('#filter').fill(js('roles[1].lanes[0].forms[1].name'))
        q('#roles button').first.click()
        assert q('#powerSheet').is_visible() and js('inspectMode===2')
        click('closePower')
        click('showAll')
        page.set_viewport_size(dict(width=1440,height=980))
        page.reload()
        def tap(i):
            js("i=>hardware.buttons[i].pressed=true",i)
            page.wait_for_function("i=>savedKeys[i]===true",arg=i)
            js("i=>hardware.buttons[i].pressed=false",i)
            page.wait_for_function("i=>savedKeys[i]===false",arg=i)
        js("attached=true")
        page.wait_for_function("ready")
        tap(6)
        assert q('#schedule').is_visible()
        tap(12)
        tap(12)
        tap(15)
        tap(0)
        assert js('book().m===3&&book().op===13')
        tap(8)
        assert js('book().n===18')
        tap(0)
        assert js('book().depth[0]===1')
        tap(5)
        assert js('book().picks[0]===1')
        tap(7)
        assert q('#powerSheet').is_visible()
        tap(13)
        tap(0)
        assert js('book().forms[0]===1')
        tap(1)
        tap(8)
        assert js('book().n===15')
        # View plus a horizontal direction keeps class cycling available.
        js("hardware.buttons[8].pressed=true")
        page.wait_for_function("savedKeys[8]")
        tap(15)
        assert js('id===4')
        tap(14)
        js("hardware.buttons[8].pressed=false")
        page.wait_for_function("!savedKeys[8]")
        assert js('id===3&&book().forms[0]===1&&book().n===15')
        # A held trigger across reconnect cannot train or clear a draft.
        js("attached=false")
        page.wait_for_function("!ready")
        js("hardware.buttons[4].pressed=true;attached=true")
        page.wait_for_function("!!actor")
        page.wait_for_timeout(80)
        assert not q('#confirm').is_visible()
        js("hardware.buttons[4].pressed=false")
        page.wait_for_function("ready")
        tap(4)
        assert q('#confirm').is_visible()
        tap(1)
        assert js('book().depth[0]===1')
        tap(9)
        assert q('#how').is_visible()
        tap(1)
        js("hardware.axes[0]=1")
        page.wait_for_function("book().n===16")
        js("hardware.axes[0]=0")
        page.wait_for_function("!savedKeys[15]")
        tap(8)
        assert js('book().n===19')
        shot('Gamepad',1440,900)
        js('attached=false')
        page.wait_for_function('!ready')
        print('PASS simulated standard pad, analog movement, dialog, pin, form, rank, reconnect and held input')
        # Browsing never writes any class draft, including the currently
        # selected tree node, pins, undo history or form choices.
        page.reload()
        q('#filter').fill('');q('#filter').focus()
        page.keyboard.type('jp3456')
        assert js("$('filter').value==='jp3456'&&!sheet.open")
        q('#filter').fill('')
        q('[data-n="15"]').click()
        def safe(key=None,node=None):
            assert js("JSON.stringify(books)") == baseline,('changed draft',key,node)
            assert not js("!!document.querySelector('dialog[open]:not(#powerSheet)')"),('leaked action',key)
            if key:
                assert js("sheet.open && player.key")==key,(key,js("[player.key,player.node,player.mode]"))
                if node is not None:
                    assert js("previewNode()")==node,(key,node,js('previewNode()'))
            else:
                assert js("!sheet.open")
        baseline=js('JSON.stringify(books)')
        def expect_key(key,clip,node):
            page.keyboard.press(key)
            safe(clip,node)
        def no_shortcuts():
            # Dispatch without invoking the browser's print/download dialogs.
            assert js("""()=>{
              for(const mod of ['altKey','metaKey','ctrlKey','shiftKey'])
               for(const key of ['j','p','c','r','v','k',',','.',' ','ArrowDown','ArrowLeft','3','4','5','6']){
                const ev=new KeyboardEvent('keydown',{key,[mod]:true,bubbles:true,cancelable:true});
                if(!document.activeElement.dispatchEvent(ev))return false;
               }
              return true;
            }""")
        no_shortcuts();safe()
        expect_key('j','skill069',15)
        no_shortcuts();safe('skill069',15)
        expect_key('ArrowDown','echo045',18)
        expect_key('ArrowLeft','echo047',20)
        expect_key('p','path11',2)
        expect_key('ArrowUp','echo059',32)
        expect_key('ArrowDown','skill056',2)
        expect_key('ArrowLeft','skill055',1)
        expect_key('j','skill069',15)
        click('watchHero');safe('power03',15)
        click('watchPath');safe('path09',0)
        click('watchSkill');safe('skill069',15)
        expect_key('6','path11',2)
        # A 320 px phone must fit the entire bank, not just the document.
        def visible_strip():
            assert js("""()=>{
              const pane=$('watchPane'),s=pane.getBoundingClientRect(),a=sheet.getBoundingClientRect();
              const help=$('watchInstructions').getBoundingClientRect();
              return [sheet,pane,$('skillStrip'),$('screen')].every(b=>b.scrollWidth<=b.clientWidth+1)
                && help.bottom<=Math.min(s.bottom,a.bottom,innerHeight)+1
                &&strip.length===11&&strip.every((b,i)=>{
                 const r=b.getBoundingClientRect(),target=document.elementFromPoint(r.x+r.width/2,r.y+r.height/2);
                 return b.contains(target)&&r.width>=30&&r.height>=34&&!b.disabled
                  &&r.top>=Math.max(s.top,a.top)&&r.bottom<=Math.min(s.bottom,a.bottom,innerHeight)
                  &&r.left>=Math.max(s.left,0)&&r.right<=Math.min(s.right,innerWidth)
                  &&+b.dataset.row===i+1&&b.querySelector('svg use')&&b.getAttribute('aria-label');
                });
            }"""),js("[innerWidth,sheet.scrollWidth,sheet.clientWidth,$('watchPane').getBoundingClientRect().bottom,$('watchInstructions').getBoundingClientRect().bottom,strip.map(b=>b.getBoundingClientRect().toJSON())]")
        for width,height in [(320,640),(1024,768),(1280,720),(1440,900)]:
            page.set_viewport_size(dict(width=width,height=height))
            visible_strip()
            click('wideClip')
            assert js("sheet.classList.contains('wide')")
            if width>=1160:
                for k in (1,0,2):
                    q('#filmBranches button').nth(k).click()
                    safe('path%02d'%(9+k),k)
                    assert js("k=>filmBranches[k].getAttribute('aria-pressed')==='true'",k)
            visible_strip()
            for i in range(11):
                q('#skillStrip button').nth(i).click()
                n=3*i+2
                safe('skill%03d'%(54+n) if n<18 else 'echo%03d'%(45+n-18),n)
                assert js("""i=>strip[i].dataset.state==='locked'&&strip[i].getAttribute('aria-pressed')==='true'
                    &&strip.filter(b=>b.getAttribute('aria-pressed')==='true').length===1
                    &&$('filmState').textContent.includes('Locked')&&$('artTitle').textContent===nodeAt(role(),3*i+2).name""",i)
                visible_strip()
            if width>=1001:
                assert js("""()=>{
                  const o=id,n=previewNode(),checks=[];
                  for(let i=0;i<roles.length;i++){
                   for(let k=0;k<3;k++){
                    refreshStrip(books[i],roles[i],k,true,false);
                    for(const b of strip){
                     const t=b.querySelector('strong'),r=t.getBoundingClientRect(),box=b.getBoundingClientRect();
                     if(!r.width||r.top<box.top||r.bottom>box.bottom||r.right>box.right||
                        b.scrollWidth>b.clientWidth+1||b.scrollHeight>b.clientHeight+1)
                      checks.push([i,k,t.textContent,box.width,box.height,r.width,r.height]);
                    }
                   }
                  }
                  refreshStrip(books[o],roles[o],n,true,false);
                  if(checks.length)throw Error('Clipped expanded label '+JSON.stringify(checks.slice(0,4)));
                  return true;
                }""")
            if args.media:
                # The final video and cue must win a burst of eleven changes.
                page.wait_for_function("""player.key==='echo059'&&film.currentSrc===player.url&&
                    $('screen').dataset.status==='loaded'&&marker()!==null&&!film.paused""")
                page.keyboard.press('v')
                page.wait_for_function("film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())<.05")
            if args.views:
                page.screenshot(path=args.views/('InspectLocked%d.png'%width),animations='disabled')
            expect_key('ArrowDown','skill056',2)
            assert js("document.activeElement===strip[0]")
            click('wideClip')
            visible_strip()
        click('closePower');safe()
        click('seePath');safe('path09',0)
        click('closePower')
        print('PASS 11 locked effects, direct branches, tree cursor, shortcuts, 320/1024/1280/1440 px')
        # Feed actual per-frame button states. Test the modifier arriving
        # first, together, after the partner, and on its release frame.
        js("attached=true")
        page.wait_for_function("ready")
        def buttons(*held):
            active=list(held)
            js("a=>hardware.buttons.forEach((b,i)=>b.pressed=a.includes(i))",active)
            page.wait_for_function("a=>ready&&savedKeys.every((v,i)=>v===a.includes(i))",arg=active)
        def back():
            tap(1)
            page.wait_for_function("!sheet.open&&!player.key")
            safe()
        tap(10);safe('skill069',15)
        tap(13);safe('echo045',18)
        tap(14);safe('echo047',20)
        tap(11);safe('path11',2)
        for i in range(11):
            tap(13)
            n=3*i+2
            safe('skill%03d'%(54+n) if i<6 else 'echo%03d'%(45+n-18),n)
        tap(13);safe('skill056',2)
        tap(12);safe('echo059',32)
        tap(10);safe('skill069',15)
        back()
        cases=[(4,'path09'),(2,'path10'),(5,'path11'),(6,'power03')]
        for b,key in cases:
            for first,second in ((b,3),(3,b)):
                buttons(first);safe()
                buttons(first,second);safe(key)
                buttons(second);safe(key)
                buttons();safe(key)
                back()
            buttons(b,3);buttons();safe(key)
            back()
            buttons(b);buttons(3);buttons();safe(key)
            back()
        # Keep Y held while changing branches repeatedly. Neither release
        # order may trigger a clear, suggestion, refund, budget or pin.
        buttons(3)
        for b,key in cases*2:
            buttons(3,b);safe(key)
            buttons(3);safe(key)
        buttons();safe('power03')
        for b,key in reversed(cases):
            buttons(b);buttons(3,b);buttons(b);buttons();safe(key)
        back()
        buttons(3,4,5);buttons(3,5);buttons(3);buttons();safe()
        # A release from a different input context never commits an edit.
        buttons(4)
        expect_key('j','skill069',15)
        buttons();safe('skill069',15)
        back()
        buttons(2)
        js("attached=false")
        page.wait_for_function("!ready")
        js("attached=true")
        page.wait_for_function("!!actor&&!ready")
        buttons();safe()
        buttons(5)
        js("window.dispatchEvent(new Event('blur'))")
        page.wait_for_function("!!actor&&!ready")
        buttons();safe()
        # A real single press still edits, with one undo per edit.
        tap(2)
        assert js('book().r[15]===0&&book().undo.length===1')
        tap(1);safe()
        tap(5)
        assert js('book().pins[0]===6&&book().undo.length===1')
        tap(1);safe()
        print('PASS L3/R3, D-pad effects, all Y chord orders, ambiguity, held input, context changes and single edits')
        # Compare a branch other than the selected tree column. Only
        # explicit edits in a visible form or focus panel may write it.
        q('[data-n="2"]').click()
        baseline=js('JSON.stringify(books)')
        # A solo hold must not open the suggestion dialog. A tap still does.
        buttons(3);page.wait_for_timeout(400);buttons();safe()
        tap(3)
        assert q('#confirm').is_visible()
        tap(1);safe()
        expect_key('4','path09',0)
        tap(7);tap(13);safe('form018',6)
        buttons(3);page.wait_for_timeout(400);buttons();safe('form018',6)
        assert js('comparingForms()')
        tap(10);safe('skill056',2)
        tap(0);tap(3);safe('skill056',2)
        expect_key('4','path09',0)
        tap(7);tap(13);safe('form018',6)
        click('wideClip');tap(0);tap(3);safe('form018',6)
        tap(7);safe('path09',0)
        assert js("comparingForms()&&!sheet.classList.contains('wide')")
        tap(13);tap(0)
        assert js("book().forms.join('')==='100'&&book().n===2")
        q('#choices button').first.click()
        assert js("book().pins.join('')==='100'&&book().n===2")
        baseline=js('JSON.stringify(books)')
        tap(11);safe('form018',6)
        assert js("$('filmState').textContent.includes(role().nodes[6].name)")
        tap(13);safe('skill054',0)
        assert js("""$('filmState').textContent.includes('Pinned')
          &&$('clipDetail').textContent.includes(role().lanes[0].cast.name)
          &&$('clipDetail').textContent.includes(role().lanes[0].forms[0].name)""")
        tap(11);safe('form018',6)
        tap(10);safe('skill056',2)
        back()
        # A suggestion on a cleared tree is immediate, without a dialog.
        # Releasing Y late cannot spend points, even after reading the
        # labels for several frames before completing a preview chord.
        tap(4)
        assert q('#confirm').is_visible()
        tap(0)
        assert js('total(book().r)===0')
        baseline=js('JSON.stringify(books)')
        buttons(3);page.wait_for_timeout(400);buttons();safe()
        for first,second in ((3,4),(4,3)):
            buttons(first);page.wait_for_timeout(400);safe()
            buttons(first,second);buttons(second);buttons();safe('path09',0)
            back()
        tap(3)
        assert js('total(book().r)>0')
        tap(1);safe()
        print('PASS solo Y holds preserve cleared and trained drafts and forms, delayed chords work both ways, taps suggest')
        js("attached=false")
        page.wait_for_function("!ready")
        print('PASS explicit form and focus editing, draft-vs-replay details and hidden actions blocked')
        media=args.page.resolve().parent/'ClassesMedia'
        if args.media:
            page.reload()
            # Trigger every route synchronously. Before the animation frame
            # requests a new video we inspect its key, cue, URL and label.
            # Representative clips are played in real time below.
            keys=js("""()=>{
             const seen=new Set();
             function verify(which,key){
              player.mode=which;selectFilm();
              const live=id>=23;
              const url=live?'rehearsal:'+key:new URL('ClassesMedia/'+key+'.mp4',location.href).href;
              const cue=clipCue(key);
              if((film===rehearsal)!==live||live&&(!Number.isFinite(cue)||Math.abs(cue-45.1/18)>.00001))
               throw Error('Playback source or cue '+key);
              const route=filmRoute('#play/'+key);
              const slot=which==='hero'?0:which==='path'?
                 inspectMode?2*(book().n%3)+inspectMode-1:book().n%3:
                 book().n<18?book().n:book().n-18;
              if(!route||route.key!==key||route.who!==id||route.slot!==slot||!key.startsWith(route.kind))
               throw Error('Bad replay link '+key);
              if(player.key!==key||player.url!==url||!Number.isFinite(cue)||cue<0||
                 !$('filmHeading').textContent||seen.has(key))throw Error('Bad reel '+key+' got '+player.key);
              if(which==='hero'){
               const h=role().highlight;
               if(!h?.caption||cue<=0||Math.floor(cue*18)!==h.frame||$('filmState').textContent!==h.caption
                 ||$('cueKey').textContent!=='Highlight'||$('cueName').textContent!=='Highlight')
                throw Error('Incorrect native signature highlight '+key);
              }
              if(which==='path'){
               const k=book().n%3,a=manual.roots[inspectMode]*3+k;
               if(!$('filmState').textContent.includes(role().nodes[a].name+' (rank '+path(levels.length,k)[a]+')'))
                throw Error('Incorrect recorded form focus '+key);
              }
              if(which==='skill'){
               const node=book().n,b=strip[row(node)];
               if(!b||b.disabled||b.getAttribute('aria-pressed')!=='true'||!b.getAttribute('aria-label').includes(nodeAt(role(),node).name)
                 ||!$('filmState').textContent.includes(effectStatus(book(),node)))throw Error('Incorrect skill state '+key);
               const focus=node<18?node:node-18;
               const recorded=path(levels.length,node%3)[focus];
               const demo=live&&node>=18?'Second press '+(row(node)-5)+' of 5':'Demo rank '+recorded;
               if(!$('clipDetail').textContent.includes(demo)||!$('clipDetail').textContent.includes('Your draft')
                 ||(node<18&&($('filmTip').textContent!==role().nodes[node].focus[recorded-1]
                  ||!$('filmState').textContent.includes('Demo rank '+recorded))))
                throw Error('Incorrect recorded rank '+key);
               if(node>=18&&!live&&!$('clipDetail').textContent.includes(role().nodes[focus].name+' focus'))
                throw Error('Incorrect opening focus '+key);
              }
              seen.add(key);
             }
             for(let i=0;i<roles.length;i++){
              id=i;
              const s=book();s.n=0;inspectMode=0;
              const saved=Plan.encode(i,s);
              verify('hero','power'+String(i).padStart(2,'0'));
              for(let col=0;col<3;col++){
               s.n=col;
               for(let f=0;f<3;f++){
                inspectMode=f;
                verify('path',f?'form'+String((i*3+col)*2+f-1).padStart(3,'0'):'path'+String(i*3+col).padStart(2,'0'));
               }
              }
              inspectMode=0;
              for(let n=0;n<33;n++){
               s.n=n;
               verify('skill',n<18?'skill'+String(i*18+n).padStart(3,'0'):'echo'+String(i*15+n-18).padStart(3,'0'));
              }
              s.n=0;
              if(saved!==Plan.encode(i,s))throw Error('Preview changed build '+i);
             }
             stopFilm();
             return [...seen];
            }""")
            assert len(keys)==5160
            files,live=keys[:989],keys[989:]
            assert len(live)==4171 and len(set(keys))==5160
            assert set(files)=={p.stem for p in media.glob('*.mp4') if p.stat().st_size>1024}
            rates=js('keys=>keys.map(k=>recordingHz(k))',files)
            assert rates.count(16)==759 and rates.count(18)==230
            assert js('keys=>keys.every(k=>recordingHz(k)===18&&filmRoute("#play/"+k).live)',live)
            for key,hz in zip(files,rates):
                with (ROOT/'Content/Reels'/(key+'.ffr')).open('rb') as native:
                    assert struct.unpack('<5I',native.read(20))[3]==hz,key
            print('PASS 5,160 deep links, 989 local films, 4,171 rehearsals, frame rates, cues, headings and draft integrity')
            # Unlike the route-only check, verify every class power against
            # its actual duration and its nonzero 18 fps native highlight.
            page.reload()
            signatures=[]
            for i in range(23):
                q(f'#roles [data-id="{i}"]').click()
                page.keyboard.press('3')
                page.wait_for_function("""key=>player.key===key&&film.currentSrc===player.url&&
                    $('screen').dataset.status==='loaded'&&marker()!==null""",arg='power%02d'%i)
                assert js("""marker()>0 && marker()<film.duration &&
                    Math.floor(marker()*18)===role().highlight.frame &&
                    $('cueName').textContent==='Highlight' && $('cueClip').title.includes(role().highlight.caption)"""),i
                page.keyboard.press('v')
                page.wait_for_function("film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())<.05")
                assert js("""$('playOverlay').hidden&&!$('cueMark').hidden&&film.currentTime>0&&player.atCue&&
                    $('filmState').textContent===role().highlight.caption&&$('artTitle').textContent===role().power"""),i
                signatures.append(js('marker()'))
                page.keyboard.press('Escape')
                page.wait_for_function("!sheet.open&&!player.key")
            assert len(signatures)==23 and min(signatures)>0
            print('PASS 23 range signatures paused at nonzero native highlights with matching captions')
        if all((media/('path%02d.mp4'%k)).is_file() for k in (9,10,11)):
            page.reload()
            allocation=js("Plan.encode(id,book())")
            def playing(key):
                page.wait_for_function("""k=>player.key===k&&$('screen').dataset.status==='loaded'&&film.readyState>=2&&film.currentTime>0&&!film.paused""",arg=key)
                assert js("film.muted&&film.loop&&film.videoWidth>=480&&film.duration>1")
            def shut():
                page.keyboard.press('Escape')
                page.wait_for_function("!sheet.open&&film.paused&&!player.key")
                assert js("Plan.encode(id,book())")==allocation
            for col in range(3):
                key='path%02d'%(col+9)
                q('#branchTitles button').nth(col).click()
                playing(key)
                if col==0:
                    shot('PaladinReplay',1440,900)
                    shot('PaladinReplaySmall',375,780)
                    page.set_viewport_size(dict(width=1280,height=720))
                    q('#filmSeek').focus()
                    page.keyboard.press('ArrowRight')
                    page.keyboard.press('ArrowUp')
                    page.keyboard.press('j')
                    assert js('player.key')==key
                click('cueClip')
                page.wait_for_function("film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())<.05")
                click('restartClip')
                playing(key)
                click('wideClip')
                assert js('sheet.classList.contains("wide")')
                click('wideClip')
                shut()
                page.keyboard.press(str(col+4))
                playing(key)
                shut()
            js("attached=true")
            page.wait_for_function('ready')
            for col,b in enumerate((4,2,5)):
                js("hardware.buttons[3].pressed=true")
                page.wait_for_function("savedKeys[3]")
                tap(b)
                js("hardware.buttons[3].pressed=false")
                page.wait_for_function("!savedKeys[3]")
                playing('path%02d'%(col+9))
                tap(5)
                page.wait_for_function('film.paused')
                tap(1)
                page.wait_for_function("!sheet.open&&film.paused&&!player.key")
                assert js('Plan.encode(id,book())')==allocation
            if (media/'power03.mp4').exists():
                js("hardware.buttons[6].pressed=true")
                page.wait_for_function("savedKeys[6]")
                tap(3)
                js("hardware.buttons[6].pressed=false")
                page.wait_for_function("!savedKeys[6]")
                playing('power03')
                tap(5)
                page.wait_for_function("marker()!==null&&film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())<.05")
                assert js("marker()>0&&$('playOverlay').hidden&&$('cueName').textContent==='Highlight'")
                shut()
            js("attached=false")
            page.wait_for_function("!ready")
            if (media/'form019.mp4').exists():
                page.keyboard.press('4')
                q('#forms button').last.click()
                playing('form019')
                shut()
            if (media/'skill054.mp4').exists():
                q('[data-n="0"]').click()
                click('seeSkill')
                playing('skill054')
                shut()
            if (media/'echo045.mp4').exists():
                click('extraTab')
                click('seeSkill')
                playing('echo045')
                shut()
            # A missing clip and a blocked play request must preserve all
            # planner operations. No request leaves the local media folder.
            page.keyboard.press('4')
            playing('path09')
            js("player.url=new URL('ClassesMedia/no-file.mp4',location.href).href;film.src=player.url")
            page.wait_for_function("$('screen').dataset.status==='missing'")
            assert q('#artFallback').is_visible() and q('#forms').is_visible()
            assert js("""()=>{
             const t=film.currentTime;
             readStick(1000,0,0);readStick(1030,1,0);stepFrame(1);
             return !canSeek()&&!scrub.armed&&film.currentTime===t;
            }""")
            shut()
            page.emulate_media(reduced_motion='reduce')
            page.keyboard.press('4')
            page.wait_for_function("$('screen').dataset.status==='loaded'&&film.paused")
            click('playClip')
            playing('path09')
            shut()
            print('PASS Paladin path playback, pointer, keyboard, gamepad chords, pause at effect, preview and missing-file fallback')
            page.reload()
            allocation=js('Plan.encode(id,book())')
            baseline=js('JSON.stringify(books)')
            def idle():
                js('hardware.axes[2]=hardware.axes[3]=0')
                page.wait_for_function("scrub.armed&&!scrub.axis&&!film.seeking&&film.readyState>=2")
            def still(t,speed):
                page.wait_for_timeout(100)
                assert js("""([t,speed])=>!scrub.armed&&film.paused&&film.currentTime===t&&
                 player.speed===speed&&film.playbackRate===speed""",[t,speed]),js('[film.currentTime,scrub,player.speed]')
            def frames(hz):
                q('#filmSeek').scroll_into_view_if_needed()
                rect=q('#filmSeek').bounding_box()
                mark=q('#cueMark').bounding_box()
                x=mark['x']+mark['width']/2
                y=rect['y']+.5*rect['height']
                before=js('JSON.stringify(book())')
                page.mouse.move(x,y)
                assert js("!hintFrame.hidden&&hintFrame.dataset.cue==='true'")
                page.mouse.click(x,y)
                page.wait_for_function("player.atCue&&film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())<.003")
                page.mouse.down()
                page.mouse.move(rect['x']+rect['width']*(.9 if x<rect['x']+rect['width']*.5 else .1),y,steps=7)
                page.mouse.up()
                page.wait_for_function("!player.atCue&&film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())>.08")
                assert js("!hintFrame.hidden&&hintFrame.dataset.cue==='false'&&hintFrame.textContent.startsWith('Frame ')")
                page.mouse.move(2,2)
                assert js("hintFrame.hidden") and js("JSON.stringify(book())")==before
                # The slider keeps keyboard focus after a drag. V must still
                # jump to the effect without taking away native arrow seeking.
                q('#filmSeek').focus()
                page.keyboard.press('v')
                page.wait_for_function("player.atCue&&film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())<.003")
                assert js("document.activeElement===$('filmSeek')&&JSON.stringify(book())") == before
                page.keyboard.press(',')
                page.wait_for_function("!player.atCue&&film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())>.04")
                click('cueClip')
                page.wait_for_function("player.atCue&&film.paused&&!film.seeking&&Math.abs(film.currentTime-marker())<.003")
                first=js('Math.floor(film.currentTime*recordingHz())')
                assert first>0 and js('recordingHz()')==hz
                q('#filmSeek').focus()
                for stroke,offset in [('.',1),('.',2),(',',1),(',',0)]:
                    page.keyboard.press(stroke)
                    page.wait_for_function("!film.seeking&&film.readyState>=2")
                    assert js("!player.atCue&&player.review&&film.paused&&$('playOverlay').hidden")
                    assert abs(js("film.currentTime")*hz-(first+offset+.1))<.025
            js("hardware.axes[2]=.94;attached=true")
            page.wait_for_function('ready')
            page.keyboard.press('4')
            page.wait_for_function('canSeek()&&film.paused&&!film.seeking')
            still(0,1)
            js('hardware.axes[2]=.21')
            page.wait_for_timeout(90)
            js('hardware.axes[2]=.95')
            still(0,1)
            idle()
            assert js("""()=>[-1,-.63,-.26,0,.26,.63,1].every((x,i)=>
             Math.abs(scrubSpeed(x)-[-2.1,-.66,0,0,0,.66,2.1][i])<.00001)""")
            js('hardware.axes[2]=.26')
            page.wait_for_timeout(90)
            assert js("!scrub.axis&&film.currentTime===0&&film.paused")
            idle()
            page.keyboard.press('k')
            assert js("player.speed===.5&&film.playbackRate===.5&&film.paused")
            js('hardware.buttons[9].pressed=true')
            page.wait_for_function('savedKeys[9]')
            page.wait_for_timeout(160)
            assert js("player.speed===.25&&film.playbackRate===.25&&film.paused&&!$('how').open")
            js('hardware.buttons[9].pressed=false')
            page.wait_for_function('!savedKeys[9]')
            click('clipSpeed')
            assert js("player.speed===1&&film.playbackRate===1")
            click('playClip')
            playing('path09')
            idle()
            js('hardware.axes[2]=.77')
            page.wait_for_function("film.paused&&scrub.axis==='seek'&&film.currentTime>.20")
            idle()
            for direction in [-1,-1,1]:
                t=js('film.currentTime')
                js('d=>hardware.axes[2]=d*.34',direction)
                page.wait_for_function("([t,d])=>(film.currentTime-t)*d>.012",arg=[t,direction])
                idle()
            safe('path09',0)
            frames(18)
            page.keyboard.press('k')
            assert js("player.speed===.5&&film.playbackRate===.5&&film.paused")
            t=js('film.currentTime')
            js('attached=false')
            page.wait_for_function('!ready&&!actor')
            js('hardware.axes[2]=1;hardware.buttons[9].pressed=true;attached=true')
            page.wait_for_function('!!actor&&!ready')
            js('hardware.buttons[9].pressed=false')
            page.wait_for_function('ready')
            still(t,.5)
            idle()
            js("""Object.defineProperty(document,'hasFocus',{value:()=>false,configurable:true});
             window.dispatchEvent(new Event('blur'));hardware.axes[2]=1""")
            page.wait_for_function('!ready&&!actor')
            js("delete document.hasFocus")
            page.wait_for_function('ready')
            still(t,.5)
            idle()
            js('hardware.axes[2]=1')
            page.wait_for_function('t=>film.currentTime>t+.035',arg=t)
            idle()
            tap(7)
            page.wait_for_function("comparingForms()&&canSeek()&&scrub.armed")
            t=js('film.currentTime')
            js('hardware.axes[3]=.95;hardware.axes[2]=.38')
            page.wait_for_function("$('tunePane').scrollTop>0")
            assert js("scrub.axis==='scroll'&&comparingForms()&&film.currentTime") == t
            idle()
            tap(9)
            assert js('comparingForms()&&player.speed===.25&&film.paused')
            safe('path09',0)
            if (media/'skill054.mp4').exists():
                tap(10)
                page.wait_for_function("player.key==='skill054'&&canSeek()&&film.paused")
                frames(16)
                safe('skill054',0)
            js('attached=false')
            page.wait_for_function('!ready')
            shut()
            print('PASS marker clicks, frame hover and drag, K / Menu speeds, precise 16/18 fps steps, stick adjustments, form scrolling, blur, held reconnect, reduced motion and unchanged drafts')
            if args.media:
                def navigate(fragment):
                    # Wait for the actual hashchange handler, including for
                    # deliberately ignored fragments.
                    js("""hash=>new Promise(resolve=>{
                     window.addEventListener('hashchange',()=>resolve(true),{once:true});
                     location.hash=hash;
                    })""",fragment)
                def linked(key,who):
                    page.wait_for_function("k=>player.key===k&&canSeek()&&film.readyState>=2",arg=key)
                    assert js("""i=>id===i&&film.paused&&film.currentTime===0&&
                     $('roles').querySelector('[aria-pressed="true"]').dataset.id===String(i)""",who)
                    safe(key)
                navigate('#play/echo344')
                linked('echo344',22)
                page.reload()
                linked('echo344',22)
                page.keyboard.press('Escape')
                page.wait_for_function('!sheet.open&&!player.key')
                js('setPin(0);clearAll()')
                assert js("book().undo.length>0&&$('confirm').open")
                baseline=js('JSON.stringify(books)')
                navigate('#play/power00')
                assert js("$('confirm').open&&!sheet.open&&id===22")
                click('cancel')
                q('#filter').fill('no such class')
                for key,who in [('power03',3),('form019',3),('path09',3),('power00',0),('skill413',22),('path68',22),('echo045',3)]:
                    navigate('#play/'+key)
                    linked(key,who)
                stamp=js('player.stamp')
                for invalid in ('#play/skill2160','#play/echo1800','#play/power120','#play/form720','#play/path360',
                                '#play/path069','#play/skill0414','#play/power024','#play/path9','#PLAY/power03','#play/path09.mp4',
                                '#play/../power03','#play/power03?extra','#play/file:///power03',
                                '#play/__proto__','#play/%70ath09','#play/https://example.invalid/path09'):
                    navigate(invalid)
                    assert js('player.stamp')==stamp
                    safe('echo045')
                assert js("""()=>{
                 const restore=window.FluxCues.path09;
                 try{delete window.FluxCues.path09;return !filmRoute('#play/path09')}
                 finally{window.FluxCues.path09=restore}
                }""")
                page.keyboard.press('Escape')
                page.wait_for_function('!sheet.open&&!player.key')
                page.emulate_media(reduced_motion='no-preference')
                navigate('#play/path09')
                playing('path09')
                safe('path09')
                print('PASS manifest-only links on load and hash change, altered drafts preserved, confirmation guarded, independent of motion preference')
    assert not issues, issues
    browser.close()
    print('PASS offline class planner')
