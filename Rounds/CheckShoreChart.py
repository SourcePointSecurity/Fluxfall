"""Check the generated offline chart. Add --browser for live controls and layout.

The optional --frames flag keeps original browser captures in Saved/HighSeas/ShoreChart.
--scratch reuses the existing atlas, writing only to Saved/Release14/ShoreChartPreview.
--preview creates the same scratch page from a fresh portable probe.
This design check skips the native export and does not replace release verification.
The browser profile and its simulated Xbox controller never touch game profiles.
"""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
from html.parser import HTMLParser

from ShoreChart import HERE, OUTPUT, SCRATCH, ROOT, TRIPS, catalogue, check, labels, render, verify, observed_walk, cohort_range

# These fixtures exist only in the isolated QA context. Exercise both
# clipboard outcomes without reading or changing the computer clipboard.
PAD = r"""
(() => {
  const device={index:0,id:'Chart QA',mapping:'standard',connected:true,
    axes:[0,0,0,0],buttons:Array.from({length:17},()=>({pressed:false,value:0}))};
  const state={on:false,text:'',deny:false};
  Object.defineProperty(navigator,'getGamepads',{value:()=>state.on?[device]:[]});
  Object.defineProperty(navigator,'clipboard',{value:{writeText:async (value)=>{
    if(state.deny) throw new Error('blocked');
    state.text=value;
  }}});
  window.controlState=state;
  window.padFrame=async data=>{
    state.on=data.on??true;
    device.axes[0]=data.x||0;device.axes[1]=data.y||0;
    device.buttons.forEach((button,i)=>{
      button.pressed=(data.pressed||[]).includes(i);
      button.value=button.pressed?1:0;
    });
    for(let n=0;n<(data.frames||3);n++)await new Promise(requestAnimationFrame);
  };
})();
"""

GEOMETRY = r"""
() => {
  const issue=[], roots=document.querySelectorAll('#chart,#inspector,header,footer');
  const visible=node=>!!(node.offsetWidth || node.offsetHeight || node.getClientRects().length);
  const all=[...document.querySelectorAll('[id]')];
  if (all.length!==new Set(all.map(n=>n.id)).size) issue.push('duplicate IDs');
  if(document.documentElement.scrollWidth>innerWidth+1)issue.push('horizontal page scroll');
  for(const root of roots) {
    const r=root.getBoundingClientRect();
    if(r.left<-.5 || r.right>innerWidth+.5) issue.push('viewport '+root.id);
  }
  for(const node of document.querySelectorAll('button,.ribbon,.checks,.tile-top,.legend,.maphead,.mapgrid,.tabs,#detail,.results,.fields,h1,h2,h3,p,.atlas-card,.wave-sheet,.wave-list li,.school-steps li,.school-choices,.atlas-action')) {
    if(!visible(node))continue;
    if(node.scrollWidth>node.clientWidth+1 || node.scrollHeight>node.clientHeight+2) {
      issue.push([node.id||node.className,node.clientWidth,node.scrollWidth,node.clientHeight,node.scrollHeight]);
    }
  }
  const tiles=[...document.querySelectorAll('.tile')];
  if(tiles.length!==50 || document.querySelectorAll('.boat').length!==5)issue.push('tile count');
  for(const tile of tiles) {
    const signs=tile.querySelector('.signs');
    if(!signs)issue.push('missing signs');
    else if(tile.classList.contains('coastal')!==!!signs.querySelector('use[href="#i-wave"]'))
      issue.push('coast symbol '+tile.id);
  }
  for(const tile of tiles) {
    const r=tile.getBoundingClientRect();
    if(r.width<40 || r.height<38 || !tile.getAttribute('aria-label'))issue.push([tile.id,'size/label']);
    for(const part of tile.querySelectorAll('.tile-name,.signs,.tile-id,.dep,.indicator')) {
      if(!visible(part))continue;
      const b=part.getBoundingClientRect();
      if(b.x<r.x-1 || b.y<r.y-1 || b.right>r.right+1 || b.bottom>r.bottom+1)issue.push([tile.id,'outside tile',part.className]);
    }
  }
  if(document.querySelectorAll('.tile[tabindex="0"]').length!==1)issue.push('roving map cursor');
  if(document.querySelectorAll('.tabs [aria-selected="true"]').length!==1)issue.push('tabs');
  const path=document.querySelector('#course polyline');
  if(path) {
    const r=document.getElementById('course').getBoundingClientRect();
    const active=[...document.querySelectorAll('.tile.onpath')];
    if(active.length!==path.points.numberOfItems)issue.push('path length');
    for (let i=0;i<path.points.numberOfItems;i++) {
      const p=path.points.getItem(i);
      if(!active.some(tile=>{
        const b=tile.getBoundingClientRect();
        return Math.abs((b.left+b.right)/2-r.left-p.x)<1.1 && Math.abs((b.top+b.bottom)/2-r.top-p.y)<1.1;
      }))issue.push(['displaced leg',i]);
    }
  }
  if(document.getElementById('drawer').open) {
    const d=document.getElementById('drawer');
    if(d.scrollWidth>d.clientWidth+1 || d.offsetHeight>innerHeight || d.offsetWidth>innerWidth)issue.push('drawer size');
    const actions=[...d.querySelectorAll('#visitReach,.school-choices button')];
    for(const button of actions)
      if(button.offsetHeight<44 || button.offsetWidth<44) issue.push('atlas control too small');
    for (let i=1;i<actions.length;i++)
      if(actions[i-1].getBoundingClientRect().right>actions[i].getBoundingClientRect().left)
        issue.push('overlapping Dockcraft choices');
    for(const wave of d.querySelectorAll('.wave-list li')){
      if(wave.querySelectorAll('i').length!==Number(wave.querySelector('b').textContent)) issue.push('incorrect wave bars');
    }
    if(d.querySelector('#postSession')) {
      const rail=[...d.querySelectorAll('.post-seal,.post-water')];
      for (let i=1;i<rail.length;i++)
        if(rail[i-1].getBoundingClientRect().right>rail[i].getBoundingClientRect().left)
          issue.push('overlapping stamps and ferry');
      for(const button of d.querySelectorAll('#postActions button')) {
        if(button.offsetHeight<44 || button.offsetWidth<44)issue.push('touch size');
      }
      for(const art of d.querySelectorAll('.post-view use,.post-rail use'))
        if(!document.querySelector(art.getAttribute('href')))issue.push('missing symbol');
      if(!d.querySelector('.post-seal[aria-current="step"]'))issue.push('no active stop');
    }
  }
  return issue.slice(0,8);
}
"""


