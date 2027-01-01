"""Prepare and verify the 480 controller loadouts in the handbook operator gallery.

After OpeningStudy.json, run python -B Rounds/FlightPairs.py --export <Lifeline> <Outlands>.
With no arguments, validate the data without an editor, private profiles or replay logs.
"""
from pathlib import Path
from collections import Counter
import argparse
import hashlib
import json
import re

import CoastalTours as coast
import CrewTours as crew
import OpeningStudy
from ReleaseChecks import check

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
PUBLIC=HERE/'FlightPairs.json'
OPENINGS=HERE/'OpeningStudy.json'


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def safe_record(row):
    # No paths, machine names, device identifiers or checkpoint data.
    note=row['receipt']
    info={'cargo':note['freight'],'team':note['saved']} if row['mode']==3 else {
          'coverShots':note['coverRounds'],'lamps':int(note['lamps']).bit_count()}
    return dict(mode=row['mode'],hero=row['hero'],id=row['id'],branch=row['branch'],
                seconds=row['time'],kills=row['kills'],downs=row['deaths'],
                earlier=len(row['earlier']),**info)


def public(rows,editor):
    return dict(version=1,module=editor,study=sha(OPENINGS.read_bytes()),
                runs=[safe_record(r) for r in rows])


def build(document,source):
    check(type(document)==dict and set(document)=={'version','module','study','runs'} and
          type(document['version']) is int and document['version']==1 and
          re.fullmatch('[0-9a-f]{64}',document['module']) and sha(source)==document['study'],
          'incorrect roster proof or stale opening data')
    data=json.loads(source)
    OpeningStudy.validate(data)
    check(data['draft'] is False,'complete the opening study first')
    examples=[[] for _ in range(crew.OPERATORS)]
    def example(row,score):
        subset={k:row[k] for k in ('id','role','signature','branch','action','detail')}
        examples[row['hero']].append({**subset,**score})
    for row in data['rows']:
        m=row['metrics']
        example(row,dict(mode=row['mode'],district=row['district'],kills=m['kills'],
                    seconds=m['seconds'],downs=m['deaths'],earlier=m['previous'],level=m['level']))
    schedules=coast.roster(3)+coast.roster(4)
    check(type(document['runs'])==list and len(document['runs'])==len(schedules)==120,
          'expected one rescue and one landing per operator')
    for r,plan in zip(document['runs'],schedules):
        route=plan['mode']
        keys=('cargo','team') if route==3 else ('coverShots','lamps')
        check(type(r)==dict and set(r)=={'hero','mode','id','branch','seconds','kills','downs','earlier',*keys}
              and all(type(val) is int and val>=0 for key,val in r.items() if key!='seconds')
              and all(r[key]==plan[key] for key in ('hero','mode','id','branch')),
              'unexpected operator or route')
        check(type(r['seconds']) in (int,float) and 0<r['seconds']<=1200 and r['kills']>0,'invalid opening result')
        if route==3:
            check(r['cargo']>0 and 1<=r['team']<=3,'unverified boarding')
        else:
            check(r['lamps']==3,'dock not fully lit')
        # For the new modes use the plan's operator, not the one who
        # exercised that same path in an original-mode sector.
        row=data['rows'][r['id']*3+r['branch']]
        check(row['role']==plan['role'],'inconsistent tested class')
        example(dict(row,hero=plan['hero']),{k:r[k] for k in ('mode','seconds','kills','downs','earlier',*keys)})
    for group in examples:
        group.sort(key=lambda r:(r['mode'],r['id']))
        check(Counter(r['mode'] for r in group)=={0:2,1:2,2:2,3:1,4:1},'operator coverage')
    return examples


def read(root=ROOT):
    folder=Path(root)/'Rounds'
    path=folder/PUBLIC.name
    if not path.is_file():
        from FarShoreNotes import edition,MARKDOWN
        check(edition((Path(root)/MARKDOWN).read_text(encoding='utf-8-sig'))[0]!='Release changelog',
              'export FlightPairs before building the release handbook')
        return []
    return build(json.loads(path.read_bytes()),(folder/OPENINGS.name).read_bytes())


def verify(editor,rows,handbooks):
    data=PUBLIC.read_bytes()
    proof=json.loads(data)
    check(proof==public(rows,editor),'unverified field build examples')
    examples=build(proof,OPENINGS.read_bytes())
    for file in handbooks:
        with file.open(encoding='utf-8-sig') as f:
            text=f.read()
        start=text.index('>',text.index('id="data"'))+1
        book=json.loads(text[start:text.index('</script>',start)])
        check(book['flightPairs']==examples,'stale operator page in '+file.name)
        check([h['name'].upper() for h in book['heroes']]==OpeningStudy.registry()[0],'stale handbook operator')
    return dict(operators=len(examples),examples=sum(map(len,examples)),sha256=sha(data))


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--export',type=Path,nargs=2,metavar=('LIFELINE','OUTLANDS'))
    args=cli.parse_args()
    if args.export:
        editor=crew.digest(crew.DLL)
        rows=[r for mode,folder in zip((3,4),args.export) for r in coast.review(mode,folder,editor)]
        body=public(rows,editor)
        build(body,OPENINGS.read_bytes())
        scratch=PUBLIC.with_suffix('.json.part')
        with scratch.open('xb') as f:
            f.write(crew.document(body))
        check(json.loads(scratch.read_bytes())==body,'operator results write error')
        scratch.replace(PUBLIC)
    groups=read()
    check(len(groups)==60 and sum(map(len,groups))==480,'missing operator actions')
    print('PASS',len(groups),'operators, 480 field examples, 5 modes, 120 classes, 360 actions')


if __name__=='__main__':
    main()
