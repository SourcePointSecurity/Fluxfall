"""Build the offline Skystep lessons beside their two UE films and posters.

    python -B Rounds/SkyGuide.py [--output Previews/Skystep.html]

The generator is standard-library only. All four media paths are relative to
the HTML, so the same page works in the Windows handbook and source previews.
"""
import argparse
from html import escape
from math import isfinite
from pathlib import Path
import re


# Start times in seconds from the first encoded frame, one per chapter.
# UE landed on frames 70, 105, 144, 182 and 230 in the field.
# In practice the first landing is frame 42, with direct hits at 69 and 89.
# Begin just before the transitions so viewers see how to make each move.
FIELD_CUES = (0.0, 2.3, 5.8)
RANGE_CUES = (0.0, 1.4, 3.0)

DEFAULT = Path(__file__).resolve().parents[1] / "Previews/Skystep.html"
CONTROLS = {
    "jump": ("A", "Space"), "steer": ("Left stick", "WASD"),
    "map": ("D-pad right", "M"), "pin": ("R3", "N"), "clear": ("L3", "T"),
    "range": ("X", "T"), "start": ("A", "Enter"),
    "aim": ("LT", "Right mouse"), "fire": ("RT", "Left mouse"),
}

LESSONS = (
    dict(id="field", name="Field run", title="Take the high route",
         movie="SkystepRun121.mp4", poster="SkystepApproach121.png",
         cues=FIELD_CUES, steps=(
             ("Launch from the low arrow", "Take a short run and tap {jump}. Aim for the middle of the first platform."),
             ("Follow the bend", "Steer with {steer}. Release {jump} after each leap and tap again once you land. If you miss, start at the bottom."),
             ("Jump the rail", "The fourth landing earns the prize here. One more jump over the low rail puts you on the raised walkway."),
         ), notes=(
             ("Find a climb", "Open the map with {map} and press {pin} to cycle through rewards. Follow the dashed path to the first arrow. DECK marks a route to a walkway. Use {clear} to clear the pin."),
             ("Earn five extra Alloy", "Climb two to four platforms in order to collect 12 Alloy, a weapon case or a spell tome. Beat the timer that starts on your first landing for the bonus."),
         )),
    dict(id="range", name="Practice Range", title="Shoot from three steps",
         movie="SkyRange121.mp4", poster="SkyRangeLaunch121.png",
         cues=RANGE_CUES, steps=(
             ("Plant both feet", "Move forward and tap {jump}. Wait for “Shoot the plate from here” before you fire."),
             ("Hit the plate", "Turn to the target. Hold {aim} to aim and tap {fire} to shoot. The second shot from this step adds damage, but only the first lights a bar."),
             ("Light all three bars", "Release {aim} and jump to the next arrow. Land a direct gun hit from each platform in order. The first attack starts the ten-second clock."),
         ), notes=(
             ("Set up the drill", "Press {range} at home for Practice Range. Choose Single at 14 m and press {start} to start fresh. Face the target, then back up to your left to find the lowest arrow."),
             ("Read the two scores", "Look for three gold bars under SKYSTEP. The range counts every hit. Skystep checks where you fired each direct shot. Splash damage won’t advance it. To retry, release {aim}, open the desk with {map} and press {start}."),
         )),
)

# A small double chevron links the chapter rail to the arrows on the treads.
ICONS = {
    "field": '<path d="m4 13 8-5 8 5M4 20l8-5 8 5"/>',
    "range": '<circle cx="12" cy="12" r="7.6"/><path d="M12 1v6m0 10v6M1 12h6m10 0h6"/><circle cx="12" cy="12" r="1"/>',
    "pad": '<path d="M6 6h12c2 0 3 3 4 9s-2 5-5 1H7c-3 4-6 5-5-1s2-9 4-9Z"/><path d="M6 11h4M8 9v4m7-1h.3m2.4-2h.3"/>',
    "keys": '<rect x="1.5" y="5" width="21" height="14" rx="2"/><path d="M5 9h.1M8.5 9h.1M12 9h.1M15.5 9h.1M19 9h.1M5 12h.1M8.5 12h.1M12 12h.1M15.5 12h.1M19 12h.1M8 15h8"/>',
    "replay": '<path d="M3 11a9 9 0 1 1 2 7M3 4v7h7"/>',
    "pin": '<path d="M19 10c0 5-7 12-7 12S5 15 5 10a7 7 0 0 1 14 0Z"/><circle cx="12" cy="10" r="2.5"/>',
    "time": '<circle cx="12" cy="14" r="8"/><path d="M9 2h6m-3 0v4m0 4v4l3 2M18 8l2-2"/>',
}


