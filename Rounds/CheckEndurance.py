"""Regression tests for the controller log auditor. Never writes to the source log."""
from pathlib import Path
import argparse
import hashlib
import re
from Editions import OPERATORS
from Endurance import BOND_XP, PARTNERS, report, require
from ReleaseChecks import JOURNEYS


def audit(data, case):
    good = report(data, paired=True)
    if case in JOURNEYS:
        summary = good['summary']
        route = tuple(summary[key] for key in ('partner', 'operator', 'setback', 'reverse', 'invert'))
        require(route == JOURNEYS[case], 'incorrect crew route ' + case)
        require(summary['districts'] == (16 if case == 'TockExpeditionCheck' else 12), 'wrong route length')
    return good


def check_data(data, case):
    """Test a decoded log entirely in memory, independent of the source file."""
    good = audit(data, case)
    count_expected=good['summary']['districts']
    require(count_expected in (12,16), 'expected one full test route')
    require(good['summary']['setback'] and good['failuresRecovered'], 'provide a partner retry log')
    partner_wave = good['paired'][0]['wave']
    mutations = [
        ('closed', r'Log file closed', 'interrupted'),
        ('failure', r'Traverse complete PASS', 'Traverse complete FAIL'),
        ('second result', r'(LogTemp: Display: Traverse complete PASS [^\r\n]+)', r'\1\n\1'),
        ('duplicate field', r'Traverse complete PASS ', 'Traverse complete PASS partner=1 '),
        ('unexplained writes', r'(Traverse complete PASS [^\n]*?saves=)0', r'\g<1>1'),
        ('missed keep', r'(Traverse complete PASS [^\n]*?keeps=)[34]', r'\g<1>2'),
        ('missing mark', r'(Traverse complete PASS [^\n]*?crests=)\d+', r'\g<1>0'),
        ('missing assist', r'(Traverse paired [^\n]*?assists=)\d+', r'\g<1>0'),
        ('different pet', r'(Traverse start [^\n]*?loadout=)\d+', r'\g<1>0'),
        ('changed route', r'(Traverse start [^\n]*?stance=)\d+', r'\g<1>0'),
        ('lost XP', r'(Traverse clear wave=2 [^\n]*?level=)\d+', r'\g<1>0'),
        ('lost weapon', r'(Traverse clear wave=3 [^\n]*?guns=)\d+', r'\g<1>1'),
        ('missing retention', r'Traverse retained wave=', 'omitted recovery wave='),
        ('lost rolls', r'(Traverse retained [^\n]*?rolls=)\d+', r'\g<1>1'),
        ('lost books', r'(Traverse retained [^\n]*?books=)\d+', r'\g<1>0'),
        ('missing defeat', r'Traverse defeat wave=', 'omitted wave='),
        ('unearned setback', r'(Traverse rest [^\n]*?kills=)\d+', r'\g<1>0'),
        ('wrong attempt', r'(Traverse start [^\n]*?attempt=)2', r'\g<1>3'),
        ('reroll on defeat', r'(Traverse start [^\n]*?seed=)-?\d+ attempt=2', r'\g<1>-1 attempt=2'),
        ('wrong Warden', r'(Traverse clear wave=4 [^\n]*?boss=)\d+', r'\g<1>-1'),
        ('missing Warden', r'Traverse warden wave=4 ', 'omitted duel '),
        ('invalid duel', r'(Traverse warden [^\n]*?cracks=)\d+', r'\g<1>3'),
        ('missing timings', r'Traverse timings wave=1 ', 'omitted sample '),
        ('incomplete timings', r'(Traverse timings wave=0 frames=)\d+', r'\g<1>1'),
        ('inconsistent stall count', r'(Traverse timings wave=0 [^\n]*?over50=)\d+', r'\g<1>999999'),
        ('empty combat', r'(Traverse complete PASS [^\n]*?shots=)\d+', r'\g<1>0'),
        ('impossible rank', r'(Traverse complete PASS [^\n]*?skills=)\d+', r'\g<1>-1'),
        ('missing route', r'(Traverse complete PASS [^\r\n]*?) operator=\d+', r'\1'),
        ('missing frame mean', r'(Traverse timings wave=1 frames=\d+) mean=[\d.]+', r'\1'),
        ('fractional count', r'(Traverse complete PASS [^\r\n]*?districts=\d+)', r'\1.0'),
        ('unavailable pilot', r'(Traverse complete PASS [^\r\n]*?operator=)\d+', r'\g<1>'+str(OPERATORS)),
        ('negative pilot', r'(Traverse complete PASS [^\r\n]*?operator=)\d+', r'\g<1>-1'),
        ('wrong assist sector', r'Traverse paired wave=\d+', 'Traverse paired wave='+str(partner_wave % count_expected+1)),
        ('short axis coverage', r'(Traverse complete PASS [^\r\n]*?axes=)\d+', r'\g<1>600'),
        ('insufficient hunts', r'(Traverse complete PASS [^\r\n]*?)hunts=\d+ forms=\d+', r'\1hunts=1 forms=0'),
        ('unearned weapons', r'(Traverse clear wave=1 [^\r\n]*?guns=)\d+', r'\g<1>2'),
        ('unknown field', r'Traverse retained ', 'Traverse retained surprise=1 '),
        ('impossible bond XP', r'(Traverse clear wave='+str(count_expected)+r' [^\r\n]*?pet=)\d+',
         r'\g<1>'+str(BOND_XP[-1]+1)),
        ('empty run duration', r'(Traverse complete PASS [^\r\n]*?time=)[\d.]+', r'\g<1>0.0'),
    ]

    rejected = 0

    def reject(name, edited, reason=None, named=False):
        nonlocal rejected
        require(edited != data, 'test did not apply '+name)
        try:
            if named:
                audit(edited, case)
            else:
                report(edited, count_expected, paired=True)
        except ValueError as error:
            if reason:
                require(reason in str(error), f'{name} rejected for wrong reason: {error}')
            rejected += 1
            return
        raise AssertionError('accepted '+name)

    for name, pattern, bad in mutations:
        edited, count = re.subn(pattern,bad,data,count=1)
        require(count==1, 'test did not apply '+name)
        reject(name, edited)

    # Keep the matching starts, retries and totals internally consistent.
    # A changed field on only one row would merely test the summary checks.
    prior = good['sectors'][0]['boss']
    repeated = re.sub(r'(Traverse (?:start|clear) wave=2 [^\r\n]*?(?:warden|boss)=)\d+',
                      r'\g<1>'+str(prior), data)
    reject('adjacent bosses', repeated, 'back-to-back boss')
    single = re.sub(r'(Traverse (?:start|clear) [^\r\n]*?area=).*?(?= (?:stance|boss)=)', r'\1One Area', data)
    reject('one area', re.sub(r' regions=\d+', ' regions=1', single), 'area count')
    for field, value in (('level', 1), ('mk', 1), ('pet', 0)):
        pattern = r'(Traverse (?:clear|complete PASS) [^\r\n]*? '+field+r'=)\d+'
        reject('no '+field, re.sub(pattern, r'\g<1>'+str(value), data), 'missing progression')

    def set_frames(match):
        wave = int(match[2])
        frames = 199 if not wave else (200-count_expected if wave == 1 else 1)
        return match[1]+str(frames)

    short = re.sub(r'(Traverse timings wave=(\d+) frames=)\d+', set_frames, data)
    short = re.sub(r' over50=\d+ over100=\d+', ' over50=0 over100=0', short)
    reject('199 measured frames', short, 'timing coverage')
    early = re.sub(r'(Traverse defeat [^\r\n]+)([\s\S]*?)(Traverse retained [^\r\n]+)', r'\3\2\1', data, count=1)
    reject('recovery before defeat', early)

    def crew(partner, operator):
        edited = re.sub(r'(Traverse start [^\r\n]*?loadout=)\d+', r'\g<1>'+str(partner), data)
        return re.sub(r' partner=\d+ operator=\d+', f' partner={partner} operator={operator}', edited)

    for pet in (0, PARTNERS+1):
        reject('unavailable partner '+str(pet), crew(pet, 1), 'crew selection')
    for pet, pilot in ((1, 0), (PARTNERS, OPERATORS-1)):
        custom = crew(pet, pilot)
        summary = report(custom, count_expected, paired=True)['summary']
        require((summary['partner'], summary['operator']) == (pet, pilot), 'crew boundary')
        if case in JOURNEYS:
            reject('legal crew on wrong named route', custom, 'incorrect crew route', named=True)
    return rejected


def verify(log):
    blob = log.read_bytes()
    data = blob.decode('utf-16' if blob.startswith(b'\xff\xfe') else 'utf-8-sig', errors='replace')
    rejected = check_data(data, log.stem)
    require(log.read_bytes()==blob,'source changed during verification')
    print('PASS original and',rejected,'rejected mutations',hashlib.sha256(blob).hexdigest())

if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path, nargs='?', default=Path(__file__).resolve().parents[1]/'Saved/Verification/TockExpeditionCheck.log')
    verify(parser.parse_args().log)