# Run the actual choice buttons at short landscape heights as well as portrait
# widths. A controller user must see a decision without scrolling to find it.
SHORT_POST=r"""
() => {
  const controls=('light open district collect request cancel request confirm retrieve return request confirm '+
    'guard detour resume open district collect request confirm aim return request confirm fight return exit').split(' ');
  const failures=[];
  for (const action of controls) {
    const choice=document.getElementById('post_'+action);
    if(!choice)throw new Error('missing '+action);
    const drawer=document.getElementById('drawer');
    const bounds=drawer.getBoundingClientRect(),buttons=document.getElementById('postActions').getBoundingClientRect();
    if(buttons.bottom>bounds.bottom-3 || drawer.scrollWidth>drawer.clientWidth+1)
      failures.push([action,buttons.bottom-bounds.bottom,drawer.scrollWidth-drawer.clientWidth]);
    if(action==='exit' && document.body.dataset.reach==='1' && document.getElementById('postReport'))
      failures.push('cross-atlas evidence');
    choice.click();
  }
  return {failures:failures,steps:controls.length};
}
"""


class Standalone(HTMLParser):
    def __init__(self):
        super().__init__()
        self.names = set()
        self.targets = []
        self.csp = ""
        self.scripts = 0

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            assert attrs["id"] not in self.names, attrs["id"]
            self.names.add(attrs["id"])
        if tag == "meta" and attrs.get("http-equiv") == "Content-Security-Policy":
            self.csp = attrs["content"]
        if tag == "script":
            self.scripts += 1
        assert not set(attrs).intersection({"src", "srcset", "poster", "action", "formaction"}), attrs
        for name in ("href", "xlink:href"):
            if name in attrs:
                assert attrs[name].startswith("#"), attrs
                self.targets.append(attrs[name][1:])


def read_atlas(content):
    return json.loads(content.split('<script id="atlas" type="application/json">',1)[1].split('</script>',1)[0])


def scratch_export(live=False):
    global OUTPUT, SCRATCH
    # Validate routes and labels before reusing an existing atlas. The production
    # path additionally compiles the native path probe and requires byte parity.
    atlas=catalogue() if live else read_atlas(OUTPUT.read_text(encoding="utf8"))
    for key,names in labels().items():
        assert names==atlas[key], ("Stale atlas",key)
    transfers=[]
    for index,route in enumerate(atlas["paths"]):
        site,boat=index//atlas["count"],-1
        for token in route:
            if int(token)>=4:
                boat=site
            site=atlas["ports"][site]["neighbors"][int(token)%4]
        transfers.append(boat)
    verify(atlas,transfers)
    SCRATCH=ROOT/"Saved/Release14/ShoreChartPreview"
    SCRATCH.mkdir(exist_ok=True,parents=True)
    OUTPUT=SCRATCH/"ShoreChart.html"
    OUTPUT.write_bytes(render(atlas))
    print("Scratch chart /", "fresh portable export" if live else "existing verified atlas", "/", OUTPUT)


def check_report(atlas):
    # A cached export must not carry any metrics into a build without the
    # original report. Never fabricate journeys to populate an empty chart.
    old=dict(atlas,auroraWalk={"stale":True})
    assert "auroraWalk" not in read_atlas(render(old,report=None).decode("utf8"))
    assert atlas.get("auroraWalk")==observed_walk(atlas)
    def reject(report):
        try:
            cohort_range(atlas,report)
        except (ValueError,KeyError,TypeError,IndexError):
            return
        raise AssertionError("malformed postal report accepted")
    reject({})
    reject({"schema":1,"route":"Wrong line","sites":[]})
    if not TRIPS.exists():
        assert "auroraWalk" not in atlas
        print("Aurora report PASS / unpublished, stale summary discarded")
        return
    report=json.loads(TRIPS.read_text(encoding="utf8"))
    rows=report["runs"]
    distances=[r["stops"][-1]["stampMetres"] for r in rows]
    assert atlas["auroraWalk"]==dict(low=min(distances),high=max(distances),samples=60)
    reject(dict(report,runs=rows[:-1]))
    reject(dict(report,totals=dict(report["totals"],writes=1)))
    for change in (dict(sha256=rows[1]["sha256"]),dict(ferries=0),dict(writes=1),dict(status="loss"),
                   dict(stops=rows[0]["stops"][:-1]),dict(stamps=4),dict(metres=float("nan"))):
        reject(dict(report,runs=[dict(rows[0],**change),*rows[1:]]))
    print("Aurora report PASS / 60 completed journeys, only count and range embedded, damaged reports rejected")


def structure(scratch=False,preview=False):
    if scratch or preview:
        scratch_export(live=preview)
    else:
        check()
    content = OUTPUT.read_text(encoding="utf8")
    atlas=read_atlas(content)
    check_report(atlas)
    parser = Standalone()
    parser.feed(content)
    parser.close()
    assert parser.scripts == 2
    assert all(rule in parser.csp for rule in ("default-src 'none'", "connect-src 'none'", "form-action 'none'"))
    assert not set(parser.targets)-parser.names
    assert not re.search(r"https?://(?!www\.w3\.org/2000/svg)", content)
    assert "@@RULES@@" not in content and "http-equiv" in content
    assert not any(call in content for call in ("fetch(", "XMLHttpRequest", "new WebSocket(", "eval(", "document.write("))
    print(f"Standalone PASS / {len(parser.targets)} local anchors / embedded rules, art and controls")


