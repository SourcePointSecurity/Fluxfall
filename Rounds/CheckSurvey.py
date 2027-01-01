"""Read a completed Unreal SurveyCheck and challenge its coverage and totals.

Changes are made only to strings in memory. The original log and the Atlas
must be byte-identical at the end of the audit.
"""
from pathlib import Path
import argparse
import hashlib
import json
import re

from ReleaseChecks import ROOT, SURVEY_VISITS, check, decode, district_names, survey_sectors


def audit(path):
    atlas=ROOT/'Previews'/'Atlas.html'
    source=atlas.read_bytes()
    raw=path.read_bytes()
    text=decode(raw)
    seen=survey_sectors(text)
    check(sum(seen.values())==SURVEY_VISITS and len(seen)==453,'unexpected survey')
    doc=source.decode('utf-8-sig')
    check(district_names(doc)==set(seen),'Atlas and report disagree')
    failed=[]

    def reject(label,probe,value):
        try:
            probe(value)
        except ValueError:
            failed.append(label)
            return
        raise AssertionError('accepted '+label)

    def alter(label,old,new):
        check(old in text and new!=old,'missing survey input '+label)
        reject(label,survey_sectors,text.replace(old,new))

    alter('truncated completion','FluxSurvey PASS ','')
    alter('duplicate completion','FluxSurvey PASS ','FluxSurvey PASS FluxSurvey PASS ')
    alter('extra failure','FluxSurvey PASS ','FluxSurvey FAILED Platform\nFluxSurvey PASS ')
    alter('fake district','District Prayer of Glass,','District Uncharted 62,')
    alter('missing arena','District Hollow Dynamo,','District Celestial Loom,')
    alter('bad caches','District Prayer of Glass, 8 indoor caches','District Prayer of Glass, 7 indoor caches')
    # Swapping two known names retains the complete set of locations.
    swapped=text.replace('District Celestial Loom,','District Temporary,')
    swapped=swapped.replace('District Hollow Dynamo,','District Celestial Loom,')
    reject('wrong Summit schedule',survey_sectors,swapped.replace('District Temporary,','District Hollow Dynamo,'))
    for sector in (189,652,1296,1347,SURVEY_VISITS):
        tag=f'LogTemp: Display: Flux sector {sector} active'
        alter(f'missing wave {sector}',tag,'')
        alter(f'duplicate wave {sector}',tag,tag+'\n'+tag)
        alter(f'wrong wave {sector}',tag,tag.replace(f' {sector} ',f' {sector-1} '))
    head='FluxSurvey PASS '
    summary=text.split(head,1)[1].splitlines()[0]
    for key in ('maps','plans','rooms','caches','wardens','sites','atria'):
        edit,n=re.subn(rf'\b{key}=\d+',key+'=0',summary)
        check(n==1,'missing summary field '+key)
        alter('missing '+key,head+summary,head+edit)

    start='<script id="native" type="application/json">'
    data=json.loads(doc.partition(start)[2].partition('</script>')[0])
    index=[dict(id=r['id'],name=r['name']) for r in data]

    def catalogue(rows):
        return start+json.dumps(rows)+'</script>'

    check(district_names(catalogue(index))==set(seen),'district index')
    reject('duplicate Atlas',district_names,catalogue(index)*2)
    reject('truncated Atlas',district_names,catalogue(index[:-1]))
    reject('out-of-order index',district_names,catalogue(index[::-1]))
    for name in ('',index[0]['name'],'Salt Cathedral'):
        changed=[*index[:-1],dict(id=index[-1]['id'],name=name)]
        reject('ambiguous Atlas name '+name,district_names,catalogue(changed))
    check(raw==path.read_bytes() and source==atlas.read_bytes(),'input changed during audit')
    print('PASS',sum(seen.values()),'visits and',len(seen),'names, rejected',len(failed),
          'invalid surveys or catalogues. SHA256',hashlib.sha256(raw).hexdigest())


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',nargs='?',type=Path,default=ROOT/'Saved/Verification/SurveyCheck.log')
    audit(parser.parse_args().log)
