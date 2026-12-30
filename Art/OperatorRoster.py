"""The 26 operators introduced after Kest. Local IDs are 0..25, saves use 22..47."""
from dataclasses import dataclass
from pathlib import Path
HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
PROJECT=next(p for p in HERE.parents if (p/'Rounds/VerifyMotion.py').is_file())
PROOF=PROJECT/'Saved/Release13/Operators48Proof'
PROOF.mkdir(exist_ok=True,parents=True)
PARTS='body head upper_l lower_l hand_l upper_r lower_r hand_r panel_l panel_r device waist thigh_l shin_l boot_l thigh_r shin_r boot_r stand pin fitting'.split()
@dataclass(frozen=True)
class Pilot:
    name:str
    power:str
    # Explicit collision-free appearance IDs. All dimensions in centimeters.
    kind:str
    mask:str
    size:float
    helm:int
    arms:int
    panels:str
    rune:str
    motion:int
    color:str
    flesh:str='853f26'
    hair:str='27131b'
    @property
    def i(self):return ROSTER.index(self)+22
    @property
    def key(self):return self.name.lower()
    @property
    def parts(self):
        n=self.key
        return [f'deck_{n}']+[f'{n}_{p}' for p in PARTS[1:-2]]+[n,f'suit_pilot_{self.i:02}']
    @property
    def lamp(self):return self.color.split()[-1]
    @property
    def skin(self):
        def blend(a,b,w):
            return bytes(round(v*(1-w)+q*w) for v,q in zip(bytes.fromhex(a),bytes.fromhex(b))).hex()
        return {'skin':self.flesh,'line':blend(self.flesh,'301637',.44),
          'blush':blend(self.flesh,'b54953',.55),'hair':self.hair,
          'lock':blend(self.hair,'ecd1bd',.18),'nose':blend(self.flesh,'f6dec5',.16),
          'iris':'9c6338' if self.kind=='pilot' else '189c91'}
    @property
    def colors(self):
        return dict(zip(('shell','ridge','shade','flare','trim','lamp'),self.color.split()),
            **self.skin,hollow='0b1120',joint='1c2332',iron='434b57',cable='292337',
            chrome='a5b4bc',ivory='e6dfd1',bronze='986338',star='fff3ce',glass='14313f')