class Workbench:
    def __init__(self, page, frames):
        self.page = page
        self.frames = frames
        self.uri = OUTPUT.resolve().as_uri()
        self.geometries = 0
        self.receipts = []

    def get(self, key):
        return self.page.locator("#" + key)

    def click(self, key):
        self.get(key).click()

    def select(self, key, value):
        self.get(key).select_option(str(value))

    def key(self, key):
        self.page.keyboard.press(key)

    def cast(self):
        return self.page.evaluate("location.hash.slice(1)")

    def go(self, code):
        self.page.goto(self.uri + ("#" + code if code else ""))
        self.frame()
        assert self.get("tileC3").is_visible() and self.get("tileJ5").is_visible()

    def frame(self, **data):
        data.setdefault("on", False)
        self.page.evaluate("data=>padFrame(data)", data)

    def pad(self, key):
        self.frame(on=True, pressed=[key])
        self.frame(on=True)

    def fit(self, label):
        # Let layout and the deferred SVG route update independently.
        self.page.evaluate("async()=>{for(let i=0;i<3;i++)await new Promise(requestAnimationFrame)}")
        issues = self.page.evaluate(GEOMETRY)
        assert not issues, (label, self.page.viewport_size, issues)
        self.geometries += 1

    def snap(self, key):
        if not self.frames:
            return
        self.page.evaluate("document.getElementById('toast').hidden=true")
        self.page.screenshot(path=SCRATCH/(key+".png"), full_page=not self.get("drawer").is_visible())
        self.receipts.append(key)

    def use_routes(self):
        self.go("")
        assert self.get("origin").input_value() == "12" and self.get("destination").input_value() == "32"
        assert self.page.locator(".boat.chosen").get_attribute("id") == "ferry2"
        assert "Lift Station" in self.get("summary").inner_text()
        self.fit("initial")
        self.snap("Desktop")
        self.get("tileG3").focus()
        self.key("ArrowUp")
        assert self.get("destination").input_value()=="27" and self.cast()==""
        self.key("Escape")
        assert self.get("destination").input_value()=="32"
        self.key("PageDown")
        assert self.get("destination").input_value()=="7"
        self.key("Enter")
        assert self.cast()=="C3-B3"
        self.key("w")
        self.key("x")
        assert self.cast()=="A3-B3"
        self.key("ArrowRight")
        self.key("Enter")
        assert self.cast()=="A3-A4"
        self.key("t")
        self.key("Space")
        assert self.cast()=="A3-A3" and not self.get("advance").count()
        self.select("origin",12)
        self.select("destination",32)
        assert self.cast()=="C3-G3"
        self.click("compare")
        assert self.page.locator("[data-via]").count()==5
        self.fit("ferries")
        self.snap("Ferries")
        self.page.locator('[data-via="0"]').click()
        assert self.cast()=="C3-G3?via=1" and "+4" in self.get("summary").inner_text()
        self.click("reverse")
        assert self.cast()=="G3-C3?via=1" and "F1" in self.get("summary").inner_text()
        self.click("reverse")
        self.click("steps")
        assert self.page.locator(".log-step").count()==8
        assert self.page.locator(".log-step.ferry").count()==1
        self.page.locator('[data-start="20"]').click()
        assert self.cast()=="E1-G3?via=1"
        self.click("advance")
        assert self.cast()=="F1-G3"
        for j in range(5):
            for a,b in [(20+j,25+j),(25+j,20+j)]:
                self.click("ferry"+str(j))
                self.page.locator(f'[data-sail="{a}-{b}"]').click()
                assert self.get("origin").input_value()==str(a)
                assert self.get("destination").input_value()==str(b)
                assert self.page.locator(".ribbon li").count()==2
        self.click("find")
        self.select("filter","coast")
        assert self.page.locator(".result").count()==4
        self.get("search").fill("pearl")
        assert self.page.locator(".result").count()==1
        self.page.locator(".result").click()
        assert self.get("destination").input_value()=="22"
        self.click("find")
        self.select("filter","citadel")
        assert self.page.locator(".result").count()==8
        self.get("search").fill("<img onerror=alert()>")
        assert not self.page.locator(".result").count() and not self.page.locator("img").count()
        self.key("Escape")
        print("Route controls PASS / preview, pin, reversal, five ferries both ways, detour and search")

    def jobs(self):
        self.go("C3-G3")
        self.click("match")
        self.select("order0",0)
        self.select("order1",0)
        assert self.get("applyJobs").is_disabled()
        self.select("order1",1)
        assert "Matched all 50" in self.get("evidenceReport").inner_text()
        self.click("applyJobs")
        assert self.cast()=="C3-G3?jobs=A10.A21"
        self.click("find")
        self.select("filter","job0")
        assert self.page.locator(".result").count()==7
        self.select("filter","job7")
        assert self.page.locator(".result").count()==7
        self.select("filter","job6")
        assert self.page.locator(".result").count()==6
        self.page.locator(".result").first.click()
        assert "Beat the flood" in self.get("district").inner_text()
        self.click("match")
        self.select("sighting1",0)
        assert self.get("applyJobs").is_disabled()
        self.select("order1",-1)
        self.click("applyJobs")
        self.click("region")
        self.click("editJobs")
        self.click("addRow")
        assert self.get("sighting2").is_visible()
        self.click("clearJobs")
        assert "jobs" not in self.cast()
        self.click("tileH3")
        assert "Read the stars" in self.get("district").inner_text()
        self.click("tileC3")
        assert "Light the harbor" in self.get("district").inner_text()
        self.click("jobList")
        assert self.page.locator(".log-step").count()==8
        self.click("close")
        self.click("details")
        self.click("allOrders")
        assert self.page.locator(".log-step").count()==8
        self.click("close")
        self.click("tileA1")
        assert self.get("rival").is_disabled()
        self.click("secure")
        self.click("cache")
        self.click("rival")
        self.click("tileA2")
        assert self.page.locator(".shield-note b").inner_text()=="8%"
        self.click("tileA1")
        self.click("jump")
        self.click("arrived")
        assert self.cast().startswith("A1-A1?")
        self.click("secure")
        self.click("cancel")
        assert self.get("secure").get_attribute("aria-pressed")=="true"
        self.click("secure")
        self.click("approve")
        assert self.get("rival").is_disabled() and self.get("cache").get_attribute("aria-pressed")=="true"
        docks=".".join(f"{letter}{number}" for letter in "ABCDEFGHIJ" for number in range(1,6))
        self.go("C3-C3?secured="+docks)
        assert self.get("rival").is_disabled() and self.get("won").is_visible()
        self.click("won")
        assert "won=1" in self.cast()
        self.click("unwon")
        assert "won=1" not in self.cast() and self.get("won").is_visible()
        print("Order log PASS / contradiction, partial and full matches, fixed jobs, neighbor shields, defense, undo")

    def delivery(self):
        self.go("C3-G3")
        self.click("lineTab")
        assert self.cast()=="C3-G3?line=5"
        assert self.get("openRoot").is_visible()
        self.click("openRoot")
        for i,code in enumerate(("C3","D3","E3","F3","G3")):
            assert self.get("stamp").inner_text().endswith(code)
            self.click("stamp")
            assert self.page.locator(".stoplist .done").count()==i+1
            if i==2:
                self.snap("Delivery")
                self.click("plotLeg")
                assert self.cast().startswith("E3-F3?")
                self.click("lineTab")
                self.click("pickupRoute")
                assert self.cast().startswith("E3-E3?")
                self.click("lineTab")
        assert not self.get("stamp").count() and "420 XP" in self.get("linePanel").inner_text()
        self.click("unstamp")
        assert "G3" in self.get("stamp").inner_text()
        self.click("stamp")
        self.click("routeTab")
        assert self.page.locator(".shield-note b").inner_text()=="12%"
        self.click("tileC3")
        self.click("secure")
        self.click("approve")
        assert "stamps=" not in self.cast()
        self.click("lineTab")
        self.select("lineSelect",9)
        assert "The Last Star" in self.get("linePanel").inner_text()
        self.click("openRoot")
        self.click("stamp")
        self.click("share")
        assert self.get("code").input_value().startswith("#J5-J1?line=10")
        self.click("close")
        self.click("lineHelp")
        assert "quartermaster" in self.get("detail").inner_text()
        self.click("close")
        self.click("markTab")
        self.click("tryFive")
        assert self.get("charge").input_value()=="24"
        self.click("heal")
        assert self.get("charge").input_value()=="0" and self.get("nova").is_disabled()
        self.click("kill")
        self.click("boss")
        assert self.get("charge").input_value()=="7"
        self.select("spec",2)
        self.get("level").fill("1200")
        self.key("Enter")
        self.get("level").blur()
        assert self.get("charge").input_value()=="7"
        self.click("boss")
        assert self.get("charge").input_value()=="12"
        self.snap("Waymark")
        self.click("nova")
        self.click("boss")
        self.click("routeTab")
        self.click("tileF3")
        self.click("advance")
        assert "wm=1200.2.6" in self.cast()
        self.click("region")
        self.get("regionValue").fill("10001")
        assert self.get("setRegion").is_disabled()
        self.get("regionValue").fill("4")
        self.click("setRegion")
        self.click("approve")
        assert "region=4" in self.cast() and "wm=1200.2.0" in self.cast() and "stamps" not in self.cast()
        assert "Open ocean" in self.get("tileE4").get_attribute("title")
        print("Freight and Waymark PASS / five stops, resume, stamp undo, root reset, level 5 and 1200, both spends and region change")

    def sharing(self):
        self.go("C3-G3?region=4&via=2&jobs=A10.A21&secured=C3&stamps=0000300000&wm=75.1.11")
        original=self.cast()
        self.click("share")
        brief=self.get("code").input_value()
        assert brief=="#C3-G3?region=4&via=2&jobs=A10.A21"
        self.click("copy")
        assert self.page.evaluate("controlState.text")==brief
        self.page.evaluate("controlState.deny=true")
        self.click("fullCode")
        assert self.get("code").input_value()=="#"+original
        self.click("copy")
        self.page.wait_for_function("document.getElementById('copyReport').textContent.includes('Ctrl+C')")
        self.click("saveHere")
        assert self.get("loadHere").is_enabled()
        self.get("paste").fill("#C3-Z8?jobs=A10")
        self.click("loadCode")
        assert "Invalid" in self.get("pasteReport").inner_text() and self.cast()==original
        self.get("paste").fill("#A1-J5")
        self.click("loadCode")
        self.click("approve")
        assert self.cast()=="A1-J5"
        self.page.reload()
        self.click("share")
        self.click("saveHere")
        self.click("cancel")
        self.click("share")
        self.click("loadHere")
        self.click("approve")
        assert self.cast()==original
        self.page.reload()
        assert self.get("destination").input_value()=="32" and "stamps=0000300000" in self.cast()
        self.go("C3-G3?region=0")
        assert self.get("tileG3").get_attribute("aria-pressed")=="true"
        assert "Unknown route" in self.get("toast").inner_text()
        self.go("C3-G3")
        self.page.evaluate("""Object.defineProperty(window,'localStorage',{get(){throw new Error('offline')}})""")
        self.click("share")
        assert self.get("loadHere").is_disabled()
        self.click("saveHere")
        assert "blocked" in self.get("copyReport").inner_text()
        self.click("close")
        self.page.reload()
        print("Sharing PASS / route only, full log, save, reload, import, invalid code, blocked clipboard and storage")

    def atlases(self):
        """A per-atlas URL and log can be changed or imported without leaking to the other side."""
        lantern="C3-G3?region=4&via=2&jobs=A10.A21&secured=C3&stamps=0000300000&wm=75.1.11"
        cinder="A1-J5?reach=cinder&region=42&via=4&jobs=A10.A21&secured=A1.B4&rivals=B4&caches=G3&stamps=3000000000&wm=100.2.3"
        initial="C3-G3?reach=cinder"
        self.go(lantern)
        self.page.reload()
        store="Fluxfall.ShoreChart.v1"
        other=store+".cinder"
        # This context has only the local file and is discarded by browser_check.
        self.page.evaluate("key=>localStorage.removeItem(key)",other)
        self.page.evaluate("pair=>localStorage.setItem(...pair)",[store,"#"+lantern])
        def read(key):
            return self.page.evaluate("key=>localStorage.getItem(key)",key)
        def saved():
            assert read(store)=="#"+lantern and read(other)=="#"+cinder
        def titles(second):
            assert self.get("reachName").inner_text()==("Cinder Sound" if second else "Lantern Coast")
            assert self.get("firstShore").text_content()==("Kilnwater" if second else "Glasswake")
            assert self.get("lastShore").text_content()==("Moonreef" if second else "Stormreach")
            assert self.page.evaluate("""other=>{
              const names=other?Atlas.otherNames:Atlas.names;
              return names.every((name,i)=>{
                const tile=document.querySelector('[data-site="'+i+'"]');
                return tile.querySelector('.tile-name').textContent===name &&
                 tile.title.includes(name) && tile.getAttribute('aria-label').includes(name) &&
                 ['origin','destination'].every(id=>document.getElementById(id).options[i].text.includes(name));
              }) && [...document.querySelectorAll('.boat')].every((b,i)=>[20,25].every(first=>
                b.title.includes(names[first+i]) && b.getAttribute('aria-label').includes(names[first+i])));
            }""",second)
        titles(False)
        self.key("g")
        assert self.get("visitReach").is_visible() and "Open Cinder Sound" in self.get("visitReach").inner_text()
        self.fit("two atlas cards")
        self.snap("Atlas")
        self.key("Escape")
        assert self.cast()==lantern
        self.get("reach").tap()
        self.get("visitReach").tap()
        assert self.cast()==initial
        titles(True)
        assert self.get("region").inner_text()=="Region 01" and "0 / 50" in self.get("tally").inner_text()
        self.click("share")
        assert self.get("loadHere").is_disabled() and self.get("code").input_value()=="#"+initial
        self.click("close")
        self.fit("Cinder Sound")
        self.snap("Cinder")
        for tile,title in (("C1","Beach"),("E1","Open ocean"),("F1","Tidal delta")):
            assert title in self.get("tile"+tile).get_attribute("title")
        assert "Beach" not in self.get("tileC3").get_attribute("title")
        self.click("tileH3")
        assert "Bring them home" in self.get("district").inner_text()
        self.click("tileC3")
        assert "Cut the grid" in self.get("district").inner_text()
        assert "3 waves" in self.get("defense").inner_text() and "The Kraken" in self.get("defense").inner_text()
        self.click("defense")
        assert self.page.locator(".wave-list b").all_inner_texts()==["5","6","7"]
        assert "2.25 s" in self.get("watchBrief").inner_text() and "Pendrake" in self.get("watchBrief").inner_text()
        assert self.get("valve").is_visible()
        self.fit("Kilns defense")
        self.snap("Kilns")
        self.get("watchSchool").tap()
        for branch,key,perk,recovery in [(0,"Ctrl","shockwave",5),(1,"Space","health",8),(2,"27 m","12% mana",7)]:
            assert self.get("school"+str(branch)).get_attribute("aria-pressed")=="true"
            assert key in self.get("schoolTrigger").inner_text()
            rows=self.page.locator(".school-steps li").all_inner_texts()
            assert len(rows)==6 and perk in " ".join(rows)
            assert f"{recovery+2} s recovery" in rows[3] and f"{recovery} s recovery" in rows[4]
            assert "9,000 XP" in rows[5]
            self.fit("Dockcraft "+str(branch))
            self.key("ArrowRight")
        assert self.get("school0").get_attribute("aria-pressed")=="true"
        self.snap("Dockcraft")
        self.key("Escape")
        self.click("tileG3")
        self.click("match")
        self.select("order0",0)
        self.select("order1",1)
        self.click("applyJobs")
        assert self.cast()==initial+"&jobs=A10.A21"
        self.click("find")
        for job,n in [(0,6),(2,7),(3,7),(7,6)]:
            self.select("filter","job"+str(job))
            assert self.page.locator(".result").count()==n
        self.select("filter","waves2")
        assert self.page.locator(".result").count()==0
        self.select("filter","waves3")
        assert self.page.locator(".result").count()==1 and "Marrow Kilns" in self.get("results").inner_text()
        self.get("search").fill("pendrake")
        assert "Possible variant" in self.get("results").inner_text()
        self.select("filter","waves4")
        assert sorted(self.page.locator(".result").evaluate_all("rows=>rows.map(r=>+r.dataset.goal)"))==[27,42]
        assert all("4 waves" in title and "Pendrake" in title for title in self.page.locator(".result").all_inner_texts())
        self.get("search").fill("Marrow Kilns")
        assert self.page.locator(".result").count()==0, "3-wave home in 4-wave list"
        self.get("search").fill("")
        self.select("filter","waves5")
        assert self.page.locator(".result").count()==self.page.evaluate(
            "Atlas.ports.filter(port=>port.risk>=4).length")
        self.fit("wave search")
        self.click("close")
        self.click("share")
        self.get("paste").fill("#"+cinder)
        self.click("loadCode")
        assert "Cinder Sound" in self.get("detail").inner_text() and "Petal Lock" in self.get("detail").inner_text()
        self.click("approve")
        assert self.cast()==cinder
        self.click("share")
        assert self.get("code").input_value()=="#"+cinder.split("&secured=")[0]
        self.click("fullCode")
        assert self.get("code").input_value()=="#"+cinder
        self.click("saveHere")
        self.click("close")
        saved()
        self.key("g")
        self.key("Enter")
        titles(False)
        assert self.cast()==lantern
        self.click("tileA4")
        edited=self.cast()
        assert edited!=lantern
        self.click("share")
        self.get("paste").fill("#"+initial)
        self.click("loadCode")
        self.click("cancel")
        assert self.cast()==edited
        self.click("share")
        self.get("paste").fill("#"+initial)
        self.click("loadCode")
        self.click("approve")
        assert self.cast()==initial
        saved()
        # Returning from a different atlas opens the in-tab working log,
        # never overwriting it with the last browser save.
        self.click("reach")
        self.click("visitReach")
        assert self.cast()==edited
        self.click("share")
        self.click("loadHere")
        self.click("approve")
        assert self.cast()==lantern
        self.key("g")
        self.key("Enter")
        self.click("share")
        self.click("loadHere")
        self.click("approve")
        assert self.cast()==cinder
        self.page.reload()
        titles(True)
        assert self.cast()==cinder and "2 / 50" in self.get("tally").inner_text()
        self.click("region")
        assert "beach at C1" in self.get("detail").inner_text()
        self.get("regionValue").fill("10000")
        self.click("setRegion")
        self.click("approve")
        assert self.cast()=="A1-J5?reach=cinder&region=10000&wm=100.2.0"
        self.click("region")
        self.click("reset")
        self.click("approve")
        assert self.cast()==initial
        saved()
        self.page.evaluate("pair=>localStorage.setItem(...pair)",[other,"#"+lantern])
        self.click("share")
        assert self.get("loadHere").is_disabled(), "wrong atlas accepted from Cinder browser slot"
        self.click("close")
        self.page.evaluate("pair=>localStorage.setItem(...pair)",[other,"#"+cinder])
        self.click("share")
        self.get("paste").fill("#"+lantern)
        self.click("loadCode")
        assert "Compass Dock" in self.get("detail").inner_text() and "Lantern Coast" in self.get("detail").inner_text()
        self.click("approve")
        titles(False)
        assert self.cast()==lantern
        saved()
        print("Atlas logs PASS / direct and cross imports, separate saves, reset, reopen, swapped-slot refusal and legacy links")

    def gamepad(self):
        self.go("C3-G3")
        self.page.bring_to_front()
        assert self.page.evaluate("document.hasFocus()")
        self.frame(on=True,pressed=[2])
        assert self.cast()=="C3-G3", "reconnection accepted a held X"
        self.frame(on=True)
        self.pad(12)
        assert self.get("destination").input_value()=="27" and self.cast()=="C3-G3"
        self.pad(1)
        assert self.get("destination").input_value()=="32"
        assert "D-pad" in self.get("hint").inner_text()
        self.frame(on=True,x=0.81)
        self.frame(on=True)
        self.pad(0)
        assert self.cast()=="C3-G4"
        self.pad(6)
        self.pad(0)
        assert self.cast()=="C3-B4"
        self.pad(7)
        self.pad(2)
        assert self.cast()=="G4-B4"
        self.pad(3)
        self.pad(0)
        assert self.cast()=="G4-G4"
        self.pad(5)
        assert self.get("linePanel").is_visible()
        self.pad(8)
        assert self.page.evaluate("document.activeElement.id")=="lineSelect"
        self.pad(15)
        assert self.get("lineSelect").input_value()=="6"
        self.pad(13)
        self.pad(0)
        assert "secured=C5" in self.cast()
        self.pad(1)
        self.pad(5)
        assert self.get("markPanel").is_visible()
        self.pad(15)
        assert self.get("level").input_value()=="2"
        self.pad(9)
        assert self.get("drawer").is_visible()
        self.pad(1)
        assert not self.get("drawer").is_visible()
        self.pad(5)
        assert self.get("routePanel").is_visible()
        saved=self.cast()
        self.frame(on=False)
        self.frame(on=True,x=0.88,pressed=[0,3])
        self.frame(on=True,pressed=[0])
        self.frame(on=True)
        assert self.cast()==saved and not self.page.locator(".cursor").count()
        self.frame(on=False)
        assert "D-pad" not in self.get("hint").inner_text()
        self.frame(on=True,pressed=[10])
        self.frame(on=True)
        assert not self.get("drawer").is_visible()
        self.pad(10)
        assert self.get("visitReach").is_visible()
        self.pad(1)
        assert self.cast()==saved
        self.pad(10)
        self.pad(0)
        assert self.get("reachName").inner_text()=="Cinder Sound"
        other=self.cast()
        self.pad(11)
        assert self.get("school0").get_attribute("aria-pressed")=="true"
        self.pad(5)
        assert self.get("school1").get_attribute("aria-pressed")=="true"
        self.pad(15)
        assert self.get("school2").get_attribute("aria-pressed")=="true"
        previous=self.page.viewport_size
        self.page.set_viewport_size({"width":640,"height":360})
        self.fit("controller guide")
        self.pad(7)
        assert self.get("drawer").evaluate("d=>d.scrollTop>0")
        self.pad(6)
        assert self.get("drawer").evaluate("d=>d.scrollTop===0")
        self.page.set_viewport_size(previous)
        self.pad(1)
        assert self.cast()==other
        self.pad(10)
        self.frame(on=False)
        self.frame(on=True,pressed=[0])
        self.frame(on=True)
        assert self.cast()==other and self.get("visitReach").is_visible(),"held A accepted after reconnect"
        self.pad(0)
        assert self.cast()==saved
        self.frame(on=False)
        print("Controller PASS / virtual Xbox pad, left stick, D-pad, triggers, bumpers, face buttons, View, Menu and held reconnect")

    def rehearsal(self):
        self.go("C3-G3?region=4&secured=C3&stamps=0000300000&wm=75.1.11")
        self.page.bring_to_front()
        before=self.cast()
        stored=self.page.evaluate("localStorage.getItem('Fluxfall.ShoreChart.v1')")
        assert "stamps=0000300000" in before
        def step(phase,n,crossings):
            receipt=self.get("postSession")
            actual=[receipt.get_attribute("data-"+key) for key in ("phase","stamps","crossings","ferries")]
            assert actual==[phase,str(n),str(crossings),str(int(crossings>=3))],actual
            assert self.page.locator(".post-seal.paid").count()==n
            assert self.page.locator(".post-seal[aria-current] span:first-child").inner_text()=="CDEFG"[crossings]+"3"
            assert self.cast()==before
            assert self.page.locator("#postReport").count()==int(phase=="done" and has_metrics)
            self.fit("Aurora Post "+phase)
        has_metrics=self.page.evaluate("!!Atlas.auroraWalk")
        self.click("postRoute")
        step("prepare",0,0)
        assert "2.25" in self.get("postSession").inner_text()
        self.snap("AuroraDock")
        self.key("ArrowRight")
        self.key("Enter")
        step("prepare",0,0)
        assert "secure" in self.get("postNote").inner_text()
        self.key("ArrowLeft")
        self.key("Enter")
        step("map",0,0)
        self.key("m")
        step("region",0,0)
        self.key("r")
        assert "Region" in self.get("postNote").inner_text()
        self.key("e")
        step("pickup",0,0)
        self.key("r")
        assert "salvage" in self.get("postNote").inner_text()
        self.get("close").focus()
        self.key("r")
        step("pickup",0,0)
        self.get("post_wrong").focus()
        self.key("ArrowLeft")
        self.key("r")
        step("gate",1,0)
        # A held key cannot accept the confirmation just opened.
        self.page.keyboard.down("Enter")
        self.page.keyboard.down("Enter")
        self.page.keyboard.up("Enter")
        step("confirm",1,0)
        self.key("Escape")
        step("gate",1,0)
        assert "cancelled" in self.get("postNote").inner_text()
        self.key("Space")
        self.key("Enter")
        step("core",1,1)
        self.click("post_wrong")
        assert "first" in self.get("postNote").inner_text()
        self.click("post_retrieve")
        step("mast",1,1)
        self.click("post_return")
        step("gate",2,1)
        self.page.set_viewport_size({"width":320,"height":640})
        self.get("post_request").tap()
        self.get("post_confirm").tap()
        step("relay",2,2)
        self.get("post_wrong").tap()
        assert "8 m" in self.get("postNote").inner_text()
        self.get("post_guard").tap()
        step("gate",3,2)
        assert "South ferry" in self.get("postTitle").inner_text()
        self.snap("AuroraFerry")
        self.get("post_detour").tap()
        step("detour",3,2)
        assert "E3" in self.get("postSession").inner_text()
        self.get("post_resume").tap()
        step("map",3,2)
        self.frame(on=True)
        self.pad(15)
        self.pad(5)
        self.pad(2)
        step("gate",3,2)
        self.pad(0)
        step("confirm",3,2)
        self.pad(1)
        step("gate",3,2)
        self.pad(0)
        self.frame(on=False)
        step("gate",3,2)
        self.frame(on=True,pressed=[0])
        self.frame(on=True)
        step("gate",3,2)
        self.pad(0)
        self.pad(0)
        step("storm",3,3)
        self.pad(0)
        assert "2.4" in self.get("postNote").inner_text()
        self.pad(6)
        step("mast",3,3)
        self.pad(0)
        self.pad(0)
        self.pad(0)
        step("terminal",4,4)
        self.pad(0)
        step("mast",4,4)
        self.pad(0)
        step("done",5,4)
        text=self.get("postSession").inner_text()
        assert all(value in text for value in ("420 XP","170 Alloy","12%"))
        if has_metrics:
            report=self.get("postReport").inner_text()
            assert "60 completed scripted trips" in report
            assert self.page.evaluate("""()=>['low','high'].every(key=>document.getElementById('postReport')
              .innerText.includes(Atlas.auroraWalk[key].toLocaleString('en-US',{minimumFractionDigits:1,maximumFractionDigits:1})))""")
        self.snap("AuroraDelivered")
        self.pad(15)
        self.pad(0)
        step("prepare",0,0)
        self.pad(1)
        self.frame(on=False)
        assert not self.get("drawer").is_visible() and self.cast()==before
        assert self.page.evaluate("localStorage.getItem('Fluxfall.ShoreChart.v1')")==stored
        self.page.set_viewport_size({"width":1366,"height":768})
        self.go("C3-G3")
        self.frame(on=True)
        self.pad(5)
        self.pad(8)
        self.pad(13)
        assert self.page.evaluate("document.activeElement.id")=="postLine"
        self.pad(0)
        self.pad(0)
        self.pad(15)
        self.pad(4)
        self.pad(2)
        assert "salvage" in self.get("postNote").inner_text()
        self.pad(14)
        self.pad(2)
        assert self.get("postSession").get_attribute("data-stamps")=="1"
        self.pad(1)
        self.frame(on=False)
        self.go("aurora")
        assert self.cast()=="C3-G3" and self.get("postSession").get_attribute("data-phase")=="prepare"
        self.key("Escape")
        assert not self.get("drawer").is_visible()
        views=[(320,568),(360,640),(390,812),(540,320),(568,320),(600,330),(640,360),
               (812,375),(844,390),(1024,576),(1280,720)]
        for w,h in views:
            self.page.set_viewport_size({"width":w,"height":h})
            self.key("p")
            layout=self.page.evaluate(SHORT_POST)
            assert not layout["failures"], (w,h,layout)
            assert self.cast()=="C3-G3"
        print("Practice layout PASS /",len(views)*layout["steps"],"decisions across portrait and landscape")
        print("Aurora Post PASS / 5 stamps, 4 crossings, 1 ferry, detour, reconnect, practice isolation /",
              "verified distance range" if has_metrics else "no published metrics")

    def defenses(self):
        self.page.set_viewport_size({"width":1366,"height":768})
        all_docks=".".join(letter+str(i) for letter in "ABCDEFGHIJ" for i in range(1,6))
        for side in (0,1):
            tag="reach=cinder&" if side else ""
            self.go("C3-C3?"+tag+"region=1")
            self.click("defense")
            info=self.get("watchBrief").inner_text()
            assert ("Cooling valve" in info)==bool(side)
            assert ("The Kraken" if side else "Molten Titan") in info
            assert ("2.25 s" if side else "3 s warning") in info
            self.click("close")
            self.go("C3-C3?"+tag+"region=10000&secured="+all_docks)
            assert self.get("won").is_visible()
            assert ("Marrow Kilns" if side else "Compass Dock") in self.get("district").inner_text()
            self.click("find")
            self.select("filter","waves5")
            assert self.page.locator(".result").count()==1 and "Last defense" in self.get("results").inner_text()
            self.click("close")
            self.click("defense")
            assert self.get("drawerTitle").inner_text()=="Final defense"
            assert self.page.locator(".wave-list b").all_inner_texts()==(
                ["9","10","11","12","12"] if side else ["8","9","10","11","12"])
            assert "2.35 s" in self.get("watchBrief").inner_text()
            assert "Brambleheart" in self.get("watchBrief").inner_text() and "Last Compass" in self.get("watchBrief").inner_text()
            self.fit("last defense")
            assert self.get("drawer").evaluate("d=>d.scrollHeight<=d.clientHeight+1"),"wide final defense needs scrolling"
            if side:
                self.snap("FinalKilns")
            self.click("close")
            self.click("won")
            assert "Original defense" in self.get("defense").text_content()
            self.click("defense")
            assert "marked secure" in self.get("watchBrief").inner_text()
            self.click("close")
            self.click("unwon")
            assert self.get("won").is_visible()
        print("Defense PASS / opening, region 10000, two last defenses, both guardian families, cooling valve and victory undo")

    def lessons(self):
        self.page.set_viewport_size({"width":1280,"height":720})
        for lesson,title in [("atlas","Switch atlas"),("watch","Dock defense"),("breakwater","Dockcraft")]:
            for side in ("","reach=cinder&"):
                link="C3-C3?"+side+"lesson="+lesson
                self.go(link)
                assert self.get("drawerTitle").inner_text()==title and self.cast()==link
                if lesson=="breakwater":
                    assert self.get("school1").get_attribute("aria-pressed")=="true"
                if lesson=="watch":
                    assert self.get("valve").count()==int(bool(side))
                self.fit("direct "+lesson)
                self.key("Escape")
                self.click("share")
                assert self.get("code").input_value()==("#C3-C3?reach=cinder" if side else "#C3-C3")
                self.click("fullCode")
                assert "lesson" not in self.get("code").input_value()
                self.click("close")
        self.page.set_viewport_size({"width":390,"height":844})
        for i,title in enumerate(["Pick a second wall","Cross the gap","Check the landing"]):
            self.go("C3-C3?lesson=roll"+str(i+1))
            assert self.get("rollTitle").inner_text()==title
            assert self.page.locator("#rollDiagram circle").count()==1
            assert self.get("roll"+str(i)).get_attribute("aria-pressed")=="true"
            self.fit("roll phase "+str(i+1))
            if i==1:
                self.snap("CoverRollMobile")
            self.key("ArrowRight")
            assert self.get("roll"+str((i+1)%3)).get_attribute("aria-pressed")=="true"
            self.frame(on=True)
            self.pad(4)
            assert self.get("rollTitle").inner_text()==title
            self.frame(on=False)
            self.get("rollSchool").tap()
            assert self.get("school0").get_attribute("aria-pressed")=="true"
            self.key("Escape")
        self.get("defense").tap()
        self.get("watchRoll").tap()
        self.get("roll2").tap()
        assert self.get("rollTitle").inner_text()=="Check the landing"
        self.key("Escape")
        self.go("C3-A3?reach=cinder&jobs=A31.B32")
        assert "Pilot the courier" in self.get("district").inner_text()
        assert "Cut the grid" in self.get("tileB3").get_attribute("title")
        self.click("match")
        assert self.get("sighting0").input_value()=="2" and self.get("sighting1").input_value()=="7"
        self.click("clearJobs")
        assert self.cast()=="C3-A3?reach=cinder"
        print("Gallery lessons PASS / both atlas entries, Dockcraft, defense, three roll phases and captured order clues")

    def layout(self):
        widths=[320,360,375,390,430,480,570,571,610,680,768,900,940,941,960,1024,1152,1171,1280,1331,1366,1440,1600,1920]
        self.go("A1-J5?region=7&via=2&jobs=A10.A21&secured=C3.C4&stamps=0000300000&wm=25.0.24")
        for w in widths:
            h=640 if w<380 else 844 if w<940 else 720 if w<=1280 else 900 if w<1600 else 1080
            self.page.set_viewport_size({"width":w,"height":h})
            self.fit("long voyage")
            if w in {320,390,768,941,1171,1366,1920}:
                self.key("p")
                assert self.get("postSession").is_visible()
                self.fit("postal practice")
                self.click("close")
                if w==390:
                    self.click("inspect")
                    self.click("return")
                self.click("lineTab")
                self.fit("line")
                self.click("markTab")
                self.fit("waymark")
                self.click("routeTab")
                self.click("find")
                self.fit("find")
                self.click("close")
                self.click("controls")
                self.click("gameKeys")
                self.fit("controls")
                self.click("close")
                self.click("share")
                self.fit("share")
                self.click("close")
                self.click("match")
                self.fit("match")
                self.click("close")
        self.page.set_viewport_size({"width":390,"height":844})
        self.go("C3-G3")
        self.snap("Mobile")
        code="C3-G3?reach=cinder"
        self.go(code)
        for w in widths:
            h=640 if w<380 else 844 if w<940 else 720 if w<=1280 else 900 if w<1600 else 1080
            self.page.set_viewport_size({"width":w,"height":h})
            self.fit("Cinder route")
            if w in {320,390,768,941,1171,1366,1920}:
                self.click("reach")
                self.fit("switch atlas")
                if w==390:
                    self.snap("AtlasMobile")
                self.get("atlasSchool").tap()
                self.get("school2").tap()
                self.fit("Arc Lamp")
                if w==390:
                    self.snap("DockcraftMobile")
                    self.key("Escape")
                    self.get("schoolQuick").tap()
                    assert self.get("school0").get_attribute("aria-pressed")=="true"
                self.key("Escape")
                self.click("defense")
                self.fit("Cinder defense")
                if w==390:
                    self.snap("WatchMobile")
                self.click("close")
                self.key("p")
                self.fit("Kilnwater rehearsal")
                assert "reactors" in self.get("postBrief").inner_text()
                assert self.page.locator('.post-view use[href="#post-reactor"]').count()==1
                layout=self.page.evaluate(SHORT_POST)
                assert not layout["failures"] and self.cast()==code,(w,layout)
                self.click("share")
                self.fit("Cinder route codes")
                self.click("close")
        self.go("C3-F1?reach=cinder&via=1&secured=E1.F1")
        for width in (320,360,390,571,641,941,962,1024,1171,1331):
            self.page.set_viewport_size({"width":width,"height":720})
            self.fit("paired ferry markers")
            assert self.page.locator(".signs.paired").count()>=2
        self.go(code)
        for width,height in [(540,320),(568,320),(600,330),(640,360),(812,375),(844,390),(1024,576)]:
            self.page.set_viewport_size({"width":width,"height":height})
            self.key("h")
            self.fit("short Dockcraft")
            self.key("PageDown")
            assert self.get("drawer").evaluate("d=>d.scrollTop>0")
            self.key("PageUp")
            assert self.get("drawer").evaluate("d=>d.scrollTop===0")
            self.key("Escape")
            self.key("p")
            layout=self.page.evaluate(SHORT_POST)
            assert not layout["failures"] and self.cast()==code,(width,height,layout)
        print("Cinder practice PASS / full freight handoffs on 14 devices, no Lantern Coast distance claims")
        self.page.set_viewport_size({"width":1280,"height":720})
        self.go("A1-J5")
        self.page.emulate_media(forced_colors="active",reduced_motion="reduce")
        self.fit("forced contrast")
        self.key("p")
        self.fit("forced contrast practice")
        self.key("Escape")
        self.page.emulate_media(forced_colors="none",reduced_motion="reduce")
        self.click("region")
        self.click("reset")
        self.click("approve")
        assert self.cast()=="C3-G3"
        print(f"Layout PASS / {len(widths)} widths {min(widths)}–{max(widths)} px / {self.geometries} layout and chart checks")


