"""Exercise Checkpoint.html with synthetic bytes only. Never starts the game.

python -B Rounds/CheckCheckpoint.py [path/to/Checkpoint.html] [--screens Saved/...]

Run from the source tree with Playwright installed. The only browser document
allowed is the selected local HTML file. A private disposable directory holds
browser scratch data, a mock folder, and test downloads. No ZIP is extracted.
"""
import argparse
import io
import os
import re
import struct
import tempfile
import zipfile
import zlib
from pathlib import Path

from playwright.sync_api import TimeoutError as PlaywrightTimeoutError, sync_playwright


ROOT = Path(__file__).resolve().parents[1]
SAVED = ROOT / 'Saved'
LAB = SAVED / 'Release14' / 'CheckpointTest'
LIMIT = 16 * 1024 * 1024
MODES = ('Campaign', 'PvE Expedition', 'Endless Swarm', 'Lifeline', 'Outlands')
PREFIXES = ('Flux', 'Flux_Expedition', 'Flux_Swarm', 'Flux_Lifeline', 'Flux_Outlands')
SLOTS = tuple(f'{m}-{s}' for m in range(len(MODES)) for s in range(1, 11))
WIDTHS = ((1440, 960), (1280, 720), (1051, 768), (1024, 768), (776, 768),
          (768, 900), (591, 780), (390, 844), (320, 568))


def check_naming():
    """Keep the independent test vectors tied to the live save system."""
    source = ROOT / 'Source' / 'Flux'
    rules = (source/'JourneyRules.h').read_text(encoding='utf-8-sig')
    storage = (source/'Continuity.cpp').read_text(encoding='utf-8-sig')
    progress = (source/'Progress.cpp').read_text(encoding='utf-8-sig')
    for i, name in enumerate(('Campaign', 'Expedition', 'Swarm', 'Lifeline', 'Outlands')):
        assert re.search(rf'\b{name}\s*=\s*{i}\b', rules)
    assert re.search(r'\bCount\s*=\s*5\b', rules) and re.search(r'\bProfilesPerMode\s*=\s*10\b', rules)
    local = storage.split('FString NameFor(')[1].split('EFluxRead Read(')[0]
    assert 'Profile!=0' in local and '"%s_%02d_%s"' in local and 'Profile+1' in local
    for prefix in PREFIXES:
        assert f'"{prefix}"' in local
        for side in 'AB':
            assert f'"{prefix}_{side}"' in (progress if prefix == 'Flux' else local)
    assert 'TEXT("Deleted_")' in storage and 'EGuidFormats::Digits' in storage