ROSTER=[
 # Base enamel, highlight, undercoat, secondary panel, metal trim, signal.
 Pilot('Ziva','Crosswind','pilot','sun',.96,0,0,'wheel','shears',0,
  'b54124 f58b32 402133 128796 f3c26c 75fff8','b76c42','7d3423'),
 Pilot('Garr','Pile driver','robot','smith',1.15,1,1,'kiln','hammer',1,
  '714053 c54131 331d2a 665a49 e2b15f ff9951'),
 Pilot('Ione','Blue mercy','alien','siren',.89,2,2,'fins','spring',2,
  '217a98 52cad0 143448 805991 d3ddea 9affdb','57aeb9','172c56'),
 Pilot('Hexa','Hexcast','robot','beehive',.93,3,3,'prism','hive',3,
  'ae7616 f0be2b 583431 885193 e0d0a0 ffe866'),
 Pilot('Omar','Brinehook','pilot','diver',1.09,4,4,'pressure','anchor',4,
  '197469 66aa84 122f44 d46723 dfaa6b 88fcde','78422b','271a20'),
 Pilot('Seya','Gale crown','alien','falcon',.94,5,5,'feather','wind',5,
  '973a51 e16e51 352d51 387a96 e2c784 fdd69d','c1a37f','6b2536'),
 Pilot('Nox','Blackout','robot','jackal',1.02,6,6,'blades','fang',6,
  '302950 68438b 17132d b51e57 a593a6 ff508a'),
 Pilot('Tycho','Rivet gun','pilot','mechanic',1.05,7,7,'rifle','shot',7,
  '6b8069 9ea86f 262e38 913222 dda564 ffad41','c98c60','725848'),
 Pilot('Oona','Stillwater','alien','nautilus',.95,8,2,'shell','spiral',8,
  '394699 835dc7 251e46 198494 e3b3a6 cfc6ff','cb7063','70374e'),
 Pilot('Brax','Crash rail','robot','bull',1.18,9,1,'kiln','anvil',1,
  '8f251f d45133 41282a dca348 999da9 ff7e38'),
 Pilot('Tala','Frostwire','pilot','braid',.93,0,3,'fork','coil',4,
  '2877ae 6daac5 263054 a4384e d1ddde 7aeaff','874b35','1d1825'),
 Pilot('Orin','Moon twins','robot','shogun',1.05,5,6,'blades','saber',0,
  '265258 5b978f 152232 932745 dca655 7ffbfa'),
 Pilot('Vexa','Glasshouse','alien','crystal',.92,2,4,'prism','gem',2,
  '76448f b991d6 36214b 317489 ebc2a0 ffaade','9870bf','41326e'),
 Pilot('Ulix','Needler','robot','beak',.86,3,5,'feather','fly',3,
  '127567 45c196 17314d c14759 e7cb75 9bfd84'),
 Pilot('Zeno','Dead reckon','pilot','veteran',1.04,7,7,'rifle','sight',7,
  '3c4777 717faf 17273c b35437 c5b5a4 ff9668','a7603e','b9b4a4'),
 Pilot('Amra','Flashfall','pilot','flare',.98,6,0,'jet','comet',5,
  'a22e52 e3515b 42182a babfb2 cca25d ffd349','dfa46f','31203b'),
 Pilot('Ivo','Wake mines','robot','dredge',1.06,4,4,'pressure','mine',9,
  '467a45 83b55c 193f36 cd7629 f3bb66 c4ff71'),
 Pilot('Reko','Fang mist','alien','gecko',1.,6,3,'fins','claw',6,
  '1a7968 74b450 1b303a 934657 bea765 9dff7e','82a56b','395c46'),
 Pilot('Opia','Suncatch','pilot','lotus',.95,8,2,'wheel','sun',8,
  'a35844 c88b43 55302d d9cab1 eac080 ffea84','8a4731','221929'),
 Pilot('Wren','Pierce sky','robot','angel',.97,5,5,'feather','lance',7,
  '929990 d4dabf 2b3d48 286b99 e3b864 6fe6ff'),
 Pilot('Neve','Frost wheel','pilot','ice',.91,0,0,'fork','sleet',0,
  '517ca1 b5d1e3 233358 754d88 d6b986 aeeafa','deb08e','c6b190'),
 Pilot('Doro','Bore line','robot','mole',1.14,4,1,'jet','drill',9,
  'ae5120 e49837 46282b 2e6672 e0d8a8 ffe877'),
 Pilot('Suko','Red tide','alien','squid',1.,8,6,'shell','wave',4,
  '7c214d ce3b68 402143 426890 ceb693 ff8298','cf6867','86295a'),
 Pilot('Jada','Wind relay','pilot','racer',.96,7,3,'jet','kite',3,
  '166985 3dacc8 11354c d58342 e4b760 7afffa','794035','241526'),
 Pilot('Voss','Hot mirror','robot','scope',1.02,3,7,'rifle','split',7,
  '733041 b0434f 211d34 8e944d e8b080 ff7359'),
 Pilot('Myra','Crownflare','alien','queen',.99,2,5,'blades','bloom',2,
  '56317e 925fc3 2c2242 b44858 e3a95e f8b6ff','9f75b9','372545')]
assert len(ROSTER)==26
assert len(set(p.name for p in ROSTER))==len(set(p.power for p in ROSTER))==len(set(p.rune for p in ROSTER))==26
assert len(set(f for p in ROSTER for f in p.parts))==26*21
assert all(len(p.color.split())==6 for p in ROSTER)
if __name__=='__main__':
    f=ROOT/'Source/Flux/OperatorRig.inl'
    s='// Generated by Art/OperatorRoster.py\n'
    poses=[]
    for p in ROSTER:
        poses.append(f'    {{{p.size:.3f},{p.motion},{p.helm},{p.arms}}}, // {p.i} {p.name} {p.power}')
    f.parent.mkdir(parents=True,exist_ok=True)
    f.write_text(s+'\n'.join(poses)+'\n',encoding='ascii')
    print('OperatorRoster PASS',len(ROSTER),'pilots',sum(len(p.parts) for p in ROSTER),'pieces')
