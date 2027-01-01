from pathlib import Path
import re,sys
def seas(root):
    code=root/'Source/Flux'
    def get(path):
        return (code/path).read_text(encoding='utf-8-sig')
    names=re.findall(r'\{"([^"]+)","',get('VocationSeasRoster.inl'))
    info=re.findall(r'\{C::\w+,T::(\w+),.*?,G::(\w+),[^\n]*// (\w+)',get('VocationSeasAspects.inl'))
    moves=dict(re.findall(r'\{C::(\w+),K::\w+,Q::\w+,"([^"]+)"',get('VocationSeasDuets.inl')))
    rewards=dict(re.findall(r'case G::(\w+):return \{\{[^}]+\},"([^"]+)"',get('WildDuetEncore.h')))
    if any(len(rows)!=24 for rows in [names, info, moves]):raise ValueError('Incomplete High Seas data')
    return [f'| {name} | {tone} | {moves[key].replace(" > "," → ")} | {rewards[pay]} |'
            for name,(tone,pay,key) in zip(names,info)]
if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    doc=(root/'WildDuets.md').read_text(encoding='utf-8-sig')
    moves=re.findall(r'\{"([^"]+)",\s*\d+,\d+,\{', (root/'Source/Flux/WildDuetRules.h').read_text())
    if len(moves)!=20 or not all(doc.count('| '+k+' |')==1 for k in moves):
        raise ValueError("Partner move mismatch")
    table=seas(root)
    if '--print' in sys.argv:
        sys.stdout.reconfigure(encoding='utf-8')
        print('\n'.join(table))
    if len(set(table))!=24 or not all(doc.count(row)==1 for row in table):raise ValueError('Check High Seas signatures')
    print('PASS 20 duet moves and 24 High Seas challenges, elements and rewards')
