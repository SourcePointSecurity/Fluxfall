"""Export the final class sheet and a timing guide from the actual branch data."""

import sys
from HighSeas import ROOT,SRC,BOOK
from HighSeasCatalog import ACTION,TACTIC,VERB,PATTERN

INTRO="""# High Seas

The fifth page of [Classes](Classes.md) adds 24 classes. Every one has a signature and three paths. A single point in a path's first skill opens all three moves in that sequence. Mastery gives the second move an extra effect.

## Play a sequence

1. Open **Classes** with **Start / C** at operator selection. Use **LT / RT** or **Page Up / Page Down** to turn to **High Seas**. Pick a class and train the first skill of a branch. Apply with **Start / F**.
2. In combat, release **LT** before using a path. Hold **Y** and tap **LB** for left, **X** for middle or **RB** for right. The keyboard equivalents are **4**, **5** and **6**. A tap opens the sequence. Holding the button down only counts once.
3. Release the path button. When **2/3** appears, tap the same button again to play the reply. You can take a different aim or change position between presses. This step opens 0.18 seconds after the first press.
4. Release the path button again. **3/3** appears 0.28 seconds after your reply if enough time remains. Tap a third time to finish. A **+** means your reply connected and charged the finisher. You can stop early and let the first action run.

**One cooldown covers all three moves.** The first press starts it. A reply, finisher or trained echo never restarts that timer. Both repeat presses must happen before the active duration expires. The earliest full sequence takes 0.46 seconds.

Watch the shrinking bar. **Wait** or **in 0.2s** tells you when another press will count. When a step number appears, the timer shows how long you have left. **2 only** means you can still land the reply, but the finisher would come too late.

In the tree, press **R3 / P** to see the three moves in order. **RB / V** jumps to the reply. Use the D-pad to step through the finisher. **RT / C** in the tree compares the three opening forms.

Try **Helmsman → Lee shore** in the Practice Range. Use **4** to dash past your target. Press **4** again to send a soaking line back along your route. Turn toward the target and press **4** a third time for two crossing strikes. If you never moved far from your starting point the soaking line goes forward instead.

## Skills and timing

A trained mastery echo fires once alongside the reply. Pin one in the lower part of the tree with **RB / V**. The first power keeps its automatic or pinned focus. Your class signature has its own controls and timer. Use **LT + Y / 3** and perform the two actions shown beside it. The operator power remains on **D-pad down / Z**.

The **Active** and **Rest** columns below give the base version of each path in seconds. Both clocks begin with the first press. The equipped form, effects that reduce cooldowns and your current loadout can change the times shown in play. Learn row 3 or row 5 to try a different opening form. You keep the reply and finisher.

Search for a move in the [offline planner](Previews/Classes.html). For example, **reply Wash line** finds Helmsman and **finish Hard port** finds its last action. Previews illustrate where each attack lands. Use the live indicators for timing.

## What the moves do

| Move | How to use it |
| --- | --- |
| Cross | Cut twice across the target. Aim past the near edge of cover. |
| Volley | Send three lines through a group in front of you. |
| Orbit | Knock back enemies in a ring around your position. |
| Shield | Block bolts for 0.97 seconds on a reply or 1.46 seconds on a finisher. Push attackers in front away. |
| Pillar | Raise a focused strike that briefly stuns enemies on its line. |
| Wake | Move more than 2.8 m from the starting point to fire back along that route. A shorter move sends the line forward. Both soak enemies. |
| Spray | Soak a cone of targets in front of you. |
| Tow | Pull a visible opponent toward you and interrupt its attack. |
| Mend | Heal and send a short pulse through nearby enemies. |
| Lance | Pierce up to seven enemies in a straight line. Solid cover stops the beam. |
| Crush | Draw enemies toward the center of a marked area and briefly stun them. |
| Chain | Jump between up to three visible enemies, with less damage on each hop. |

Landing the reply raises the finisher's starting damage scale from 0.36 to 0.50. It also enlarges effects that use the charged radius by 19%. The move type, branch power, equipment and enemy defenses determine the damage you see.

## Paths
"""


def roster():
    rows=[]
    for c in BOOK:
        labels=[r.name+' · '+r.art for r in c.routes]
        rows.append('| '+' | '.join([c.name,c.power,ACTION[c.setup]+' → '+ACTION[c.trigger]]+labels)+' |')
    return '\n'.join(rows)


def content():
    powers=(SRC/'VocationSeasArts.inl').read_text(encoding='ascii')
    clocks={}
    for section in powers.split('Power("')[1:]:
        title=section.split('"',1)[0]
        row=next(line for line in section.splitlines() if line.startswith(' F::'))
        fields=row.split(',')
        clocks[title]=[f'{float(fields[i].rstrip("f")):g}' for i in (5,6)]
    assert len(clocks)==72
    blocks=[INTRO]
    for c in BOOK:
        blocks.append('### '+c.name+'\n')
        lead=VERB[c.setup]
        cue=lead[:1].upper()+lead[1:]+', then '+VERB[c.trigger]+' for '+PATTERN[c.shape]+'.'
        blocks.append(f'**{c.power}** · {cue} Matching gun families include {c.main} and {c.alt}.\n')
        blocks.append('| Path | Opening action | Reply | Finisher | Active | Rest |')
        blocks.append('| --- | --- | --- | --- | ---: | ---: |')
        for k,r in enumerate(c.routes):
            labels=[f'{4+k} · {r.name}',f'{r.art} {TACTIC[r.form]}',
                    f'{r.reply} · {r.second}',f'{r.end} · {r.third}']
            blocks.append('| '+' | '.join(labels+clocks[r.art])+' |')
        blocks.append('')
    blocks.append('See [Class XP and equipment matches](ClassGear.md) for the four melee families, compatible armor and spells for each class.\n')
    return '\n'.join(blocks)


def write(verify=False):
    basic=ROOT/'Classes.md'
    existing=basic.read_text(encoding='utf-8')
    start=existing.index('\n',existing.index('| --- | --- | --- | --- | --- | --- |',existing.index('### High Seas\n')))
    end=existing.index('## Earn points',start)
    merged=existing[:start+1]+roster()+'\n\n'+existing[end:]
    for file,body in ((basic,merged),(ROOT/'HighSeas.md',content())):
        if verify:
            assert file.read_text(encoding='utf-8')==body,file.name
        elif not file.exists() or file.read_text(encoding='utf-8')!=body:
            file.write_text(body,encoding='utf-8',newline='\n')
    print('High Seas manuals verified' if verify else 'High Seas manuals ready')


if __name__=='__main__':
    write('--verify' in sys.argv)
