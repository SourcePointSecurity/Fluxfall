"""Embed the playable class index in both offline changelog layouts.

Each entry links to the same class and path, video and timecode as the planner.
Only the chosen video is loaded, even on machines without a network connection.
"""
import json, re
from html import escape
from pathlib import Path


def data(root):
    preview = root/'Previews'
    source = (preview/'Classes.html').read_text(encoding='utf-8-sig')
    raw, _ = json.JSONDecoder().raw_decode(source.split('<script>const data=',1)[1])
    roster,studio=raw['roles'],raw['studio']
    module=re.search(r"const payload='([A-Za-z0-9+/=]+)'",source)
    if not module or len(module[1])<65536 or studio['original']!=23:
        raise ValueError('Missing 3D preview renderer')
    cinema=(root/'Art'/'ClassesRehearsal.js').read_text(encoding='utf-8-sig').split('// Mirror the small portion',1)[0]
    if cinema.count('%%WASM%%')!=1 or 'return {load,view}' not in cinema:
        raise ValueError('Recheck the class preview API')
    stage=Path(__file__).with_name('NoteStage.js').read_text(encoding='utf8')
    stage=stage.replace('%%CLASSES%%',str(len(roster))).replace('%%STUDIO%%',json.dumps(studio)).replace('%%RENDERER%%',cinema.replace('%%WASM%%',module[1]))
    body = (preview/'ClassesMedia/cues.js').read_text(encoding='utf-8-sig')
    cues = json.loads(body.partition('=')[2].strip().removesuffix(';'))
    if len(roster) not in (96,120) or len({c['name'] for c in roster}) != len(roster):
        raise ValueError('Incomplete or repeated classes in preview selector')
    for index, role in enumerate(roster):
        if len(role['lanes']) != 3:
            raise ValueError('Expected three actions for '+role['name'])
    return roster,cues,studio,stage


def player(page, root, prefix):
    if prefix not in ('Previews/', 'Handbook/', ''):
        raise ValueError('Unknown layout')
    files = set()
    choices = []
    options = []
    roster,cues,studio,stage=data(root)
    for index, role in enumerate(roster):
        who = escape(role['name'])
        options.append(f'<option value="{index}">{who}</option>')
        choices.append(f'<div class="choices role-set" role="group" aria-label="{who} actions" '
                       f'data-slot="{index}" hidden>')
        buttons = [(f'power{index:02d}', 'Signature', role['power'], role['summary'], role['wait'])]
        for j, entry in enumerate(role['lanes']):
            ability = entry['cast']
            if ability['id'] != 3*index+j:
                raise ValueError('Unexpected action order for '+who)
            buttons.append((f"path{ability['id']:02d}", entry['name'], ability['name'],
                            ability['guide'], ability['cd']))
        for k, (key, name, action, idea, secs) in enumerate(buttons):
            film = 'ClassesMedia/'+key+'.mp4'
            live=index>=studio['original']
            if key in files or (not live and not (root/'Previews'/film).is_file()):
                raise ValueError('Missing or duplicate effect '+key)
            cue=(studio['cue']+.1)/studio['hz'] if live else cues[key]
            if not 0<cue<60:raise ValueError('Invalid clip cue '+key)
            url='rehearsal:'+key if live else prefix+film
            marker='data-stage ' if live else ''
            files.add(key)
            chord = ('LT + Y','Y + LB','Y + X','Y + RB')[k]
            number = k+3
            text = escape(f'{chord} / {number}. {idea} Base cooldown {secs:g}s.')
            label = escape(role['name']+' / '+action)
            choices.append(f'<button type="button" data-reel="{key}" {marker}data-at="{cue:.5f}" '
                           f'data-file="{url}" data-label="{label}" data-detail="{text}" '
                           f'aria-pressed="false" aria-keyshortcuts="{number}">'
                           f'<span>{number}</span>{escape(name)}</button>')
        choices.append('</div>')
    if len(files)!=4*len(roster):
        raise ValueError('Incomplete ability preview index')
    menu = '''<div class="cast-menu">
<label for="watchClass">Watch a class</label>
<button type="button" id="castPrev" aria-label="Previous class">‹</button>
<select id="watchClass" aria-label="Watch a class"><option value="">Featured clips</option>'''+''.join(options)+'''</select>
<button type="button" id="castNext" aria-label="Next class">›</button>
</div>
<div id="classPad" hidden>← → Class &nbsp; ↑ ↓ Clip &nbsp; LT + Y Signature &nbsp; Y + LB / X / RB Paths &nbsp; RB Effect</div>
'''+'\n'.join(choices)+'\n'
    anchor = '<div class="choices"'
    if page.count(anchor)!=1 or page.count('</body>')!=1:
        raise ValueError('Expected one video selector')
    css = Path(__file__).with_name('NotePlayer.css').read_text(encoding='utf-8')
    js = Path(__file__).with_name('NotePlayer.js').read_text(encoding='utf-8')
    screen="""<div id="replayStage" hidden>
<canvas width="640" height="360" aria-label="3D rehearsal"></canvas>
<p role="status" hidden>Preview unavailable. Use the class planner to view the action details.</p>
<div><button type="button">Play</button>
<label>3D preview<input type="range" min="0" step="1" value="0" aria-label="Scrub preview"></label>
<output aria-label="Preview frame"></output></div></div>"""
    page=page.replace('</video>', '</video>'+screen,1)
    js=stage+'\n'+js
    return page.replace(anchor, menu+'<div id="featured" class="choices"',1).replace(
        '</style>', '\n'+css+'\n</style>',1).replace('</body>', '\n<script>\n'+js+'\n</script></body>',1)