def icon(name):
    return (f'<svg class="icon" aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" '
            f'stroke-width="2" stroke-linecap="round" stroke-linejoin="round">{ICONS[name]}</svg>')


def text_with_keys(text):
    def binding(match):
        pad, keys = CONTROLS[match[1]]
        return (f'<kbd class="pad">{escape(pad)}</kbd><span class="both"> / </span>'
                f'<kbd class="keys">{escape(keys)}</kbd>')
    return re.sub(r"\{([a-z]+)\}", binding, escape(text))


def lesson(spec):
    tag = spec["id"]
    cues = spec["cues"]
    if (len(spec["steps"]) != len(cues) or not cues or cues[0] != 0 or
            any(not isfinite(t) or t <= prev for prev, t in zip(cues, cues[1:]))):
        raise ValueError(f"{tag} needs one increasing cue per step, starting at zero")
    steps = []
    for i, ((title, detail), at) in enumerate(zip(spec["steps"], cues), 1):
        minute, tenths = divmod(round(at*10), 600)
        steps.append(f'''<li><button class="step" data-time="{at:g}" aria-controls="movie-{tag}" aria-keyshortcuts="{i}">
          <span class="number">{i}</span>
          <span class="wording"><span class="line"><strong>{escape(title)}</strong>
          <span class="stamp">{minute}:{tenths/10:04.1f}</span></span>
          <span class="explain">{text_with_keys(detail)}</span></span></button></li>''')
    symbols = ("pin", "time") if tag == "field" else ("range", "replay")
    notes = "".join(f'<div><h3>{icon(symbol)}{escape(title)}</h3><p>{text_with_keys(detail)}</p></div>'
                    for symbol, (title, detail) in zip(symbols, spec["notes"]))
    return f'''<section id="{tag}" aria-labelledby="{tag}-title">
      <div class="stage">
        <div class="player">
          <video id="movie-{tag}" aria-label="{escape(spec["title"])}" aria-describedby="{tag}-steps"
            controls playsinline preload="none" muted poster="{spec["poster"]}" src="{spec["movie"]}"></video>
          <div class="tools js">
            <button class="replay" aria-controls="movie-{tag}">{icon("replay")}Replay</button>
            <span class="shortcut">Press <b>1</b> <b>2</b> <b>3</b> to play a step</span>
            <label>Speed <select aria-label="Playback speed">
              <option value="0.5">0.5×</option><option value="0.75">0.75×</option>
              <option value="1" selected>1×</option><option value="1.5">1.5×</option>
            </select></label>
          </div>
          <p role="status" hidden></p>
        </div>
        <div class="chapters">
          <h2 id="{tag}-title">{escape(spec["title"])}</h2>
          <ol id="{tag}-steps">{"".join(steps)}</ol>
        </div>
      </div>
      <div class="notes">{notes}</div>
    </section>'''


def render():
    tabs = "".join(f'<button id="tab-{s["id"]}" aria-controls="{s["id"]}" role="tab">'
                   f'{icon(s["id"])}{s["name"]}</button>' for s in LESSONS)
    return (PAGE.replace("@PAD@", icon("pad")).replace("@KEYS@", icon("keys"))
            .replace("@TABS@", tabs).replace("@LESSONS@", "\n".join(map(lesson, LESSONS))))