def browser_check(frames=False):
    from playwright.sync_api import sync_playwright
    choices=[Path(os.environ.get("BROWSER_BIN","")),
        Path(os.environ.get("PROGRAMFILES",""))/"Google/Chrome/Application/chrome.exe",
        Path(os.environ.get("ProgramFiles(x86)",""))/"Microsoft/Edge/Application/msedge.exe"]
    app=next((str(p) for p in choices if p.is_file()),None)
    with sync_playwright() as pw:
        browser=pw.chromium.launch(executable_path=app,headless=True,
            args=["--disable-gpu","--no-first-run","--disable-background-networking"])
        context=browser.new_context(viewport={"width":1366,"height":768},reduced_motion="reduce",offline=True,
                                    has_touch=True,service_workers="block")
        context.add_init_script(PAD)
        page=context.new_page()
        page.set_default_timeout(3500)
        errors=[]
        page.on("pageerror",lambda e:errors.append(str(e)))
        page.on("console",lambda m:errors.append(m.text[:250]) if m.type=="error" else None)
        page.on("request",lambda r:errors.append("unexpected request") if r.url.split("#")[0]!=OUTPUT.resolve().as_uri() else None)
        try:
            bench=Workbench(page,frames)
            bench.go("")
            summary=page.evaluate((HERE/"CheckShoreChart.js").read_text(encoding="utf8"))
            assert summary["known"]==3200 and summary["rejected"]>=50 and summary["checks"]>1800000,summary
            assert summary["assignments"]==500000 and summary["plans"]==204,summary
            assert summary["native"]==5000 and summary["custom"]==12500 and summary["saved"]>18000,summary
            print("Browser rules PASS",json.dumps(summary,sort_keys=True),flush=True)
            bench.use_routes()
            bench.jobs()
            bench.delivery()
            bench.sharing()
            bench.atlases()
            bench.gamepad()
            bench.rehearsal()
            bench.defenses()
            bench.lessons()
            bench.layout()
            if frames:
                print("Frames /",", ".join(bench.receipts))
            assert not errors,errors[:5]
            print("Offline browser PASS / no external requests or page errors")
        finally:
            context.close()
            browser.close()


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser",action="store_true")
    parser.add_argument("--frames",action="store_true")
    temp=parser.add_mutually_exclusive_group()
    temp.add_argument("--scratch",action="store_true",help="Rehearse using the previously exported atlas, skip native compilation")
    temp.add_argument("--preview",action="store_true",help="Rehearse from current native rules without changing Previews")
    opts=parser.parse_args()
    structure(opts.scratch,opts.preview)
    if opts.browser or opts.frames:
        browser_check(opts.frames)