def envelope(serial, issue='', size=0):
    """Match ContinuityRules.h::Inspect, with an intentionally non-game body."""
    name = b'/Script/Flux.MockSave\0' if issue == 'foreign' else b'/Script/Flux.FluxSave\0'
    branch = 'Test\0'.encode('utf-16le') if issue == 'wide' else b''
    count = 2 if branch else 0
    header = struct.pack('<4sIIIHHHIi', b'????' if issue == 'header' else b'GVAS',
                         3, 522, 1000, 5, 9, 0, 0, -len(branch)//2)
    data = header + branch + struct.pack('<II', 3, count) + bytes(20*count)
    data += struct.pack('<I', len(name)) + name
    data += b'QA fixture only\0\xff\x80' + struct.pack('<I', serial) + bytes(range(32))
    if size:
        data = data.ljust(size-16, b'\0')
    if issue == 'unsealed':
        return data
    crc = zlib.crc32(data) ^ int(issue == 'crc')
    return data + struct.pack('<III4s', len(data)+int(issue == 'length'), crc, 2 if issue == 'future' else 1, b'FLXC')


def game_names(prefixes=PREFIXES):
    # Continuity.cpp::NameFor omits 01 on every first profile.
    for prefix in prefixes:
        for slot in range(1, 11):
            number = '' if slot == 1 else f'_{slot:02}'
            for side in 'AB':
                yield f'{prefix}{number}_{side}.sav'


def upload(name, data):
    return dict(name=name, mimeType='application/octet-stream', buffer=data)


def files(page, items):
    page.locator('#files').set_input_files([upload(name, data) for name, data in items.items()])


def status(page):
    page.wait_for_function("() => document.querySelector('#status').getAttribute('aria-busy') !== 'true'")
    return page.locator('#status').inner_text()


def board(page, counts=None, *, review=(), ignored=0, archived=0, downloadable=None):
    message = status(page)
    counts = counts or {}
    expected = {key: (str(counts.get(key, 0)), key in review) for key in SLOTS}
    rows = page.locator('[data-slot]').evaluate_all("""els => els.map(e =>
        [e.dataset.slot, e.dataset.count, e.hasAttribute('data-review')])""")
    assert len(rows) == len(SLOTS), (len(rows), message)
    actual = {key: (copies, flag) for key, copies, flag in rows}
    assert actual == expected, (message, {k:(v, actual.get(k)) for k,v in expected.items() if actual.get(k) != v})
    for ident, value in (('ignored', ignored), ('archived', archived),
                         ('slots', len(counts)), ('active', sum(counts.values()))):
        assert page.locator('#'+ident).inner_text().strip() == str(value), (ident, value, message)
    allowed = bool(archived or sum(counts.values())) if downloadable is None else downloadable
    assert page.locator('#save').is_enabled() == allowed, ('download availability', message)


def reset(page):
    page.locator('#reset').press('Enter')
    board(page)
    for ident in ('files', 'folder', 'verify'):
        field = page.locator('#'+ident)
        if field.count():
            assert field.evaluate('e => e.files.length') == 0, 'uncleared input '+ident
    if page.locator('#verified').count():
        assert page.locator('#verified').get_attribute('data-state') == 'empty'


def visit(page, key, keyboard=True):
    target = page.locator(f'[data-slot="{key}"]')
    if keyboard:
        target.press('Enter')
    else:
        target.click()
    selected = page.locator('[data-slot][aria-pressed=true]')
    assert selected.count() == 1 and selected.get_attribute('data-slot') == key
    mode, num = map(int, key.split('-'))
    heading = MODES[mode] + f' · Slot {num:02}'
    assert page.locator('#details h3').inner_text() == heading, key
    assert target.get_attribute('aria-label').casefold().startswith(heading.replace(' ·', '').casefold())
    return page.locator('#details .fileline strong').all_text_contents()


def layout(page, screens=None, name=None):
    page.locator('details').evaluate('e => e.open = true')
    for width, height in WIDTHS:
        page.set_viewport_size(dict(width=width, height=height))
        problems = page.evaluate("""async () => {
          await document.fonts.ready;
          await new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r)));
          const errors = [], w = document.documentElement.clientWidth;
          if (document.documentElement.scrollWidth > w + 1) errors.push('horizontal scroll');
          const slots = Array.from(document.querySelectorAll('[data-slot]'));
          const rects = slots.map(e => e.getBoundingClientRect());
          rects.forEach((a,i) => {
            const e = slots[i], id=e.dataset.slot;
            if(a.width<1 || a.height<1 || a.x < -1 || a.right > w+1 ||
               getComputedStyle(e).visibility==='hidden') errors.push('hidden '+id);
            if (e.scrollWidth>e.clientWidth+2) errors.push('overflow '+id);
            if (e.hasAttribute('data-archive')){
              const r=document.createRange(), mark=getComputedStyle(e,'::before');
              r.selectNodeContents(e.firstChild);
              const text=r.getBoundingClientRect();
              const w=parseFloat(mark.width)+2;
              const left=a.right-1-parseFloat(mark.right)-w*(1+Math.SQRT2)/2;
              if(text.right>left)errors.push('archive mark near number '+id);
            }
            for(let j=0;j<i;j++){
              const b=rects[j];
              if(Math.min(a.right,b.right)-Math.max(a.left,b.left)>1 &&
                 Math.min(a.bottom,b.bottom)-Math.max(a.top,b.top)>1)
                errors.push('overlap '+id+' with '+slots[j].dataset.slot);
            }
          });
          return errors;
        }""")
        assert not problems, (width, problems)
        if screens and name and width in (1440, 390):
            output = screens/f'{name}-{width}.png'
            assert output.resolve().parent == screens and not output.is_symlink()
            payload = page.screenshot(full_page=True, animations='disabled')
            with output.open('wb') as f:
                f.write(payload)
                f.flush()
                os.fsync(f.fileno())
    page.set_viewport_size(dict(width=1440, height=960))
    page.locator('details').evaluate('e => e.open = false')


def download(page, expected, scratch):
    with page.expect_download() as wait:
        page.locator('#save').click()
    transfer = wait.value
    assert transfer.suggested_filename.lower().endswith('.zip')
    target = scratch/'result.zip'
    transfer.save_as(target)
    assert transfer.failure() is None
    raw = target.read_bytes()
    with zipfile.ZipFile(io.BytesIO(raw)) as archive:
        paths = {'SaveGames/'+name: data for name, data in expected.items()}
        assert len(archive.infolist()) == len(paths) and set(archive.namelist()) == set(paths)
        for entry in archive.infolist():
            data = paths[entry.filename]
            assert entry.compress_type == zipfile.ZIP_STORED
            assert entry.file_size == entry.compress_size == len(data)
            assert entry.CRC == zlib.crc32(data) and archive.read(entry) == data, entry.filename
    return raw


def verify(page, raw, state, label):
    field = page.locator('#verify')
    assert field.is_enabled(), 'verification unavailable during '+label
    field.set_input_files(upload(label+'.zip', raw))
    result = page.locator('#verified')
    try:
        page.wait_for_function("s => document.querySelector('#verified').dataset.state === s",
                               arg=state, timeout=4000)
    except PlaywrightTimeoutError as exc:
        raise AssertionError((label, state, result.get_attribute('data-state'), result.inner_text())) from exc
    assert result.inner_text().strip(), label


def mutations(raw):
    """Alter a throwaway two-entry ZIP. Neither this test nor the page extracts it."""
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        first, second = z.infolist()
        offset = first.header_offset
        central = z.start_dir
    start = offset + 30 + sum(struct.unpack_from('<HH', raw, offset+26))
    for label, pos in [('data', start+5), ('local-crc', offset+14), ('directory-crc', central+16),
                       ('size', offset+22), ('directory-size', central+24), ('name', offset+30),
                       ('directory-name', central+46)]:
        changed = bytearray(raw)
        changed[pos] ^= 1
        yield label, bytes(changed)
    a, b = first.filename.encode(), second.filename.encode()
    assert len(a) == len(b) and raw.count(a) == raw.count(b) == 2
    yield 'duplicate', raw.replace(a, b)
    yield 'wrong-folder', raw.replace(b'SaveGames/', b'OtherData/')
    yield 'unknown-slot', raw.replace(a, a.replace(b'Flux_', b'Other'))
    yield 'truncated', raw[:-1]
    yield 'not-zip', b'QA invalid archive'
    yield 'trailing-bytes', raw+b'QA'
    yield 'bad-entry-offset', raw[:central+42] + struct.pack('<I', 1) + raw[central+46:]
    yield 'bad-count', raw[:-12] + struct.pack('<H', 0) + raw[-10:]
    with io.BytesIO() as out:
        with zipfile.ZipFile(out, 'w', compression=zipfile.ZIP_DEFLATED) as archive:
            archive.writestr(first.filename, envelope(10))
        yield 'compressed', out.getvalue()


def check_verifier(page, scratch):
    pair = {'Flux_A.sav':envelope(10), 'Flux_B.sav':envelope(11)}
    files(page, pair)
    board(page, {'0-1':2})
    original = download(page, pair, scratch)
    reset(page)
    verify(page, original, 'good', 'independent')
    independent = page.locator('#verified').inner_text()
    for cases, (label, invalid) in enumerate(mutations(original), 1):
        verify(page, invalid, 'bad', label)
        verify(page, original, 'good', 'intact')
    board(page)
    files(page, {'Flux_A.sav':pair['Flux_A.sav']})
    board(page, {'0-1':1})
    verify(page, original, 'bad', 'extra-entry')
    single = download(page, {'Flux_A.sav':pair['Flux_A.sav']}, scratch)
    verify(page, single, 'good', 'one-entry')
    files(page, pair)
    board(page, {'0-1':2})
    verify(page, single, 'bad', 'missing-entry')
    verify(page, original, 'good', 'full-match')
    # Both ZIPs came from the page and contain the same names and sizes.
    # An independently valid earlier backup must fail an exact comparison.
    other = {**pair, 'Flux_A.sav':envelope(12)}
    files(page, other)
    board(page, {'0-1':2})
    assert page.locator('#verified').get_attribute('data-state') == 'empty'
    verify(page, original, 'bad', 'different-snapshot')
    verify(page, download(page, other, scratch), 'good', 'same-snapshot')
    assert page.locator('#verified').inner_text() != independent
    reset(page)
    print(f'Checked independent ZIP review, {cases} invalid ZIPs and exact selected-file matching.', flush=True)


def check_all(page, scratch, screens):
    names = list(game_names())
    assert len(set(names)) == len(names) == 2*len(SLOTS)
    items = {name:envelope(i) for i,name in enumerate(names)}
    items.update({f'Deleted_{i+1:032X}_'+name.swapcase():envelope(i+100) for i,name in enumerate(names)})
    files(page, items)
    board(page, dict.fromkeys(SLOTS, 2), archived=len(names))
    assert page.locator('[data-slot][data-archive]').count() == len(SLOTS)
    for width in (1440, 320):
        page.set_viewport_size(dict(width=width, height=860))
        for i, key in enumerate(SLOTS):
            assert visit(page, key, keyboard=(width == 320)) == names[2*i:2*i+2], key
    layout(page, screens, 'AllSlots')
    raw = download(page, items, scratch)
    if page.locator('#verify').count():
        verify(page, raw, 'good', 'all-active-and-archived')
    reset(page)
    print(f'Checked all {len(names)} active names and {len(names)} archived copies across all {len(SLOTS)} slots.', flush=True)


def check_old_backup(page):
    """Independently construct a pre-expansion ZIP using the original stored-entry layout."""
    names = list(game_names(PREFIXES[:3]))
    assert len(names) == 60
    old = {name:envelope(i) for i,name in enumerate(names)}
    old.update({'Deleted_'+'b'*32+'_'+name:envelope(i+60) for i,name in enumerate(names)})
    with io.BytesIO() as buf:
        with zipfile.ZipFile(buf, 'w') as z:
            for name in sorted(old):
                f = zipfile.ZipInfo('SaveGames/'+name, (2025, 5, 4, 10, 32, 0))
                f.create_system = 0
                z.writestr(f, old[name])
                f.external_attr = 0  # The original page wrote no file attributes.
        raw = buf.getvalue()
    verify(page, raw, 'good', 'original-30-slots-independent')
    files(page, old)
    board(page, dict.fromkeys(SLOTS[:30], 2), archived=60)
    verify(page, raw, 'good', 'original-30-slots-exact')
    for new in ('Flux_Lifeline_B.sav', 'Flux_Outlands_09_A.sav'):
        files(page, {**old, new:envelope(123)})
        status(page)
        verify(page, raw, 'bad', 'old-zip-omits-'+new)
    reset(page)
    print('Checked an independent 30-slot legacy ZIP with 120 synthetic active and archived files.', flush=True)


def check_navigation(page):
    # Controller browsing is opt-in and never opens a picker or downloads a file.
    pickers = []
    def record(chooser):
        pickers.append(chooser)
    page.on('filechooser', record)
    page.locator('#example').click()
    board(page, {'0-1':2, '0-3':2, '1-1':2, '1-4':2, '1-5':1, '2-2':2, '3-1':2, '4-10':1},
          review=('1-4',), downloadable=False)
    page.locator('[data-slot="0-1"]').focus()
    for direction, key in [('ArrowLeft', '0-10'), ('ArrowUp', '4-10'), ('ArrowUp', '3-10'),
                           ('ArrowRight', '3-1'), ('Enter', '3-1'), ('ArrowDown', '4-1')]:
        page.keyboard.press(direction)
        assert page.locator('[data-slot][aria-pressed=true]:focus').get_attribute('data-slot') == key
    states = page.evaluate("""async () => {
      const q = id => document.getElementById(id);
      const pad = {index:2, mapping:'standard', connected:true, buttons:Array.from({length:17},()=>({pressed:false}))};
      const selected = () => document.querySelector('[data-slot][aria-pressed=true]')?.dataset.slot;
      const samples = [];
      const frame = () => new Promise(r=>requestAnimationFrame(r));
      async function change(...held) {
        pad.buttons.forEach((b,i) => b.pressed=held.includes(i));
        await frame();await frame();await frame();
      }
      let calls=0;
      Object.defineProperty(navigator,'getGamepads',{configurable:true,value:()=>{calls++;return [null,null,pad]}});
      await change(12);
      if(calls)throw Error('pad polling before opt-in');
      q('pad').click();
      await change(12);samples.push(selected());
      await change();await change(12);samples.push(selected());
      await change(12);samples.push(selected());
      await change();await change(14);samples.push(selected());
      await change();await change(13);samples.push(selected());
      await change();await change(0);samples.push(selected());
      const rect=q('details').getBoundingClientRect();
      if(rect.top<0||rect.bottom>innerHeight+1)throw Error('details outside viewport');
      await change();await change(15);samples.push(selected());
      await change();await change(1);
      if(q('pad').getAttribute('aria-pressed')!=='false')throw Error('cancel failed');
      const stopped=calls;
      await change(15);if(calls!==stopped)throw Error('pad polling after cancel');
      await change();q('pad').click();
      pad.connected=false;await change(15);
      if(q('pad').getAttribute('aria-pressed')!=='false')throw Error('disconnect failed');
      pad.connected=true;q('pad').click();
      window.dispatchEvent(new Event('blur'));
      if(q('pad').getAttribute('aria-pressed')!=='false')throw Error('blur failed');
      Object.defineProperty(navigator,'getGamepads',{configurable:true,value:()=>{throw Error('disabled')}});
      q('pad').click();
      if(q('pad').getAttribute('aria-pressed')!=='false')throw Error('no fallback');
      delete navigator.getGamepads;
      return samples;
    }""")
    assert states == ['4-1','3-1','3-1','3-10','4-10','4-10','4-1'], states
    page.remove_listener('filechooser', record)
    assert not pickers
    assert page.locator('#save').is_disabled()
    reset(page)
    print('Checked keyboard and simulated Xbox D-pad viewing, hold, cancel, unplug, blur and fallback.', flush=True)


def check_folder(page, scratch, screens):
    folder = scratch/'Test copies 02'
    nested = folder/'nested'
    nested.mkdir(parents=True)
    active = {'fLuX_a.SAV':envelope(1), 'Flux_B.sav':envelope(2, 'header'),
              'Flux_02_B.sav':envelope(3, 'unsealed'), 'Flux_Expedition_A.sav':envelope(4, 'length'),
              'Flux_Expedition_10_B.sav':envelope(5), 'FLUX_SWARM_03_a.sav':envelope(6, 'crc'),
              'Flux_Swarm_10_B.sav':envelope(7), 'Flux_Lifeline_A.sav':envelope(9),
              'fLuX_LiFeLiNe_05_B.sav':envelope(10, 'crc'), 'Flux_Outlands_B.sav':envelope(11),
              'Flux_Outlands_10_A.sav':envelope(12, 'unsealed')}
    archived = {'dElEtEd_'+'aF'*16+'_fLuX_04_A.sav':envelope(8, 'crc'),
                'Deleted_'+'7'*32+'_Flux_Lifeline_A.sav':envelope(13),
                'Deleted_'+'c'*32+'_Flux_Outlands_10_B.sav':envelope(14)}
    ignored = ('Flux_01_A.sav', 'Flux_1_B.sav', 'Flux_11_B.sav', 'Flux_00_A.sav', 'Flux_A.sav.bak',
               'Flux_Swarm_01_A.sav', 'Flux_A2.sav', 'settings.ini', 'Other.sav',
               'Deleted_'+'1'*31+'_Flux_A.sav', 'Deleted_'+'g'*32+'_Flux_B.sav',
               'nested/Flux_09_A.sav', 'nested/Flux_B.sav', 'nested/Flux_Lifeline_B.sav',
               'Flux_Lifeline_01_A.sav', 'Flux_Outlands_01_B.sav', 'Flux_Lifeline_11_A.sav',
               'Flux_Outlands_7_A.sav', 'Flux_Outlands_09_A.sav.tmp', 'Flux_Lifeline_B.tmp',
               'Flux_Lifeline_A.sav.bak', 'Temp_Flux_Outlands_B.sav', 'Flux_Outlands_Temp_A.sav',
               'Flux_Future_A.sav', 'Flux_Outland_A.sav', 'Flux_Lifeline_Outlands_A.sav',
               'Deleted_'+'d'*32+'_Flux_Lifeline_A.sav.tmp', 'Deleted_'+'a'*33+'_Flux_Outlands_B.sav')
    selected = {**active, **archived}
    for name, data in {**selected, **dict.fromkeys(ignored, envelope(0))}.items():
        (folder/name).write_bytes(data)
    def snapshot():
        return {p.relative_to(folder):(p.stat().st_mtime_ns, p.read_bytes())
                for p in folder.rglob('*') if p.is_file()}
    original = snapshot()
    page.locator('#folder').set_input_files(folder)
    board(page, {'0-1':2, '0-2':1, '1-1':1, '1-10':1, '2-3':1, '2-10':1,
                 '3-1':1, '3-5':1, '4-1':1, '4-10':1},
          review=('0-1','0-2','1-1','2-3','3-5','4-10'), archived=len(archived), ignored=len(ignored))
    for key, reason in [('0-1', 'header'), ('0-2', 'footer'), ('1-1', 'length'), ('2-3', 'checksum'),
                        ('3-5', 'checksum'), ('4-10', 'footer')]:
        visit(page, key)
        assert reason in page.locator('#details [data-state=review]').inner_text().casefold(), key
    assert visit(page, '0-4') == ['Flux_04_A.sav', 'Flux_04_B.sav']
    assert page.locator('#details [data-state=review]').count() == 0
    assert '1 archived copy, 1 to review' in page.locator('#details .archive-note').inner_text()
    assert visit(page, '3-1') == ['Flux_Lifeline_A.sav', 'Flux_Lifeline_B.sav']
    assert '1 archived copy.' in page.locator('#details .archive-note').inner_text()
    assert visit(page, '4-10') == ['Flux_Outlands_10_A.sav', 'Flux_Outlands_10_B.sav']
    assert visit(page, '0-1') == ['fLuX_a.SAV', 'Flux_B.sav']
    raw = download(page, selected, scratch)
    if page.locator('#verify').count():
        verify(page, raw, 'good', 'exact-even-with-warnings')
    layout(page, screens, 'Review')
    reset(page)
    assert original == snapshot(), 'the mock input folder changed'
    files(page, archived)
    board(page, archived=len(archived))
    assert page.locator('[data-slot][data-archive]').count() == len(archived)
    assert page.locator('#details h3').inner_text().endswith('Slot 04')
    assert visit(page, '4-10') == ['Flux_Outlands_10_A.sav', 'Flux_Outlands_10_B.sav']
    assert '1 archived copy.' in page.locator('#details .archive-note').inner_text()
    assert page.locator('#details').inner_text().count('No active file selected') == 2
    download(page, archived, scratch)
    reset(page)
    assert not page.locator('[data-archive]').count()
    files(page, {'Flux_01_A.sav':envelope(3), 'notes.txt':b'ignored'})
    board(page, ignored=2)
    reset(page)
    print('Checked header, missing footer, length and CRC labels, ignored names, nested paths and archive-only sets.', flush=True)


def check_reads(page):
    files(page, {'Flux_A.sav':envelope(1, 'wide'), 'Flux_02_B.sav':envelope(2, 'foreign'),
                 'Flux_03_A.sav':envelope(3, 'future'), 'Flux_04_A.sav':b''})
    board(page, dict.fromkeys(('0-1', '0-2', '0-3', '0-4'), 1), review=('0-2', '0-3', '0-4'))
    reset(page)
    # Delay only the synthetic File. Release it after a real click on Clear
    # and make sure neither a read nor a ZIP check can restore stale state.
    for field in ('files', 'verify'):
        if not page.locator('#'+field).count():
            continue
        waiting = page.evaluate("""async id => {
          const q = s => document.querySelector('#'+s);
          const dt=new DataTransfer(), input=q(id);
          dt.items.add(new File(['test'], id==='files'?'Flux_A.sav':'old.zip'));
          input.files=dt.files;
          let finish;
          const pending=new Promise(r=>{finish=r});
          input.files[0].arrayBuffer=()=>pending;
          input.dispatchEvent(new Event('change',{bubbles:true}));
          const busy = id==='files' ? q('status').getAttribute('aria-busy')==='true' && q('save').disabled
                                    : q('verified').dataset.state==='checking';
          q('reset').click();
          finish(new ArrayBuffer(4));
          await new Promise(r=>requestAnimationFrame(r));
          return busy;
        }""", field)
        assert waiting
        board(page)
        if field == 'verify':
            assert page.locator('#verified').get_attribute('data-state') == 'empty'
    for short in (True, False):
        # A read failure after one good input must discard the whole batch.
        page.locator('#files').evaluate("""(input,short) => {
          const transfer = new DataTransfer();
          for (const side of ['A','B']) transfer.items.add(new File(['test'],'Flux_'+side+'.sav'));
          input.files=transfer.files;
          input.files[1].arrayBuffer=async () => {
            if(short) return new ArrayBuffer(3);
            throw new DOMException('QA fixture', 'NotReadableError');
          };
          input.dispatchEvent(new Event('change',{bubbles:true}));
        }""", short)
        board(page)
        assert page.locator('#status').get_attribute('data-state') == 'bad'
    print('Checked wide branch metadata, unsupported layouts, cancelled reads and partial failures.', flush=True)


def check_limits(page, scratch):
    valid = {'Flux_A.sav':envelope(0)}
    def rejected():
        board(page)
        assert page.locator('#status').get_attribute('data-state') == 'bad'

    for a in ('Flux_A.sav', 'Flux_Lifeline_B.sav', 'Flux_Outlands_02_A.sav',
              'Deleted_'+'1'*32+'_Flux_A.sav', 'Deleted_'+'a'*32+'_Flux_Lifeline_10_B.sav'):
        b = a.swapcase()
        files(page, valid)
        board(page, {'0-1':1})
        files(page, {a:envelope(1), b:envelope(2), 'Flux_B.sav':envelope(3)})
        rejected()
    boundary = scratch/'Flux_A.sav'
    boundary.write_bytes(envelope(50, size=LIMIT))
    page.locator('#files').set_input_files(boundary)
    board(page, {'0-1':1})
    extra = scratch/'Flux_B.sav'
    with extra.open('wb') as f:
        f.truncate(LIMIT+1)
    page.locator('#files').set_input_files([boundary, extra])
    rejected()
    for count, size in ((1025, 1), (9, LIMIT)):
        # Reuse a single immutable Blob. Test aggregate limits without
        # allocating 144 MiB of fixtures on the user's disk.
        files(page, valid)
        board(page, {'0-1':1})
        page.locator('#files').evaluate("""(el, [count, size]) => {
          const dt = new DataTransfer(), b = new Blob([new Uint8Array(size)]);
          for(let i=0; i<count; ++i){
            const id=i.toString(16).padStart(32,'0');
            dt.items.add(new File([b], 'Deleted_'+id+'_Flux_B.sav'));
          }
          el.files=dt.files; el.dispatchEvent(new Event('change',{bubbles:true}));
        }""", [count, size])
        rejected()
    print('Checked duplicates, the inclusive 16 MiB limit, total size and file-count limits.', flush=True)


def exercise(browser, file, scratch, screens):
    context = browser.new_context(offline=True, accept_downloads=True, reduced_motion='reduce',
                                  viewport=dict(width=1440, height=960), service_workers='block')
    requests, errors, downloads = [], [], []
    uri = file.as_uri()
    def allow_document(route):
        if route.request.url == uri and route.request.resource_type == 'document':
            route.continue_()
        else:
            errors.append('unexpected request '+route.request.url[:120])
            route.abort()
    context.route('**/*', allow_document)
    context.on('request', lambda r: requests.append((r.url, r.resource_type)))
    page = context.new_page()
    page.set_default_timeout(10000)
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('console', lambda msg: errors.append(msg.text[:220]) if msg.type == 'error' else None)
    page.on('websocket', lambda ws: errors.append('socket '+ws.url[:120]))
    page.on('popup', lambda p: errors.append('unexpected popup '+p.url[:120]))
    page.on('download', lambda d: downloads.append(d.suggested_filename))
    page.goto(uri)
    assert not errors, errors
    assert page.locator('#files[type=file][multiple]').count() == 1
    assert page.locator('#folder[type=file][webkitdirectory]').count() == 1
    assert page.locator('#status[role=status]').count() == 1
    assert page.locator('#view').inner_text() == f'Your {len(SLOTS)} slots'
    assert page.locator('#rows h3').all_text_contents() == list(MODES)
    board(page)
    check_navigation(page)
    assert not downloads
    check_old_backup(page)
    check_all(page, scratch, screens)
    check_folder(page, scratch, screens)
    check_reads(page)
    if page.locator('#verify').count():
        assert page.locator('#verify[type=file]').count() == 1
        check_verifier(page, scratch)
        assert len(downloads) == 6, downloads
    else:
        assert len(downloads) == 3, downloads
    check_limits(page, scratch)
    assert requests == [(uri, 'document')], requests
    # Edge exposes its own download flyout as a browser target. It has no
    # opener or network request. Never exempt popups from the document.
    assert page in context.pages
    for other in context.pages:
        if other != page:
            assert other.url == 'edge://downloads-hub/' and other.opener() is None, other.url[:160]
    assert not errors, errors
    context.close()


def main():
    if not __debug__:
        raise RuntimeError('Run with assertions enabled.')
    check_naming()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('file', type=Path, nargs='?', default=ROOT/'Previews'/'Checkpoint.html')
    parser.add_argument('--screens', type=Path, help='Optional folder under Saved for desktop and phone captures')
    args = parser.parse_args()
    file = args.file.resolve()
    if not file.is_file() or file.suffix.lower() != '.html':
        parser.error('choose a local Checkpoint HTML page')
    if not LAB.resolve().is_relative_to(SAVED.resolve()):
        parser.error('the scratch directory must stay under Saved')
    LAB.mkdir(parents=True, exist_ok=True)
    screens = args.screens.resolve() if args.screens else None
    if screens:
        if SAVED.resolve() not in screens.parents or 'savegames' in [p.casefold() for p in screens.parts]:
            parser.error('choose a screenshot folder under Saved, outside SaveGames')
        screens.mkdir(parents=True, exist_ok=True)
    candidates = [Path(os.environ.get('BROWSER_BIN','')),
                  Path(os.environ.get('PROGRAMFILES',''))/'Google/Chrome/Application/chrome.exe',
                  Path(os.environ.get('ProgramFiles(x86)',''))/'Microsoft/Edge/Application/msedge.exe']
    exe = next((str(p) for p in candidates if p.is_file()), None)
    with tempfile.TemporaryDirectory(dir=LAB, prefix='probe-') as work:
        scratch = Path(work).resolve()
        assert scratch.parent == LAB.resolve()
        os.environ.update(TEMP=work, TMP=work, TMPDIR=work)
        with sync_playwright() as pw:
            browser = pw.chromium.launch(headless=True, executable_path=exe, downloads_path=work,
                                         args=['--disable-gpu', '--disable-background-networking',
                                               '--no-first-run', '--mute-audio'])
            try:
                exercise(browser, file, scratch, screens)
            finally:
                browser.close()
    print(f'PASS {file.name} | synthetic fixtures only | {len(SLOTS)} slots | {len(WIDTHS)} widths | no extra requests')


if __name__ == '__main__':
    main()