PAGE = r'''<!doctype html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>Skystep · Jump lessons | Fluxfall Highwater</title>
<style>
*{box-sizing:border-box}
:root{--aqua:#64f1df;--sun:#ffbe67;--fg:#f0f6fb;--soft:#bed1df;--hint:#97b6c9;--line:#284050;--night:#08121c}
body{margin:0;background:radial-gradient(ellipse at 28% 0,#102837,transparent 64%),var(--night);
 color:var(--fg);font:16px/1.52 "Segoe UI",system-ui,sans-serif;min-height:100vh}
[hidden],.js,.enhanced .both,[data-device="pad"] .keys,[data-device="keys"] .pad{display:none!important}
.enhanced .js:not([hidden]){display:flex!important}
header{background:#0c1c29;border-bottom:1px solid var(--line)}
header>div,main{width:min(1270px,93%);margin:auto}
header>div,.brand,.device,.mast,.modes,.tools,.tools label,.line,h3,button{display:flex;align-items:center}
header>div{min-height:73px;justify-content:space-between;gap:16px}
.brand{gap:12px;font-weight:900;font-size:23px;letter-spacing:.055em}
.brand small,.kicker,.device>span{font-size:12px;letter-spacing:.15em;font-weight:700;text-transform:uppercase}
.brand small{color:var(--hint);border-left:1px solid #395466;padding-left:18px;margin-left:5px}
.brand svg{width:35px;height:42px}
.icon{width:21px;height:21px;flex-shrink:0}
button,select{font:inherit;color:inherit;background:none;border:0;cursor:pointer}
button{gap:9px;justify-content:center;font-size:15px;font-weight:650;min-height:44px;padding:8px 14px}
button:hover,select:hover{color:white;background:#1a3546}
:is(button,select,video):focus-visible{outline:3px solid white;outline-offset:3px;position:relative;z-index:2}
.device{color:var(--hint);gap:3px}
.device>span{margin-right:13px;font-size:11px}
.device button{font-size:14px;border-bottom:2px solid transparent}
.device button[aria-pressed="true"]{color:var(--aqua);border-color:currentColor}
.mast{padding:29px 0 28px;gap:32px}
.kicker{color:var(--sun);letter-spacing:.18em;margin-bottom:3px}
h1,h2,h3,p,ol{margin:0}
h1{font-size:clamp(46px,4.65vw,68px);font-weight:800;line-height:1.03;letter-spacing:-.055em}
.skyline{width:clamp(150px,19vw,245px);color:#427088;align-self:flex-end;margin-bottom:2px}
.modes{margin-left:auto;gap:5px;background:#0c1c29;border:1px solid var(--line);padding:5px}
.modes button{color:var(--soft);padding:10px clamp(14px,2vw,26px);font-size:16px}
.modes [aria-selected="true"]{background:var(--accent);color:#081a22;font-weight:750}
#tab-field,#field{--accent:var(--sun);--wash:#29291f}
#tab-range,#range{--accent:var(--aqua);--wash:#0c3539}
.stage{display:grid;grid-template-columns:minmax(0,2fr) minmax(375px,1fr);border-top:3px solid var(--accent);background:#0e2130}
.player{align-self:start;min-width:0}
video{background:#050c14;display:block;width:100%;aspect-ratio:16/9;object-fit:contain}
.tools{padding:10px 16px;gap:18px;background:#0c1c29;border-bottom:1px solid #172e40;flex-wrap:wrap}
.tools button{background:#163141;color:var(--aqua);padding:7px 14px}
.tools button:hover{background:#214658;color:white}
.tools button svg{width:18px}
.tools label{gap:10px;color:var(--soft);font-size:14px;font-weight:600;margin-left:auto}
select{font-size:15px;font-weight:600;background:#163141;color:white;padding:7px 12px;min-height:44px;border:1px solid #365366;border-radius:0}
.shortcut{font-size:13px;color:var(--hint)}
.shortcut b{display:inline-block;font:650 12px/19px "Segoe UI",sans-serif;border:1px solid #496375;min-width:20px;text-align:center;color:var(--soft);border-radius:3px}
[role="status"]{color:var(--sun);font-weight:600;font-size:14px;padding:12px 18px}
.chapters{display:flex;flex-direction:column;min-width:0;border-left:1px solid var(--line)}
h2{font-size:clamp(23px,1.95vw,28px);letter-spacing:-.035em;line-height:1.13;padding:22px 24px}
ol{list-style:none;padding:0;display:flex;flex-direction:column;flex:1}
li{display:flex;flex:1;border-top:1px solid var(--line)}
.step{width:100%;text-align:left;padding:16px 19px 16px 17px;gap:13px;border-left:4px solid transparent;font-weight:400;justify-content:flex-start}
.wording{display:block;flex-grow:1;min-width:0}
.line{justify-content:space-between;gap:8px;margin-bottom:6px}
.line strong{font-size:17px;font-weight:700;line-height:1.18;letter-spacing:-.018em}
.stamp{font:600 13px/1.45 "Consolas",monospace;color:var(--hint);font-variant-numeric:tabular-nums;white-space:nowrap}
.number{display:grid;place-items:center;flex:0 0 30px;height:30px;border:1px solid #456377;color:var(--soft);border-radius:50%;font-size:15px;font-weight:700}
.step[aria-current]{border-color:var(--accent);background:linear-gradient(90deg,var(--wash),#102432)}
.step[aria-current] .number,.step:hover .number{background:var(--accent);color:#08121c;border-color:var(--accent)}
.step[aria-current] .stamp,.step:hover .stamp{color:var(--accent)}
.explain{display:block;color:var(--soft);line-height:1.47}
kbd{display:inline-block;vertical-align:1px;font:700 .86em/1.32 "Segoe UI",system-ui,sans-serif;letter-spacing:.015em;
 padding:1px 5px;border:1px solid #407474;border-radius:4px;color:#8bf9e8;background:#103335;white-space:nowrap}
.notes{display:grid;grid-template-columns:1fr 1fr;gap:6%;margin:29px 0 42px}
h3{font-size:19px;gap:10px;margin-bottom:7px;letter-spacing:-.01em}
h3 .icon{width:20px;color:var(--accent)}
.notes p{max-width:65ch;color:var(--soft)}
@media(max-width:1120px){
 .mast{padding:23px 0}.stage{grid-template-columns:minmax(0,1.72fr) minmax(358px,1fr)}
 .step{padding:12px 14px 12px 11px;gap:10px}.line strong{font-size:16px}.explain{font-size:14px}
 h2{padding:17px}.number{flex-basis:26px;height:26px;font-size:14px}
 .tools{gap:12px}.shortcut{font-size:12px}.tools label{gap:6px}
}
@media(max-width:935px){
 .skyline,.device>span{display:none}.stage{display:block}.chapters{border:0}h2{padding:20px 21px}
 ol{flex-direction:row}li{align-items:stretch}.step{align-items:flex-start;padding:15px 14px;flex-direction:column;justify-content:start;gap:9px}
 .line{align-items:start}.wording{width:100%}li+li{border-left:1px solid var(--line)}.stamp{font-size:12px}
 .notes{gap:4%;font-size:15px}.modes button{font-size:15px}
}
@media(max-width:735px){
 header>div{min-height:65px}.brand small{display:none}.brand{font-size:20px;gap:9px}.brand svg{width:30px}
 .mast{gap:18px}.modes button{padding:9px 13px}.step{flex-direction:row;align-items:center;padding:16px;gap:14px}
 .number{flex-basis:30px;height:30px}.explain{font-size:15px}.line{margin-bottom:4px}
 ol{flex-direction:column}li+li{border-left:0}.notes{display:block}.notes>div+div{margin-top:22px}
}
@media(max-width:595px){
 header>div,main{width:93%}.device button{gap:6px;padding:7px 8px;font-size:13px}
 .device .icon{display:none}.brand{font-size:18px}.brand svg{width:26px}
 .mast{flex-wrap:wrap;gap:15px;justify-content:space-between;padding:19px 0 16px}
 h1{font-size:42px}.kicker{font-size:10px}.skyline{display:block;width:36%}
 .modes{width:100%;padding:3px}.modes button{flex:1 0 auto;padding:8px;font-size:14px;gap:6px}
 .tools{padding:8px 10px}.shortcut{display:none}.tools button{padding:7px 11px}.tools label{font-size:13px}
 h2{font-size:23px;padding:18px 16px}.notes{margin:23px 0 30px}
}
@media(max-width:385px){
 .brand{font-size:15px;gap:6px}.brand svg{width:22px}.device button{font-size:12px;padding:6px}
 header>div{gap:6px}.step{padding:14px 11px;gap:10px}.line strong{font-size:15px}.stamp{font-size:11px}.explain{font-size:14px}
 .modes button{font-size:13px}.modes svg{width:18px}select{padding:6px}
}
</style>
</head>
<body>
<header><div>
 <div class="brand"><svg viewBox="0 0 60 62" aria-hidden="true"><path d="M16 2H59L55 15H26L23 25H49L45 37H19L12 60H0Z" fill="#74f5e6"/><path d="M4 47H32L28 60H0Z" fill="#ffba65"/></svg>FLUXFALL<small>Highwater &nbsp; 1.2.1</small></div>
 <div role="group" aria-label="Show in-game controls" class="device js"><span>Controls</span>
  <button aria-pressed="true" data-mode="pad">@PAD@Controller</button>
  <button aria-pressed="false" data-mode="keys">@KEYS@Keyboard</button>
 </div>
</div></header>
<main>
 <div class="mast">
  <div><p class="kicker">Jump lessons</p><h1>Skystep</h1></div>
  <svg viewBox="0 0 254 80" class="skyline" aria-hidden="true" fill="none" stroke="currentColor">
   <path d="M2 70h55v-8h44v8h19V48h45v22h17V34h45v36h24" stroke-width="1.5"/>
   <path d="M7 67q29-49 66-10 29-54 66-14 29-54 66-14" stroke="#64f1df" stroke-width="2" stroke-dasharray="4 5"/>
   <path d="M57 62h44m19-14h45m17-14h45" stroke="#64f1df" stroke-width="3"/>
   <path d="M195 23l10-5 10 5m-20-8 10-5 10 5" stroke="#ffbe67" stroke-width="3"/>
  </svg>
  <div class="modes js" role="tablist" aria-label="Jump lesson">@TABS@</div>
 </div>
 @LESSONS@
</main>
<script>
"use strict";
const tabs = [...document.querySelectorAll('[role="tab"]')];
const modes = [...document.querySelectorAll('[data-mode]')];
const lessons = tabs.map(tab => {
  const panel = document.getElementById(tab.getAttribute("aria-controls"));
  const video = panel.querySelector("video");
  const status = panel.querySelector('[role="status"]');
  const cues = [...panel.querySelectorAll(".step")];
  const speed = panel.querySelector("select");
  let pending = null;
  panel.setAttribute("role", "tabpanel");

  function mark() {
    const current = cues.filter(b => Number(b.dataset.time) <= video.currentTime + .001).pop();
    for (const button of cues) {
      if (button === current) button.setAttribute("aria-current", "step");
      else button.removeAttribute("aria-current");
    }
  }
  function warn() {
    status.textContent = video.error
      ? "Check that " + video.getAttribute("src") + " is beside this page and that your browser can play MP4 video."
      : "Press Play on the video to continue.";
    status.hidden = false;
  }
  function seek() {
    if (pending === null || !Number.isFinite(video.duration)) return;
    video.currentTime = Math.min(pending, Math.max(0, video.duration - .05));
    pending = null;
    mark();
  }
  function play(at) {
    // On a phone the third step can be a full screen below the movie.
    // Bring the picture back into view without changing keyboard focus.
    const box = video.getBoundingClientRect();
    if (box.height <= innerHeight && (box.top < 0 || box.bottom > innerHeight))
      video.scrollIntoView({block:"nearest",inline:"nearest"});
    pending = at;
    if (video.error) video.load();
    if (video.readyState >= 1) seek();
    video.play().catch(e => { if (e.name !== "AbortError") warn(); });
  }
  for (const button of cues) button.addEventListener("click", () => play(Number(button.dataset.time)));
  panel.querySelector(".replay").addEventListener("click", () => play(0));
  speed.addEventListener("change", () => {
    video.defaultPlaybackRate = video.playbackRate = Number(speed.value);
  });
  video.addEventListener("ratechange", () => {
    const rate = String(video.playbackRate);
    if (![...speed.options].some(o => o.value === rate)) speed.add(new Option(rate+"×", rate));
    speed.value = rate;
  });
  video.addEventListener("loadedmetadata", seek);
  video.addEventListener("error", warn);
  video.addEventListener("playing", () => { status.hidden = true; });
  for (const event of ["timeupdate", "seeking", "ended"]) video.addEventListener(event, mark);
  mark();
  return {tab, panel, video, cues};
});

function choose(index) {
  lessons.forEach(({tab, panel, video}, i) => {
    const current = i === index;
    if (!current && !video.paused) video.pause();
    panel.hidden = !current;
    tab.tabIndex = current ? 0 : -1;
    tab.setAttribute("aria-selected", String(current));
  });
}
tabs.forEach((tab, i) => {
  tab.addEventListener("click", () => choose(i));
  tab.addEventListener("keydown", e => {
    const destination = {ArrowLeft: (i+tabs.length-1)%tabs.length, ArrowRight: (i+1)%tabs.length,
                         Home: 0, End: tabs.length-1}[e.key];
    if (destination === undefined) return;
    e.preventDefault();
    choose(destination);
    tabs[destination].focus();
  });
});
function device(mode) {
  document.body.dataset.device = mode;
  modes.forEach(b => b.setAttribute("aria-pressed", String(b.dataset.mode === mode)));
}
modes.forEach(b => b.addEventListener("click", () => device(b.dataset.mode)));
document.addEventListener("keydown", e => {
  if (e.defaultPrevented || e.altKey || e.ctrlKey || e.metaKey || e.shiftKey || e.repeat ||
      !/^[1-3]$/.test(e.key) ||
      (e.target instanceof Element && e.target.matches("select, input, textarea, [contenteditable]"))) return;
  e.preventDefault();
  lessons.find(l => !l.panel.hidden).cues[Number(e.key)-1].click();
});
choose(0);
device("pad");
document.body.classList.add("enhanced");
</script>
</body></html>
'''


def build(path=DEFAULT):
    path = Path(path)
    html = render()
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(html, encoding="utf-8", newline="\n")
    return path


def main():
    parser = argparse.ArgumentParser(description="Build the standalone Skystep jump lessons.")
    parser.add_argument("--output", type=Path, default=DEFAULT, help="HTML destination (default Previews/Skystep.html)")
    path = build(parser.parse_args().output)
    print(f"Skystep lessons written to {path}")


if __name__ == "__main__":
    main()
