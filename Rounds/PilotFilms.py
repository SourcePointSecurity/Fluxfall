"""Ship each operator and their first-person demonstration together."""
from pathlib import Path
import hashlib,json
from Editions import OPERATORS
def catalogue(folder):
    page=folder.parent/'Crew.html'
    raw=page.read_text(encoding='utf8')
    index=json.loads(raw.split('id="pilotFilms">',1)[1].split('</script>',1)[0])
    assert len(index)==OPERATORS and len(set(x[2] for x in index))==OPERATORS
    return index
def operator_files(folder,project=None):
    data=catalogue(folder)
    files=[folder/f'pilot{i:02}.mp4' for i in range(len(data))]
    if set(folder.iterdir())!=set(files):raise ValueError(f'Incomplete player footage in {folder}')
    for i,(p,record) in enumerate(zip(files,data)):
        schema,source,digest,name=record
        if name!='CrewMedia/'+p.name or schema!=2 or hashlib.sha256(p.read_bytes()).hexdigest()!=digest:
            raise ValueError(f'Unexpected operator clip {p.name}')
        if project and hashlib.sha256((project/'Content'/'Reels'/f'pilot{i:02}.ffr').read_bytes()).hexdigest()!=source:
            raise ValueError(f'Stale recording {name}')
    return files
