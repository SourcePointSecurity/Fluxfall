"""Regression tests for the controller log auditor. Never writes to the source log."""
from pathlib import Path
import argparse
import hashlib
import re
from Endurance import report, require

def verify(log):
    blob = log.read_bytes()
    data = blob.decode('utf-16' if blob.startswith(b'\xff\xfe') else 'utf-8-sig', errors='replace')
    good = report(data, paired=True)
    count_expected=good['summary']['districts']
    require(count_expected in (12,16), 'expected one full test route')
    require(good['summary']['setback'] and good['failuresRecovered'], 'provide a partner retry log')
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
    ]
    for name, pattern, bad in mutations:
        edited, count = re.subn(pattern,bad,data,count=1)
        require(count==1 and edited!=data, 'test did not apply '+name)
        try:
            report(edited, count_expected, paired=True)
        except ValueError:
            continue
        raise AssertionError('accepted '+name)
    require(log.read_bytes()==blob,'source changed during verification')
    print('PASS original and',len(mutations),'rejected mutations',hashlib.sha256(blob).hexdigest())

if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path, nargs='?', default=Path(__file__).resolve().parents[1]/'Saved/Verification/TockExpeditionCheck.log')
    verify(parser.parse_args().log)
