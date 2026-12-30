// One class per group. Body, Quick, Signature, Chain, Bridge, Apex.
// Delays, status durations and knockback distances use tenths. Resource
// percentages and raw mana have whole-number precision. See FGrant::Award.

// Gunner. Keep firing, empty the chamber or use a reload to breach cover.
{
 {"Belt drive","Hold fire through the rush. Critical hits feed the belt.",{
   Body("Flywheel",S::Rate,3,6),
   Quick("Loose links",W::Crit,G::Ammo,7,13,48),
   Signature("Spare drum",S::Life,8,17),
   Chain("Belt splice",W::Reload,W::Kill,G::Class,10,18,75),
   Bridge("Shrouded feed",W::Start,G::Ammo,28,S::Accuracy,10),
   Apex("Iron torrent",W::Shot,G::Ammo,9,G::Guard,7,26)}},
 {"Heat sink","Vent on a reload, then use Nova to clear the lane.",{
   Body("Pressure valve",S::Armor,2,4),
   Quick("Hot brass",W::Reload,G::Nova,7,13,45),
   Signature("Boiler jacket",S::Power,9,20),
   Chain("Scalding cloud",W::Reload,W::Nova,G::Burn,18,32,70),
   Bridge("Blowdown",W::Finish,G::Impulse,28,S::Gun,6),
   Apex("Furnace door",W::Reload,G::Damage,68,G::Burn,29,34)}},
 {"Breach team","Advance behind a backstop and punch through a crowd.",{
   Body("Link runner",S::Speed,3,6),
   Quick("Hard entry",W::Dash,G::Guard,6,12,62),
   Signature("Fresh barrel",S::Haste,6,13),
   Chain("Takedown pin",W::Melee,W::Shot,G::Dash,6,13,62),
   Bridge("Drum shield",W::Start,G::Barrier,11,S::Strike,11),
   Apex("Walking fire",W::Kill,G::Dash,12,G::HP,5,28)}}
},
// Medic. Trade a fixed recovery position for an offensive or mobile build.
{
 {"Field surgeon","Turn accurate fire into more frequent emergency heals.",{
   Body("Micro optics",S::Accuracy,6,11),
   Quick("Suture",W::Crit,G::Heal,8,15,52),
   Signature("Steady pulse",S::Power,9,18),
   Chain("Second opinion",W::Heal,W::Crit,G::Guard,10,18,75),
   Bridge("Triage tent",W::Start,G::Barrier,13,S::Armor,5),
   Apex("Vital signs",W::Shot,G::HP,4,G::Heal,8,28)}},
 {"Redoubt","Hold the hospital under fire. Return hits with cold.",{
   Body("Cabinet wall",S::Armor,2,5),
   Quick("Sterile room",W::Hurt,G::Chill,11,22,55),
   Signature("Long shift",S::Life,9,18),
   Chain("Tight dressing",W::Hurt,W::Reload,G::HP,4,9,80),
   Bridge("Night watch",W::Finish,G::Guard,18,S::Rate,7),
   Apex("Cold compress",W::Hurt,G::Stun,8,G::Guard,13,36)}},
 {"First responder","Move between allies. Pet assists open a rescue path.",{
   Body("Running call",S::Speed,3,7),
   Quick("Distress flare",W::Dash,G::Pet,7,12,50),
   Signature("Standby crew",S::Haste,6,13),
   Chain("Air corridor",W::Assist,W::Dash,G::Barrier,8,15,90),
   Bridge("Recovery van",W::Finish,G::Dash,14,S::Speed,6),
   Apex("Evacuation",W::Assist,G::Impulse,32,G::HP,9,42)}}
},
// Arcanist. One branch per source of spell sustain.
{
 {"Counterspell","Cut spell waits with gunfire and absorb bolts on cast.",{
   Body("Runic sights",S::Gun,3,6),
   Quick("Cross script",W::Shot,G::Spell,3,6,38),
   Signature("Long refrain",S::Life,7,16),
   Chain("Answering ink",W::Cast,W::Crit,G::Mana,7,14,55),
   Bridge("Opening glyph",W::Start,G::Spell,12,S::Rate,6),
   Apex("Return address",W::Cast,G::Barrier,11,G::Ammo,17,29)}},
 {"Nova choir","Weave blasts between casts and end on a shock wave.",{
   Body("Sight reader",S::Accuracy,5,10),
   Quick("Plucked string",W::Cast,G::Nova,9,16,50),
   Signature("Louder answer",S::Power,10,21),
   Chain("False cadence",W::Nova,W::Cast,G::Class,11,19,76),
   Bridge("Final note",W::Finish,G::Damage,52,S::Gun,6),
   Apex("Resonator",W::Nova,G::Spell,20,G::Arc,38,33)}},
 {"Wellspring","Trade movement and spell kills for a deeper mana pool.",{
   Body("Gossamer step",S::Speed,3,6),
   Quick("Loose pages",W::Dash,G::Mana,5,11,55),
   Signature("Rapid recital",S::Haste,6,13),
   Chain("Harvest rite",W::Cast,W::Kill,G::Spell,6,12,66),
   Bridge("Deep breath",W::Start,G::Mana,21,S::Armor,6),
   Apex("Overflow",W::Kill,G::Mana,12,G::Dash,9,27)}}
},
// Paladin. Retaliation, protection, or a close-range offensive vow.
{
 {"Oathkeeper","Block incoming fire, then punish attackers at arm's length.",{
   Body("Tempered oath",S::Armor,2,5),
   Quick("Knock at dusk",W::Hurt,G::Guard,7,12,55),
   Signature("Hold vigil",S::Life,8,18),
   Chain("Answer steel",W::Hurt,W::Melee,G::Damage,28,55,72),
   Bridge("Castle gate",W::Start,G::Heal,24,S::Strike,10),
   Apex("Rebuke",W::Hurt,G::Damage,59,G::Stun,7,28)}},
 {"Beacon guard","Use healing and companion aid to protect each advance.",{
   Body("Procession",S::Speed,3,6),
   Quick("Field prayer",W::Assist,G::Heal,9,17,58),
   Signature("Matins",S::Haste,6,14),
   Chain("Litany",W::Heal,W::Shot,G::Pet,13,23,80),
   Bridge("Homeward light",W::Finish,G::HP,9,S::Accuracy,12),
   Apex("Mantle of dawn",W::Heal,G::Guard,24,G::Hero,26,44)}},
 {"Sun hammer","Charge through the front line and smite with melee.",{
   Body("War mallet",S::Strike,5,11),
   Quick("Thurible",W::Melee,G::Burn,12,21,51),
   Signature("Noon bell",S::Power,10,20),
   Chain("Gold sparks",W::Dash,W::Melee,G::Nova,11,22,70),
   Bridge("Judgment",W::Finish,G::Burn,34,S::Speed,7),
   Apex("Radiant lash",W::Melee,G::Damage,52,G::HP,5,26)}}
},
// Sorcerer. Match casting style to the heat, frost and lightning spokes.
{
 {"Ember spoke","Spend mana to ignite nearby enemies before firing.",{
   Body("Flame tongue",S::Gun,3,6),
   Quick("Hot thumb",W::Cast,G::Ammo,9,18,56),
   Signature("Flare wheel",S::Power,9,19),
   Chain("Ash to glass",W::Cast,W::Shot,G::Burn,16,27,61),
   Bridge("Pilot light",W::Start,G::Mana,18,S::Rate,6),
   Apex("Fire carousel",W::Cast,G::Burn,34,G::Damage,57,31)}},
 {"Rime spoke","Evade at casting range to trap enemies in the cold.",{
   Body("Ice scales",S::Armor,2,4),
   Quick("Blue wake",W::Cast,G::Chill,13,24,49),
   Signature("Frozen hour",S::Life,8,17),
   Chain("Meltwater",W::Crit,W::Cast,G::HP,4,7,83),
   Bridge("Rime plate",W::Finish,G::Guard,17,S::Accuracy,12),
   Apex("Snow globe",W::Dash,G::Stun,9,G::Spell,12,32)}},
 {"Spark spoke","Discharge Nova, then cycle spells with precision hits.",{
   Body("Live sights",S::Accuracy,5,10),
   Quick("Touch arc",W::Crit,G::Mana,4,9,39),
   Signature("Slip ring",S::Haste,5,12),
   Chain("Two terminals",W::Nova,W::Cast,G::Arc,20,40,73),
   Bridge("Overcharge",W::Start,G::Nova,24,S::Gun,6),
   Apex("Thunderwheel",W::Crit,G::Arc,30,G::Spell,9,26)}}
},
// Fighter. Opening a gap, keeping the rhythm or anchoring a single point.
{
 {"Shield breaker","Rush in and send the front rank flying.",{
   Body("Weighted hilt",S::Strike,6,12),
   Quick("Shoulder check",W::Dash,G::Impulse,13,24,56),
   Signature("Broad blade",S::Power,9,19),
   Chain("Guard break",W::Melee,W::Shot,G::Stun,5,9,64),
   Bridge("Front rank",W::Start,G::Guard,14,S::Speed,7),
   Apex("Line splitter",W::Melee,G::Damage,47,G::Impulse,22,28)}},
 {"Double drill","Shoot, strike and reload without dropping tempo.",{
   Body("Quick cycle",S::Rate,3,6),
   Quick("Sleeve ammo",W::Melee,G::Ammo,11,21,46),
   Signature("Sparring hours",S::Life,9,18),
   Chain("Repetition",W::Shot,W::Melee,G::Class,8,16,61),
   Bridge("On the march",W::Finish,G::Ammo,24,S::Strike,12),
   Apex("Bayonet drill",W::Shot,G::Dash,8,G::Damage,30,24)}},
 {"Stone stance","Stay in close. Counter incoming hits to earn protection.",{
   Body("Gorget",S::Armor,2,5),
   Quick("Dent and ding",W::Hurt,G::Ammo,9,17,50),
   Signature("Stand ready",S::Haste,6,12),
   Chain("Cold steel",W::Hurt,W::Melee,G::Barrier,8,14,75),
   Bridge("Rear guard",W::Finish,G::Heal,24,S::Armor,5),
   Apex("Last bastion",W::Hurt,G::Guard,16,G::Ammo,14,34)}}
},
// Rogue. Ambush, extraction or a blade-and-spell hybrid.
{
 {"Night sight","Open with a precise shot and set up the next ambush.",{
   Body("Quiet bore",S::Accuracy,6,12),
   Quick("Dead letter",W::Crit,G::Class,6,11,50),
   Signature("Heavy shadow",S::Power,10,22),
   Chain("Second chamber",W::Crit,W::Kill,G::Ammo,17,28,76),
   Bridge("Dark adapt",W::Start,G::Ammo,25,S::Gun,8),
   Apex("Black powder",W::Crit,G::Hero,20,G::Barrier,13,31)}},
 {"Escape artist","Protect your exit with stuns and a second evade.",{
   Body("Felt soles",S::Speed,3,6),
   Quick("Caltrops",W::Dash,G::Stun,3,6,55),
   Signature("Long blackout",S::Life,8,19),
   Chain("Loose knot",W::Hurt,W::Dash,G::HP,4,8,72),
   Bridge("Smoke screen",W::Finish,G::Barrier,15,S::Speed,7),
   Apex("False trail",W::Dash,G::Chill,33,G::Dash,16,25)}},
 {"Veil knife","Cast first. Break cover with a charged blade.",{
   Body("Hidden tooth",S::Strike,6,12),
   Quick("Poison well",W::Melee,G::Mana,6,12,50),
   Signature("Dusk falls",S::Haste,6,14),
   Chain("Steel spell",W::Cast,W::Melee,G::Spell,7,15,73),
   Bridge("Shadow cloak",W::Start,G::Guard,12,S::Strike,12),
   Apex("Night bloom",W::Melee,G::Burn,36,G::Damage,65,33)}}
},
// Berserker. Sustain through kills, blast outward, or stay in pursuit.
{
 {"Red harvest","Commit to the pack. Kills pay back health and shield.",{
   Body("Heavy haft",S::Strike,6,12),
   Quick("Leech",W::Kill,G::HP,3,6,47),
   Signature("Extra breath",S::Life,8,16),
   Chain("Grit teeth",W::Hurt,W::Kill,G::Guard,9,18,74),
   Bridge("Aftercare",W::Finish,G::HP,8,S::Speed,6),
   Apex("Ravenous",W::Kill,G::HP,7,G::Stun,6,27)}},
 {"Powder keg","Draw fire, then answer with Nova and burning strikes.",{
   Body("Boar hide",S::Armor,2,5),
   Quick("Rattle cage",W::Hurt,G::Nova,8,15,59),
   Signature("Ruin maker",S::Power,10,20),
   Chain("Red dust",W::Nova,W::Melee,G::Burn,17,32,71),
   Bridge("War cry",W::Start,G::Impulse,21,S::Gun,7),
   Apex("Outrage",W::Hurt,G::Damage,56,G::Arc,24,31)}},
 {"Pursuit","Close the next gap as soon as a target falls.",{
   Body("Long stride",S::Speed,3,7),
   Quick("Eager feet",W::Melee,G::Dash,4,9,45),
   Signature("Short fuse",S::Haste,6,12),
   Chain("Run them down",W::Dash,W::Kill,G::Class,10,19,77),
   Bridge("First blood",W::Start,G::HP,7,S::Strike,12),
   Apex("Wild stride",W::Dash,G::Damage,42,G::Guard,13,26)}}
},
// Warlock. Feed linked targets with mana, life drain or a slow contagion.
{
 {"Blood pact","Turn pain into mana. Cast under fire to regain health.",{
   Body("Scar tissue",S::Armor,2,5),
   Quick("Cut palm",W::Hurt,G::Mana,7,13,52),
   Signature("Deep wound",S::Power,9,20),
   Chain("Debt collector",W::Hurt,W::Cast,G::HP,4,9,76),
   Bridge("Blood bond",W::Start,G::Guard,15,S::Armor,5),
   Apex("Sanguine knot",W::Cast,G::HP,6,G::Damage,41,31)}},
 {"Marionette","Pull the strings with a mix of pet and firearm hits.",{
   Body("Threaded bore",S::Accuracy,5,11),
   Quick("Spool",W::Shot,G::Pet,5,10,48),
   Signature("Long strings",S::Life,8,19),
   Chain("Hand over hand",W::Assist,W::Crit,G::Hero,13,23,67),
   Bridge("Curtain call",W::Finish,G::Class,21,S::Gun,7),
   Apex("Master's hand",W::Assist,G::Spell,17,G::Ammo,23,33)}},
 {"Blight","Spread disease up close. Kills prime the next curse.",{
   Body("Fever blade",S::Strike,6,12),
   Quick("Ailing host",W::Kill,G::Class,6,12,53),
   Signature("Relapse",S::Haste,6,14),
   Chain("Fever chills",W::Cast,W::Melee,G::Chill,19,33,67),
   Bridge("Plague carrier",W::Start,G::Burn,28,S::Speed,7),
   Apex("Red fever",W::Melee,G::Arc,26,G::Burn,31,27)}}
},
// Necromancer. Build a firing line, defend the perimeter or spend kills.
{
 {"Honor guard","Keep shooting alongside your pet and risen gunners.",{
   Body("Rifle salute",S::Rate,3,6),
   Quick("Old comrades",W::Assist,G::Ammo,12,21,55),
   Signature("Last patrol",S::Life,9,19),
   Chain("Roll call",W::Reload,W::Assist,G::Class,12,21,71),
   Bridge("Reveille",W::Start,G::Pet,23,S::Accuracy,10),
   Apex("Firing squad",W::Crit,G::Ammo,12,G::Pet,11,28)}},
 {"Ossuary","Build a shelter of bone. Repel enemies at close range.",{
   Body("Bone weave",S::Armor,2,5),
   Quick("Rib cage",W::Kill,G::Guard,6,12,47),
   Signature("Ivory ward",S::Power,10,20),
   Chain("Pale gate",W::Hurt,W::Nova,G::Barrier,9,16,82),
   Bridge("Tombstone",W::Finish,G::Stun,11,S::Armor,5),
   Apex("Broken bones",W::Hurt,G::Damage,54,G::Impulse,24,32)}},
 {"Grave robbing","Trade last hits for mana and faster spell recovery.",{
   Body("Quick shovel",S::Speed,3,7),
   Quick("Soul tithe",W::Kill,G::Mana,5,11,43),
   Signature("Grave shift",S::Haste,6,13),
   Chain("Unearthed",W::Kill,W::Cast,G::Hero,11,22,73),
   Bridge("Afterlife",W::Finish,G::Spell,18,S::Gun,7),
   Apex("Life for life",W::Kill,G::HP,5,G::Spell,10,26)}}
},
// Ranger. Deliberate long shots, partner pursuit or tactical withdrawals.
{
 {"Glass ridge","Aim for critical hits to keep the mark in play.",{
   Body("Sight picture",S::Accuracy,6,12),
   Quick("Wind reading",W::Crit,G::Guard,6,11,43),
   Signature("True bearing",S::Power,10,22),
   Chain("One clean shot",W::Reload,W::Crit,G::Class,11,20,70),
   Bridge("Vantage",W::Start,G::Guard,14,S::Gun,8),
   Apex("Clear horizon",W::Crit,G::Barrier,10,G::Hero,16,30)}},
 {"Tracker","Run down successive marks with your companion.",{
   Body("Soft tread",S::Speed,3,7),
   Quick("Blood scent",W::Kill,G::Pet,9,16,53),
   Signature("Long trail",S::Life,8,18),
   Chain("Hand signal",W::Assist,W::Shot,G::Dash,7,14,64),
   Bridge("Fresh prints",W::Finish,G::Pet,18,S::Rate,7),
   Apex("Bay and chase",W::Kill,G::Dash,10,G::Ammo,16,27)}},
 {"Tripwire","Slow the pack, evade and shoot from safety.",{
   Body("Briar coat",S::Armor,2,4),
   Quick("Snare loop",W::Reload,G::Chill,14,24,57),
   Signature("Second look",S::Haste,6,13),
   Chain("Slip knot",W::Dash,W::Shot,G::Impulse,15,29,63),
   Bridge("Ice pit",W::Start,G::Chill,32,S::Speed,6),
   Apex("False path",W::Dash,G::Stun,9,G::Guard,14,31)}}
},
// Engineer. Synchronize reloads, reinforce the turret or charge a capacitor.
{
 {"Fire control","Time reloads with pet assists and turret volleys.",{
   Body("Traverse",S::Rate,3,6),
   Quick("Relay pin",W::Reload,G::Pet,7,14,46),
   Signature("Double charge",S::Power,10,21),
   Chain("Coaxial mount",W::Assist,W::Reload,G::Hero,13,24,68),
   Bridge("Ready rack",W::Start,G::Hero,19,S::Gun,7),
   Apex("Flechette",W::Reload,G::Barrier,12,G::Pet,17,31)}},
 {"Fortification","Hunker down, absorb fire and protect your reloads.",{
   Body("Flak apron",S::Armor,2,5),
   Quick("Patch kit",W::Hurt,G::Heal,7,15,57),
   Signature("Endurance test",S::Life,9,19),
   Chain("Rolling shutter",W::Hurt,W::Reload,G::Barrier,8,15,78),
   Bridge("Welding mask",W::Finish,G::Guard,19,S::Armor,5),
   Apex("Bunker crew",W::Hurt,G::Ammo,19,G::HP,5,32)}},
 {"Capacitor","Use Nova and cast spells to clear the turret base.",{
   Body("Copper mesh",S::Accuracy,6,11),
   Quick("Stored charge",W::Reload,G::Mana,6,12,48),
   Signature("Quick assembly",S::Haste,6,14),
   Chain("Charge dump",W::Cast,W::Nova,G::Arc,20,36,74),
   Bridge("Transformer",W::Start,G::Nova,25,S::Rate,7),
   Apex("Overvoltage",W::Nova,G::Damage,70,G::Spell,20,38)}}
},
// Gunslinger. A sweeping volley, a precision opener or a fast escape.
{
 {"Crossfire","Sweep an arc. Rapid hits replenish your magazine.",{
   Body("Hair trigger",S::Rate,3,7),
   Quick("Spare rounds",W::Shot,G::Ammo,5,11,45),
   Signature("Long draw",S::Life,9,20),
   Chain("Fan the hammer",W::Kill,W::Shot,G::Class,9,16,69),
   Bridge("Good measure",W::Finish,G::Ammo,30,S::Gun,7),
   Apex("Two hands",W::Shot,G::Guard,13,G::Ammo,15,24)}},
 {"Showdown","Spot a weak point. Save your best shot for the draw.",{
   Body("Brass bead",S::Accuracy,6,12),
   Quick("Calling card",W::Crit,G::Hero,7,14,53),
   Signature("Heavy grain",S::Power,11,22),
   Chain("No warning",W::Hero,W::Crit,G::Barrier,11,18,80),
   Bridge("Narrow eyes",W::Start,G::Barrier,11,S::Accuracy,10),
   Apex("Silver dollar",W::Crit,G::Class,22,G::HP,8,31)}},
 {"Dust devil","Evade to reload by magic and sweep the street clean.",{
   Body("Spurred boots",S::Speed,3,6),
   Quick("Speed loader",W::Dash,G::Ammo,10,19,53),
   Signature("Sundial",S::Haste,7,14),
   Chain("Quick draw",W::Dash,W::Kill,G::Nova,13,23,75),
   Bridge("Dust cloud",W::Finish,G::Impulse,30,S::Speed,7),
   Apex("High step",W::Dash,G::Dash,16,G::Stun,10,27)}}
},
// Druid. Heal in the grove, scatter thorns or hunt around its edge.
{
 {"Orchard","Pair healing with spell casts to tend a green refuge.",{
   Body("Thick bark",S::Armor,2,5),
   Quick("Sweet sap",W::Heal,G::Mana,9,18,62),
   Signature("Deep roots",S::Life,9,19),
   Chain("Fruit season",W::Heal,W::Cast,G::Guard,12,21,82),
   Bridge("Late harvest",W::Finish,G::HP,10,S::Armor,5),
   Apex("Spring rain",W::Cast,G::Heal,19,G::Barrier,11,33)}},
 {"Thorn wall","Step in front of the patch and punish incoming hits.",{
   Body("Ironwood",S::Strike,5,11),
   Quick("Burrs",W::Hurt,G::Damage,19,37,56),
   Signature("Taproot",S::Power,10,21),
   Chain("Blackthorn",W::Melee,W::Hurt,G::Nova,12,24,66),
   Bridge("Sudden growth",W::Start,G::Stun,10,S::Strike,12),
   Apex("Bramble whip",W::Melee,G::Damage,48,G::Chill,26,30)}},
 {"Wild garden","Chase down stragglers. Your pet covers the retreat.",{
   Body("Foxpath",S::Speed,3,7),
   Quick("Birdsong",W::Assist,G::Dash,5,9,48),
   Signature("Early bloom",S::Haste,6,13),
   Chain("Seed trail",W::Kill,W::Dash,G::HP,4,8,73),
   Bridge("Leaf cover",W::Finish,G::Barrier,16,S::Rate,6),
   Apex("Wild growth",W::Assist,G::Dash,14,G::Class,18,35)}}
},
// Monk. Commitment and escape, rhythmic strikes or meditative casting.
{
 {"Mountain path","Draw attacks. Evade the pack for a stronger return.",{
   Body("Granite skin",S::Armor,2,5),
   Quick("Low center",W::Hurt,G::Dash,4,9,47),
   Signature("Long climb",S::Life,8,17),
   Chain("Hold your form",W::Hurt,W::Dash,G::Guard,10,19,71),
   Bridge("Summit",W::Finish,G::Stun,11,S::Speed,6),
   Apex("Empty gate",W::Dash,G::Barrier,12,G::Damage,39,29)}},
 {"Iron palm","Trade evasions for close hits and a stronger wave.",{
   Body("Wrapped fists",S::Strike,6,12),
   Quick("Breath strike",W::Melee,G::Nova,7,14,47),
   Signature("Stone chisel",S::Power,10,22),
   Chain("Step inside",W::Dash,W::Melee,G::Class,10,18,69),
   Bridge("Horse stance",W::Start,G::Dash,14,S::Strike,12),
   Apex("Open palm",W::Melee,G::Stun,7,G::Dash,11,26)}},
 {"River steps","Flow from spell to evade. Cast again with each blow.",{
   Body("Swift water",S::Speed,3,7),
   Quick("River bend",W::Melee,G::Spell,4,8,45),
   Signature("Still mind",S::Haste,6,14),
   Chain("Lotus pond",W::Cast,W::Dash,G::Mana,8,16,67),
   Bridge("Calm surface",W::Finish,G::Mana,23,S::Armor,5),
   Apex("Breaking wave",W::Cast,G::Impulse,26,G::Hero,20,33)}}
},
// Bard. Follow the pulse with rifles, spells or companion support.
{
 {"Marching band","Keep the beat with gunfire and move between reloads.",{
   Body("Metronome",S::Rate,3,6),
   Quick("Snare roll",W::Shot,G::Dash,3,6,44),
   Signature("Overtone",S::Power,10,21),
   Chain("Downbeat",W::Reload,W::Dash,G::Ammo,16,28,64),
   Bridge("Drum major",W::Start,G::Ammo,26,S::Speed,7),
   Apex("Double time",W::Shot,G::Hero,12,G::Ammo,12,27)}},
 {"Aria","Time spells between bursts of Nova and hero power.",{
   Body("Clear pitch",S::Accuracy,5,11),
   Quick("Prelude",W::Hero,G::Mana,11,21,68),
   Signature("Sostenuto",S::Life,9,18),
   Chain("Counterpoint",W::Cast,W::Nova,G::Spell,9,16,81),
   Bridge("Finale",W::Finish,G::Arc,40,S::Gun,6),
   Apex("Glass soprano",W::Cast,G::Mana,11,G::Stun,8,30)}},
 {"Duet","Bring in your pet for a healing refrain.",{
   Body("Concert dress",S::Armor,2,4),
   Quick("Call and answer",W::Assist,G::HP,3,7,54),
   Signature("Encore",S::Haste,6,13),
   Chain("In unison",W::Assist,W::Heal,G::Class,13,24,76),
   Bridge("Pick up",W::Start,G::Pet,22,S::Rate,7),
   Apex("Close harmony",W::Assist,G::Barrier,13,G::Mana,17,36)}}
},
// Chronomancer. Delay damage, shorten combat timers or rewind a retreat.
{
 {"Hourglass","Line up hits as time slows. Aim for a big release.",{
   Body("Fine grains",S::Gun,3,6),
   Quick("Sands of time",W::Shot,G::Chill,11,21,58),
   Signature("Stored moment",S::Power,10,22),
   Chain("Glass neck",W::Cast,W::Crit,G::Ammo,14,26,70),
   Bridge("Zero hour",W::Finish,G::Damage,59,S::Accuracy,12),
   Apex("Time fracture",W::Crit,G::Ammo,17,G::Arc,25,27)}},
 {"Clockwork","Fit more spells, hero powers and blasts in one cycle.",{
   Body("Escapement",S::Rate,3,6),
   Quick("Tick",W::Cast,G::Hero,8,15,55),
   Signature("Fast forward",S::Haste,7,15),
   Chain("Tock",W::Hero,W::Cast,G::Nova,15,29,80),
   Bridge("Alarm",W::Start,G::Hero,22,S::Rate,7),
   Apex("Time skip",W::Cast,G::Class,17,G::Spell,10,29)}},
 {"Second chance","Rewind a bad hit with a heal or a well-timed evade.",{
   Body("Pendulum",S::Speed,3,7),
   Quick("Snooze",W::Hurt,G::Class,6,11,53),
   Signature("Stolen second",S::Life,9,19),
   Chain("Yesterday",W::Hurt,W::Heal,G::Barrier,10,18,76),
   Bridge("Rewind",W::Finish,G::Dash,17,S::Armor,6),
   Apex("Missing frame",W::Dash,G::HP,6,G::Chill,27,31)}}
},
// Beastmaster. Follow a hunt, lead a close charge or call a familiar.
{
 {"Hunt whistle","Pair your pet's attacks with a steady rifle volley.",{
   Body("Trail sight",S::Accuracy,5,11),
   Quick("Recall",W::Crit,G::Pet,7,13,47),
   Signature("Pack alpha",S::Power,10,20),
   Chain("Follow through",W::Assist,W::Shot,G::Ammo,15,27,66),
   Bridge("Signal flare",W::Start,G::Pet,21,S::Gun,8),
   Apex("Wild volley",W::Shot,G::Pet,12,G::Ammo,10,25)}},
 {"Claws","Fight in the pack. Pets keep your close charge alive.",{
   Body("Fang necklace",S::Strike,6,12),
   Quick("Blood trail",W::Melee,G::Pet,8,13,49),
   Signature("Endless hunt",S::Life,8,18),
   Chain("Pack shelter",W::Assist,W::Melee,G::Guard,10,19,74),
   Bridge("Back to back",W::Finish,G::Barrier,17,S::Strike,11),
   Apex("Frenzied bite",W::Assist,G::HP,7,G::Damage,62,37)}},
 {"Familiar","Alternate pet attacks and spells to refill mana.",{
   Body("Woven collar",S::Armor,2,5),
   Quick("Mystic bond",W::Assist,G::Mana,7,14,57),
   Signature("Whispered call",S::Haste,6,13),
   Chain("Spirit guide",W::Cast,W::Assist,G::Spell,8,15,65),
   Bridge("Lend a paw",W::Start,G::Mana,22,S::Speed,7),
   Apex("Twin souls",W::Cast,G::Pet,18,G::Arc,29,32)}}
},
// Duelist. Parry, sidestep for an aimed counter or throw down a gauntlet.
{
 {"Riposte","Take the first hit. Counter in reach of your blade.",{
   Body("Basket hilt",S::Strike,6,12),
   Quick("Gauntlet",W::Hurt,G::Hero,8,14,59),
   Signature("Steel point",S::Power,10,21),
   Chain("Return cut",W::Hurt,W::Melee,G::Class,10,20,70),
   Bridge("Salute",W::Start,G::Hero,18,S::Strike,12),
   Apex("Blood price",W::Melee,G::HP,6,G::Hero,16,29)}},
 {"Sidestep","Evade to line up a decisive countershot.",{
   Body("Fencer's eye",S::Accuracy,6,12),
   Quick("Cross step",W::Crit,G::Dash,4,8,42),
   Signature("Turn of heel",S::Haste,6,13),
   Chain("Stop thrust",W::Dash,W::Crit,G::Barrier,8,14,75),
   Bridge("False opening",W::Finish,G::Dash,16,S::Gun,8),
   Apex("Pistol salute",W::Crit,G::Ammo,22,G::Dash,10,28)}},
 {"Honor code","Hold your ground even when the pack interferes.",{
   Body("Steel jacket",S::Armor,2,5),
   Quick("Stand aside",W::Reload,G::Impulse,14,24,52),
   Signature("Extra round",S::Life,8,18),
   Chain("No quarter",W::Melee,W::Kill,G::Heal,13,24,76),
   Bridge("Last word",W::Finish,G::Damage,54,S::Armor,5),
   Apex("Ring of honor",W::Hurt,G::Stun,8,G::Impulse,27,33)}}
},
// Stormcaller. Route charge through gunfire, movement or a pair of spells.
{
 {"Lightning rod","Shoot charged enemies, then close for a live strike.",{
   Body("Wire wrap",S::Strike,5,11),
   Quick("Live contact",W::Melee,G::Arc,14,27,50),
   Signature("High voltage",S::Power,10,21),
   Chain("Charge carrier",W::Shot,W::Melee,G::Guard,9,18,68),
   Bridge("Earthing",W::Start,G::Arc,32,S::Strike,12),
   Apex("Thunderclap",W::Melee,G::Arc,34,G::Damage,49,28)}},
 {"Cloud runner","Dash across the pack to bring the storm with you.",{
   Body("Tailwind",S::Speed,3,7),
   Quick("Rain slick",W::Dash,G::Arc,13,25,54),
   Signature("Storm front",S::Life,8,18),
   Chain("Storm chaser",W::Dash,W::Shot,G::Nova,10,21,72),
   Bridge("Outflow",W::Finish,G::Arc,36,S::Speed,6),
   Apex("Ball lightning",W::Dash,G::Arc,30,G::Spell,12,29)}},
 {"Relay tower","Use accurate bursts to fuel a second wave of spells.",{
   Body("Copper sights",S::Accuracy,5,10),
   Quick("Rectifier",W::Crit,G::Spell,4,8,46),
   Signature("Fast relay",S::Haste,6,14),
   Chain("Closed loop",W::Cast,W::Crit,G::Class,10,19,69),
   Bridge("Battery bank",W::Start,G::Arc,32,S::Rate,7),
   Apex("Forked sky",W::Cast,G::Arc,32,G::Mana,13,32)}}
},
// Pyromancer. Burn down one lane, dive into flames or seed more outbreaks.
{
 {"Fire lane","Keep firing into the flames. Kills pay for more shots.",{
   Body("Hot load",S::Rate,3,6),
   Quick("Ember cache",W::Kill,G::Ammo,10,18,44),
   Signature("Slow burn",S::Life,9,19),
   Chain("Flash point",W::Reload,W::Shot,G::Burn,17,32,63),
   Bridge("Heat haze",W::Start,G::Burn,26,S::Accuracy,12),
   Apex("Firestorm",W::Shot,G::Burn,27,G::Nova,13,29)}},
 {"Salamander","Step into the pack. Incoming blows feed the fire.",{
   Body("Charred scales",S::Armor,2,5),
   Quick("Spit sparks",W::Hurt,G::Burn,13,26,53),
   Signature("White heat",S::Power,10,21),
   Chain("Fire eating",W::Hurt,W::Kill,G::HP,5,9,77),
   Bridge("Smoke veil",W::Finish,G::Barrier,15,S::Armor,5),
   Apex("Backdraft",W::Hurt,G::Burn,37,G::HP,6,33)}},
 {"Wildfire","Carry fire from one group to another with spells.",{
   Body("Wind shift",S::Speed,3,6),
   Quick("Cinder trail",W::Dash,G::Burn,14,26,52),
   Signature("Flint",S::Haste,6,13),
   Chain("Feed the flame",W::Kill,W::Cast,G::Mana,9,17,66),
   Bridge("Fire starter",W::Start,G::Spell,14,S::Gun,7),
   Apex("Ash cloud",W::Kill,G::Burn,31,G::Spell,12,29)}}
},
// Cryomancer. Snipe brittle targets, shatter with melee or defend on ice.
{
 {"Frost sight","Keep frozen targets in your sights and fire again.",{
   Body("Clear lens",S::Accuracy,6,12),
   Quick("Diamond dust",W::Crit,G::Chill,13,25,47),
   Signature("Brittle glass",S::Power,10,21),
   Chain("Glass cutter",W::Cast,W::Shot,G::Ammo,13,25,64),
   Bridge("Blue light",W::Start,G::Barrier,12,S::Gun,8),
   Apex("Mirror shot",W::Shot,G::Spell,8,G::Ammo,12,25)}},
 {"Ice breaker","Freeze enemies as you enter. Swing to break the ice.",{
   Body("Ice pick",S::Strike,6,12),
   Quick("Cracked floor",W::Dash,G::Chill,13,26,52),
   Signature("Black ice",S::Haste,6,14),
   Chain("Skate blade",W::Dash,W::Melee,G::Damage,28,54,70),
   Bridge("Last splinter",W::Finish,G::Damage,52,S::Strike,12),
   Apex("Ice quake",W::Melee,G::Stun,8,G::Damage,50,29)}},
 {"Glacier","Hold a frozen perimeter. Close calls open a shield.",{
   Body("Packed snow",S::Armor,2,5),
   Quick("Frostbite",W::Hurt,G::Spell,5,10,54),
   Signature("Deep freeze",S::Life,9,18),
   Chain("Ice shelter",W::Hurt,W::Cast,G::Guard,10,21,78),
   Bridge("Snowdrift",W::Start,G::Chill,32,S::Armor,5),
   Apex("Winter coat",W::Hurt,G::Barrier,14,G::Chill,28,33)}}
},
// Demolitionist. Route a chase, blast a firing line or survive the breach.
{
 {"Mine layer","Lure the pack across your trail. Trap the survivors.",{
   Body("Quick retreat",S::Speed,3,7),
   Quick("Trip flare",W::Dash,G::Nova,7,14,48),
   Signature("Long fuse",S::Life,9,18),
   Chain("Snare wire",W::Dash,W::Nova,G::Stun,6,11,73),
   Bridge("Perimeter",W::Start,G::Dash,15,S::Armor,5),
   Apex("Blast trail",W::Dash,G::Burn,28,G::Damage,46,29)}},
 {"Artillery","Fire into the blast and reload to prime another.",{
   Body("Rifled shell",S::Gun,3,6),
   Quick("Powder store",W::Reload,G::Class,6,11,51),
   Signature("High yield",S::Power,10,22),
   Chain("Chain reaction",W::Nova,W::Kill,G::Ammo,18,30,73),
   Bridge("Final salvo",W::Finish,G::Nova,25,S::Rate,7),
   Apex("Bombardment",W::Reload,G::Nova,21,G::Damage,63,32)}},
 {"Sapper","Wade through incoming fire. Clear space with melee.",{
   Body("Blast vest",S::Armor,2,5),
   Quick("Crowbar",W::Melee,G::Impulse,13,24,48),
   Signature("Wire cutters",S::Haste,6,14),
   Chain("Safe distance",W::Hurt,W::Melee,G::Dash,8,15,62),
   Bridge("Blast curtain",W::Start,G::Impulse,27,S::Strike,12),
   Apex("Shaped charge",W::Hurt,G::Damage,55,G::Guard,15,33)}}
},
// Corsair
{
 {"Wake pistols","Land a shot, then reload to set up Wake feed.",{
   Body("Brine carbine",S::Gun,3,6),
   Quick("Pistol tide",W::Reload,G::Soak,16,31,50),
   Signature("Tide watch",S::Life,8,18),
   Chain("Wake feed",W::Shot,W::Reload,G::Reload,3,6,65),
   Bridge("Raking splash",W::Finish,G::Soak,36,S::Accuracy,11),
   Apex("Brine lever",W::Crit,G::Reload,9,G::Ammo,17,28)}},
 {"Deck raid","Evade, then strike in melee to set up Raid belt.",{
   Body("Deck edge",S::Strike,6,12),
   Quick("Raking rack",W::Melee,G::Reload,3,6,47),
   Signature("Grapnel cycle",S::Haste,6,14),
   Chain("Raid belt",W::Dash,W::Melee,G::Ammo,8,17,60),
   Bridge("Tide thread",W::Finish,G::Cape,30,S::Speed,7),
   Apex("Deck shock",W::Melee,G::Damage,50,G::Ammo,17,35)}},
 {"Black powder","Trigger Nova, then land a shot to set up Raking pouch.",{
   Body("Powder guard",S::Armor,2,5),
   Quick("Tide crash",W::Nova,G::Damage,20,42,64),
   Signature("Black core",S::Power,11,24),
   Chain("Raking pouch",W::Nova,W::Shot,G::Ammo,8,17,73),
   Bridge("Barrel cinder",W::Start,G::Burn,30,S::Rate,7),
   Apex("Powder blaze",W::Nova,G::Burn,30,G::Ammo,17,48)}}
},
// Hydromancer
{
 {"High tide","Cast a spell, then land a shot to set up High splash.",{
   Body("Breaker padding",S::Armor,2,5),
   Quick("Tide ritual",W::Cast,G::Spell,7,14,48),
   Signature("Brine spring",S::Haste,6,14),
   Chain("High splash",W::Cast,W::Shot,G::Soak,16,31,71),
   Bridge("Floodplain book",W::Start,G::Spell,18,S::Accuracy,11),
   Apex("Breaker rain",W::Heal,G::Soak,36,G::HP,6,39)}},
 {"Clear pool","Use Heal, then take a hit to set up Pool cycle.",{
   Body("Clear pace",S::Speed,3,7),
   Quick("Floodplain remedy",W::Shot,G::Heal,10,21,59),
   Signature("Azure spirit",S::Power,11,24),
   Chain("Pool cycle",W::Heal,W::Hurt,G::Spell,7,14,63),
   Bridge("Solar tonic",W::Finish,G::Heal,25,S::Gun,6),
   Apex("Clear veil",W::Shot,G::Barrier,13,G::Spell,14,46)}},
 {"Whirlpool","Get an assist, then trigger Nova to set up Brine mind.",{
   Body("Floodplain volley",S::Rate,3,7),
   Quick("Wave ritual",W::Assist,G::Spell,7,14,61),
   Signature("Whirlpool breath",S::Life,8,18),
   Chain("Brine mind",W::Assist,W::Nova,G::Mana,5,11,74),
   Bridge("Spindrift shower",W::Finish,G::Soak,36,S::Strike,12),
   Apex("Floodplain surf",W::Nova,G::Soak,36,G::Spell,14,34)}}
},
// Volcanist
{
 {"Ash fall","Evade, then cast a spell to set up Ash torch.",{
   Body("Pumice guard",S::Armor,2,5),
   Quick("Fall sun",W::Nova,G::Nova,10,22,56),
   Signature("Cinder engine",S::Power,11,24),
   Chain("Ash torch",W::Dash,W::Cast,G::Burn,14,26,60),
   Bridge("Caldera signal",W::Finish,G::Hero,24,S::Accuracy,11),
   Apex("Pumice flame",W::Dash,G::Burn,30,G::Nova,22,36)}},
 {"Lava vein","Strike in melee, then evade to set up Vein sap.",{
   Body("Lava flight",S::Speed,3,7),
   Quick("Caldera nova",W::Kill,G::Nova,10,22,61),
   Signature("Basalt spring",S::Haste,6,14),
   Chain("Vein sap",W::Melee,W::Dash,G::HP,3,6,56),
   Bridge("Cinder fire",W::Finish,G::Burn,30,S::Strike,12),
   Apex("Lava ash",W::Kill,G::Burn,30,G::Nova,22,33)}},
 {"Fume hood","Use Heal, then cast a spell to set up Caldera daze.",{
   Body("Hood lead",S::Gun,3,6),
   Quick("Night blast",W::Heal,G::Nova,10,22,58),
   Signature("Fume breath",S::Life,8,18),
   Chain("Caldera daze",W::Heal,W::Cast,G::Blind,6,12,72),
   Bridge("Scoria tonic",W::Start,G::Heal,25,S::Rate,7),
   Apex("Hood mist",W::Cast,G::Blind,15,G::Nova,22,32)}}
},
// Galvanist
{
 {"Open circuit","Cast a spell, then land a gun crit to set up Open volt.",{
   Body("Relay pace",S::Speed,3,7),
   Quick("Circuit chalice",W::Shot,G::Mana,5,11,48),
   Signature("Leads core",S::Power,11,24),
   Chain("Open volt",W::Cast,W::Crit,G::Arc,13,25,83),
   Bridge("Jump stance",W::Start,G::Art,18,S::Accuracy,11),
   Apex("Relay storm",W::Crit,G::Arc,30,G::Mana,11,32)}},
 {"Overload","Reload, then trigger Nova to set up Jump chalice.",{
   Body("Overload guard",S::Armor,2,5),
   Quick("Leads volt",W::Reload,G::Arc,13,25,56),
   Signature("Inductor reign",S::Life,8,18),
   Chain("Jump chalice",W::Reload,W::Nova,G::Mana,5,11,75),
   Bridge("Arc practice",W::Start,G::Art,18,S::Rate,7),
   Apex("Overload nova",W::Reload,G::Nova,25,G::Mana,11,46)}},
 {"Safety switch","Use Heal, then land a gun crit to set up Jump glow.",{
   Body("Switch shot",S::Gun,3,6),
   Quick("Leads shock",W::Cast,G::Damage,20,42,44),
   Signature("Safety dance",S::Haste,6,14),
   Chain("Jump glow",W::Heal,W::Crit,G::Mana,5,11,75),
   Bridge("Insulator aid",W::Finish,G::Heal,25,S::Strike,12),
   Apex("Switch salve",W::Heal,G::HP,8,G::Mana,11,29)}}
},
// Saltwright
{
 {"Tide shield","Take a hit, then cast a spell to set up Tide wall.",{
   Body("Coral burst",S::Gun,3,6),
   Quick("Shield blast",W::Cast,G::Impulse,11,21,46),
   Signature("Cathedral cycle",S::Haste,6,14),
   Chain("Tide wall",W::Hurt,W::Cast,G::Barrier,5,10,60),
   Bridge("Salt shower",W::Start,G::Soak,36,S::Armor,5),
   Apex("Coral surge",W::Hurt,G::Soak,36,G::Guard,14,34)}},
 {"Rock salt","Cast a spell, then land a shot to set up Salt ritual.",{
   Body("Rock flurry",S::Rate,3,7),
   Quick("Salt helm",W::Shot,G::Guard,7,14,52),
   Signature("Halite core",S::Power,11,24),
   Chain("Salt ritual",W::Cast,W::Shot,G::Spell,7,14,84),
   Bridge("Cathedral wave",W::Start,G::Damage,50,S::Accuracy,11),
   Apex("Rock pulse",W::Shot,G::Damage,50,G::Guard,14,41)}},
 {"Sea glass","Cast a spell, then take a hit to set up Salt shield.",{
   Body("Glass sprint",S::Speed,3,7),
   Quick("Cathedral shower",W::Nova,G::Soak,16,31,67),
   Signature("Sea rhythm",S::Life,8,18),
   Chain("Salt shield",W::Cast,W::Hurt,G::Guard,7,14,62),
   Bridge("Seaglass spring",W::Start,G::Mana,16,S::Strike,12),
   Apex("Glass spell",W::Hurt,G::Spell,18,G::Guard,14,35)}}
},
// Firebrand
{
 {"Charred edge","Strike in melee, then evade to set up Charred strike.",{
   Body("Torch fist",S::Strike,6,12),
   Quick("Edge salve",W::Hero,G::HP,3,6,64),
   Signature("Cinder march",S::Life,8,18),
   Chain("Charred strike",W::Melee,W::Dash,G::Stun,4,8,57),
   Bridge("Parade torch",W::Finish,G::Burn,30,S::Armor,5),
   Apex("Torch coal",W::Kill,G::Burn,30,G::HP,6,34)}},
 {"Flashover","Evade, then strike in melee to set up Torch cinder.",{
   Body("Flashover burst",S::Gun,3,6),
   Quick("Parade salve",W::Dash,G::HP,3,6,51),
   Signature("Firedancer core",S::Power,11,24),
   Chain("Torch cinder",W::Dash,W::Melee,G::Burn,14,26,65),
   Bridge("Cinder bloom",W::Finish,G::HP,8,S::Rate,7),
   Apex("Flashover flame",W::Shot,G::Burn,30,G::Dash,12,48)}},
 {"Heat haze","Evade, then land a shot to set up Torch salve.",{
   Body("Haze flight",S::Speed,3,7),
   Quick("Parade haze",W::Dash,G::Blind,6,12,46),
   Signature("Heat dance",S::Haste,6,14),
   Chain("Torch salve",W::Dash,W::Shot,G::HP,3,6,56),
   Bridge("Smoke daze",W::Finish,G::Blind,15,S::Accuracy,11),
   Apex("Haze leap",W::Melee,G::Dash,15,G::HP,6,33)}}
},
// Thunderer
{
 {"Static fist","Evade, then strike in melee to set up Static step.",{
   Body("Knuckle edge",S::Strike,6,12),
   Quick("Fist slam",W::Melee,G::Stun,4,8,60),
   Signature("Arc spring",S::Haste,6,14),
   Chain("Static step",W::Dash,W::Melee,G::Dash,6,12,77),
   Bridge("Afterclap pause",W::Start,G::Stun,10,S::Speed,7),
   Apex("Knuckle spark",W::Melee,G::Arc,30,G::Dash,12,40)}},
 {"Thunderhead","Reload, then trigger Nova to set up Afterclap volt.",{
   Body("Thunderhead plate",S::Armor,2,5),
   Quick("Arc vault",W::Nova,G::Dash,6,12,46),
   Signature("Spark season",S::Life,8,18),
   Chain("Afterclap volt",W::Reload,W::Nova,G::Arc,13,25,77),
   Bridge("Spark burst",W::Start,G::Damage,50,S::Rate,7),
   Apex("Thunderhead spark",W::Shot,G::Arc,30,G::Dash,12,45)}},
 {"Spring heel","Use hero power, then land a shot to set up Afterclap wave.",{
   Body("Heel burst",S::Gun,3,6),
   Quick("Iron path",W::Hero,G::Dash,6,12,44),
   Signature("Spring charge",S::Power,11,24),
   Chain("Afterclap wave",W::Hero,W::Shot,G::Damage,20,42,60),
   Bridge("Striker skid",W::Start,G::Dash,15,S::Accuracy,11),
   Apex("Heel wave",W::Dash,G::Damage,50,G::Cape,23,28)}}
},
// Rainsinger
{
 {"Morning dew","Use Heal, then cast a spell to set up Morning pulse.",{
   Body("Drizzle guard",S::Armor,2,5),
   Quick("Dew flood",W::Heal,G::Soak,16,31,55),
   Signature("Refrain season",S::Life,8,18),
   Chain("Morning pulse",W::Heal,W::Cast,G::Heal,10,21,80),
   Bridge("Rain splash",W::Start,G::Soak,36,S::Accuracy,11),
   Apex("Drizzle salve",W::Cast,G::HP,8,G::Heal,21,39)}},
 {"Rain dance","Strike in melee, then evade to set up Dance tide.",{
   Body("Rain fist",S::Strike,6,12),
   Quick("Refrain slam",W::Heal,G::Stun,4,8,64),
   Signature("Monsoon engine",S::Power,11,24),
   Chain("Dance tide",W::Melee,W::Dash,G::Soak,16,31,80),
   Bridge("Brine clinic",W::Finish,G::Heal,25,S::Rate,7),
   Apex("Rain surge",W::Melee,G::Soak,36,G::HP,6,36)}},
 {"Glass bells","Use Heal, then trigger Nova to set up Rain shell.",{
   Body("Bell course",S::Speed,3,7),
   Quick("Refrain kit",W::Heal,G::Heal,10,21,49),
   Signature("Glass spring",S::Haste,6,14),
   Chain("Rain shell",W::Heal,W::Nova,G::Barrier,5,10,73),
   Bridge("Carillon glow",W::Start,G::Mana,16,S::Gun,6),
   Apex("Bell guard",W::Nova,G::Barrier,13,G::Heal,21,36)}}
},
// Furnacer
{
 {"Blast tube","Reload, then land a shot to set up Blast stock.",{
   Body("Smelter slug",S::Gun,3,6),
   Quick("Tube coal",W::Crit,G::Burn,14,26,66),
   Signature("Line reign",S::Life,8,18),
   Chain("Blast stock",W::Reload,W::Shot,G::Ammo,8,17,64),
   Bridge("Smelting lock",W::Start,G::Reload,9,S::Accuracy,11),
   Apex("Smelter store",W::Crit,G::Ammo,21,G::Burn,26,35)}},
 {"Bellows","Reload, then trigger Nova to set up Smelting gale.",{
   Body("Bellows padding",S::Armor,2,5),
   Quick("Line rack",W::Shot,G::Reload,3,6,61),
   Signature("Piston cycle",S::Haste,6,14),
   Chain("Smelting gale",W::Reload,W::Nova,G::Damage,20,42,69),
   Bridge("Iron loader",W::Start,G::Reload,9,S::Strike,12),
   Apex("Bellows shock",W::Shot,G::Damage,50,G::Nova,22,46)}},
 {"Air intake","Trigger Nova, then cast a spell to set up Smelting torch.",{
   Body("Intake tempo",S::Rate,3,7),
   Quick("Line feed",W::Reload,G::Reload,3,6,45),
   Signature("Air engine",S::Power,11,24),
   Chain("Smelting torch",W::Nova,W::Cast,G::Burn,14,26,69),
   Bridge("Draft practice",W::Start,G::Art,18,S::Speed,7),
   Apex("Intake torch",W::Nova,G::Burn,30,G::Reload,6,44)}}
},
// Arclighter
{
 {"Fault current","Land a shot, then evade to set up Fault flare.",{
   Body("Dynamos padding",S::Armor,2,5),
   Quick("Current form",W::Nova,G::Art,7,14,58),
   Signature("Field cycle",S::Haste,6,14),
   Chain("Fault flare",W::Shot,W::Dash,G::Nova,10,22,68),
   Bridge("Static arc",W::Start,G::Arc,30,S::Accuracy,11),
   Apex("Dynamos flash",W::Shot,G::Arc,30,G::Art,14,33)}},
 {"Magnet boots","Evade, then strike in melee to set up Boot mantle.",{
   Body("Magnet slug",S::Gun,3,6),
   Quick("Static route",W::Melee,G::Art,7,14,49),
   Signature("Lodestone might",S::Power,11,24),
   Chain("Boot mantle",W::Dash,W::Melee,G::Cape,12,23,80),
   Bridge("Field anchor",W::Start,G::Draw,26,S::Speed,7),
   Apex("Magnet line",W::Melee,G::Draw,26,G::Art,14,37)}},
 {"Arc fence","Land a shot, then trigger Nova to set up Static bolt.",{
   Body("Fence cadence",S::Rate,3,7),
   Quick("Field style",W::Shot,G::Art,7,14,49),
   Signature("Arc reign",S::Life,8,18),
   Chain("Static bolt",W::Shot,W::Nova,G::Arc,13,25,72),
   Bridge("Voltage rune",W::Finish,G::Spell,18,S::Strike,12),
   Apex("Fence thunder",W::Shot,G::Arc,30,G::Mana,11,40)}}
},
// Harpooner
{
 {"Spear line","Land a gun crit, then reload to set up Spear surge.",{
   Body("Marlin gait",S::Speed,3,7),
   Quick("Line vault",W::Cast,G::Dash,6,12,50),
   Signature("Brine march",S::Life,8,18),
   Chain("Spear surge",W::Crit,W::Reload,G::Soak,16,31,60),
   Bridge("Deep well",W::Finish,G::Mana,16,S::Accuracy,11),
   Apex("Marlin mist",W::Shot,G::Soak,36,G::Dash,12,31)}},
 {"Dockside","Take a hit, then strike in melee to set up Line plate.",{
   Body("Deep thrust",S::Strike,6,12),
   Quick("Brine wake",W::Crit,G::Impulse,11,21,59),
   Signature("Dockside charge",S::Power,11,24),
   Chain("Line plate",W::Hurt,W::Melee,G::Guard,7,14,71),
   Bridge("Wave surge",W::Finish,G::Soak,36,S::Armor,5),
   Apex("Deep rain",W::Hurt,G::Soak,36,G::Dash,12,47)}},
 {"Gaff hook","Evade, then land a shot to set up Deep wave.",{
   Body("Hook burst",S::Gun,3,6),
   Quick("Line path",W::Dash,G::Dash,6,12,59),
   Signature("Gaff sweep",S::Haste,6,14),
   Chain("Deep wave",W::Dash,W::Shot,G::Damage,20,42,83),
   Bridge("Winch step",W::Finish,G::Dash,15,S::Rate,7),
   Apex("Hook pulse",W::Melee,G::Damage,50,G::Cape,23,45)}}
},
// Kilnkeeper
{
 {"Cookfire","Land a shot, then use Heal to set up Cookfire torch.",{
   Body("Hearth line",S::Accuracy,6,11),
   Quick("Fireroom cover",W::Assist,G::Guard,7,14,50),
   Signature("Coal clock",S::Haste,6,14),
   Chain("Cookfire torch",W::Shot,W::Heal,G::Burn,14,26,62),
   Bridge("Cinder aid",W::Start,G::Heal,25,S::Speed,7),
   Apex("Hearth fire",W::Heal,G::Burn,30,G::Guard,14,29)}},
 {"Copper pot","Use Heal, then take a hit to set up Pot nectar.",{
   Body("Copper guard",S::Armor,2,5),
   Quick("Fireroom cinder",W::Heal,G::Burn,14,26,48),
   Signature("Kettle watch",S::Life,8,18),
   Chain("Pot nectar",W::Heal,W::Hurt,G::HP,3,6,66),
   Bridge("Cinder wall",W::Finish,G::Guard,17,S::Strike,12),
   Apex("Copper remedy",W::Shot,G::HP,8,G::Burn,26,38)}},
 {"Coal bed","Reload, then land a shot to set up Fireroom ray.",{
   Body("Bed flurry",S::Rate,3,7),
   Quick("Iron cover",W::Reload,G::Guard,7,14,50),
   Signature("Coal spirit",S::Power,11,24),
   Chain("Fireroom ray",W::Reload,W::Shot,G::Nova,10,22,55),
   Bridge("Coalbed shock",W::Start,G::Damage,50,S::Gun,6),
   Apex("Bed roar",W::Reload,G::Damage,50,G::Guard,14,34)}}
},
// Skybreaker
{
 {"Sky charge","Land a shot, then cast a spell to set up Sky thunder.",{
   Body("Stormbird shot",S::Gun,3,6),
   Quick("Charge wing",W::Assist,G::Cape,12,23,45),
   Signature("Arc call",S::Haste,6,14),
   Chain("Sky thunder",W::Shot,W::Cast,G::Arc,13,25,63),
   Bridge("Flashpoint answer",W::Start,G::Reply,22,S::Speed,7),
   Apex("Stormbird arc",W::Shot,G::Arc,30,G::Cape,23,41)}},
 {"High wire","Cast a spell, then land a shot to set up Wire stitch.",{
   Body("High focus",S::Accuracy,6,11),
   Quick("Flashpoint flash",W::Cast,G::Arc,13,25,50),
   Signature("Catenary drive",S::Power,11,24),
   Chain("Wire stitch",W::Cast,W::Shot,G::Cape,12,23,69),
   Bridge("Arc well",W::Finish,G::Mana,16,S::Rate,7),
   Apex("High cycle",W::Nova,G::Spell,18,G::Cape,23,46)}},
 {"Dust cloud","Evade, then land a shot to set up Flashpoint cape.",{
   Body("Cloud point",S::Strike,6,12),
   Quick("Star net",W::Dash,G::Draw,10,20,52),
   Signature("Dust season",S::Life,8,18),
   Chain("Flashpoint cape",W::Dash,W::Shot,G::Cape,12,23,71),
   Bridge("Windborne bolt",W::Finish,G::Reload,9,S::Armor,5),
   Apex("Cloud stride",W::Dash,G::Dash,15,G::Cape,23,34)}}
},
// Mistwalker
{
 {"Sea mist","Evade, then land a shot to set up Sea path.",{
   Body("Breakwater swing",S::Strike,6,12),
   Quick("Mist guard",W::Melee,G::Barrier,5,10,46),
   Signature("Brine breath",S::Life,8,18),
   Chain("Sea path",W::Dash,W::Shot,G::Dash,6,12,58),
   Bridge("Fret shower",W::Start,G::Soak,36,S::Speed,7),
   Apex("Breakwater mist",W::Dash,G::Soak,36,G::Barrier,10,33)}},
 {"Drowned steps","Evade, then strike in melee to set up Step feed.",{
   Body("Drowned shot",S::Gun,3,6),
   Quick("Sea shield",W::Dash,G::Barrier,5,10,61),
   Signature("Undertow clock",S::Haste,6,14),
   Chain("Step feed",W::Dash,W::Melee,G::Reload,3,6,78),
   Bridge("Fret flood",W::Start,G::Soak,36,S::Rate,7),
   Apex("Drowned splash",W::Melee,G::Soak,36,G::Barrier,10,35)}},
 {"Hidden reef","Take a hit, then trigger Nova to set up Sea mail.",{
   Body("Reef coat",S::Armor,2,5),
   Quick("Fret dusk",W::Hurt,G::Blind,6,12,53),
   Signature("Hidden might",S::Power,11,24),
   Chain("Sea mail",W::Hurt,W::Nova,G::Guard,7,14,77),
   Bridge("Reef fog",W::Start,G::Blind,15,S::Accuracy,11),
   Apex("Reef wall",W::Dash,G::Guard,17,G::Barrier,10,32)}}
},
// Glassblower
{
 {"Glass skin","Cast a spell, then strike in melee to set up Glass fount.",{
   Body("Vitreous step",S::Strike,6,12),
   Quick("Skin snow",W::Melee,G::Chill,13,25,44),
   Signature("Ice reserve",S::Life,8,18),
   Chain("Glass fount",W::Cast,W::Melee,G::Mana,5,11,79),
   Bridge("Lampwork sleet",W::Finish,G::Chill,30,S::Armor,5),
   Apex("Vitreous guard",W::Hurt,G::Guard,17,G::Mana,11,36)}},
 {"Blowpipe","Cast a spell, then land a shot to set up Lampwork turn.",{
   Body("Blowpipe gait",S::Speed,3,7),
   Quick("Cinder pool",W::Cast,G::Mana,5,11,56),
   Signature("Crucible core",S::Power,11,24),
   Chain("Lampwork turn",W::Cast,W::Shot,G::Art,7,14,78),
   Bridge("Coal fire",W::Finish,G::Burn,30,S::Accuracy,11),
   Apex("Blowpipe flame",W::Cast,G::Burn,30,G::Mana,11,46)}},
 {"Fine shards","Land a shot, then cast a spell to set up Lampwork fount.",{
   Body("Shard fire",S::Rate,3,7),
   Quick("Ice chill",W::Nova,G::Chill,13,25,49),
   Signature("Fine pulse",S::Haste,6,14),
   Chain("Lampwork fount",W::Shot,W::Cast,G::Mana,5,11,67),
   Bridge("Silica ice",W::Start,G::Chill,30,S::Gun,6),
   Apex("Shard rune",W::Nova,G::Spell,18,G::Mana,11,44)}}
},
// Aurorist
{
 {"North lights","Cast a spell, then land a shot to set up North feed.",{
   Body("Boreal carbine",S::Gun,3,6),
   Quick("Lights spark",W::Reload,G::Spell,7,14,60),
   Signature("Arc march",S::Life,8,18),
   Chain("North feed",W::Cast,W::Shot,G::Reload,3,6,83),
   Bridge("Polar thunder",W::Finish,G::Arc,30,S::Accuracy,11),
   Apex("Boreal bolt",W::Shot,G::Arc,30,G::Spell,14,40)}},
 {"Solar wind","Strike in melee, then evade to set up Wind step.",{
   Body("Solar gait",S::Speed,3,7),
   Quick("Polar rune",W::Kill,G::Spell,7,14,52),
   Signature("Geomagnetic force",S::Power,11,24),
   Chain("Wind step",W::Melee,W::Dash,G::Dash,6,12,69),
   Bridge("Lights flash",W::Start,G::Arc,30,S::Armor,5),
   Apex("Solar bolt",W::Dash,G::Arc,30,G::HP,6,39)}},
 {"Ice stars","Cast a spell, then trigger Nova to set up Polar mind.",{
   Body("Star volley",S::Rate,3,7),
   Quick("Lights ritual",W::Nova,G::Spell,7,14,46),
   Signature("Ice spark",S::Haste,6,14),
   Chain("Polar mind",W::Cast,W::Nova,G::Mana,5,11,82),
   Bridge("Starlit rime",W::Start,G::Chill,30,S::Strike,12),
   Apex("Star ice",W::Nova,G::Chill,30,G::Spell,14,44)}}
},
// Undertaker
{
 {"Lost divers","Score a kill, then cast a spell to set up Lost pack.",{
   Body("Diver slug",S::Gun,3,6),
   Quick("Divers surge",W::Assist,G::Soak,16,31,54),
   Signature("Crew will",S::Power,11,24),
   Chain("Lost pack",W::Kill,W::Cast,G::Pet,9,18,58),
   Bridge("Drowned pair",W::Start,G::Bond,24,S::Speed,7),
   Apex("Diver pair",W::Kill,G::Bond,24,G::Pet,18,32)}},
 {"Wreckage","Take a hit, then strike in melee to set up Drowned fang.",{
   Body("Wreckage edge",S::Strike,6,12),
   Quick("Crew gust",W::Kill,G::Impulse,11,21,56),
   Signature("Shipwreck march",S::Life,8,18),
   Chain("Drowned fang",W::Hurt,W::Melee,G::Pet,9,18,80),
   Bridge("Iron shove",W::Start,G::Impulse,27,S::Accuracy,11),
   Apex("Wreckage shock",W::Hurt,G::Damage,50,G::Pet,18,39)}},
 {"Sunken bell","Take a hit, then cast a spell to set up Drowned shower.",{
   Body("Bell coat",S::Armor,2,5),
   Quick("Crew wing",W::Hurt,G::Pet,9,18,56),
   Signature("Sunken pulse",S::Haste,6,14),
   Chain("Drowned shower",W::Hurt,W::Cast,G::Soak,16,31,58),
   Bridge("Abyssal helm",W::Start,G::Guard,17,S::Rate,7),
   Apex("Bell mist",W::Cast,G::Soak,36,G::Pet,18,33)}}
},
// Coalrunner
{
 {"Hot pursuit","Land a shot, then strike in melee to set up Hot pace.",{
   Body("Flare step",S::Speed,3,7),
   Quick("Pursuit coal",W::Shot,G::Burn,14,26,46),
   Signature("Starter charge",S::Power,11,24),
   Chain("Hot pace",W::Shot,W::Melee,G::Dash,6,12,60),
   Bridge("Fire latch",W::Finish,G::Reload,9,S::Strike,12),
   Apex("Flare fold",W::Dash,G::Cape,30,G::Dash,12,39)}},
 {"Rail spur","Land a shot, then reload to set up Spur skid.",{
   Body("Rail shell",S::Gun,3,6),
   Quick("Fire gale",W::Melee,G::Damage,20,42,53),
   Signature("Boiler cycle",S::Haste,6,14),
   Chain("Spur skid",W::Shot,W::Reload,G::Dash,6,12,61),
   Bridge("Starter slide",W::Start,G::Reload,9,S::Rate,7),
   Apex("Rail stock",W::Melee,G::Ammo,21,G::Dash,12,32)}},
 {"Burning tracks","Strike in melee, then land a shot to set up Fire font.",{
   Body("Tracks focus",S::Accuracy,6,11),
   Quick("Starter ember",W::Nova,G::Burn,14,26,60),
   Signature("Burning season",S::Life,8,18),
   Chain("Fire font",W::Melee,W::Shot,G::Mana,5,11,80),
   Bridge("Firebreak rune",W::Start,G::Spell,18,S::Armor,5),
   Apex("Tracks cycle",W::Nova,G::Spell,18,G::Dash,12,31)}}
},
// Conduit
{
 {"Bridge wire","Strike in melee, then land a shot to set up Bridge arc.",{
   Body("Conductive rush",S::Rate,3,7),
   Quick("Wire shout",W::Heal,G::Hero,9,19,54),
   Signature("Current span",S::Life,8,18),
   Chain("Bridge arc",W::Melee,W::Shot,G::Arc,13,25,84),
   Bridge("Paired banner",W::Finish,G::Hero,24,S::Speed,7),
   Apex("Conductive flash",W::Melee,G::Arc,30,G::Spell,14,31)}},
 {"Twin terminals","Land a gun crit, then strike in melee to set up Terminals flash.",{
   Body("Twin shell",S::Gun,3,6),
   Quick("Paired sign",W::Shot,G::Hero,9,19,44),
   Signature("Cable spring",S::Haste,6,14),
   Chain("Terminals flash",W::Crit,W::Melee,G::Arc,13,25,75),
   Bridge("Current stock",W::Start,G::Ammo,21,S::Armor,5),
   Apex("Twin wire",W::Shot,G::Arc,30,G::Hero,19,36)}},
 {"Ground fault","Strike in melee, then trigger Nova to set up Paired blast.",{
   Body("Fault scope",S::Accuracy,6,11),
   Quick("Current salute",W::Melee,G::Hero,9,19,44),
   Signature("Ground force",S::Power,11,24),
   Chain("Paired blast",W::Melee,W::Nova,G::Damage,20,42,57),
   Bridge("Earthing shout",W::Finish,G::Hero,24,S::Strike,12),
   Apex("Fault crash",W::Nova,G::Damage,50,G::Mana,11,28)}}
},
// Tidekeeper
{
 {"Low water","Cast a spell, then evade to set up Low tide.",{
   Body("Lunar shell",S::Armor,2,5),
   Quick("Water practice",W::Dash,G::Art,7,14,46),
   Signature("Pull force",S::Power,11,24),
   Chain("Low tide",W::Cast,W::Dash,G::Soak,16,31,82),
   Bridge("Moon wall",W::Start,G::Guard,17,S::Accuracy,11),
   Apex("Lunar splash",W::Cast,G::Soak,36,G::Art,14,43)}},
 {"Turning tide","Evade, then strike in melee to set up Tide art.",{
   Body("Turning swing",S::Strike,6,12),
   Quick("Moon grasp",W::Cast,G::Draw,10,20,48),
   Signature("Rotation breath",S::Life,8,18),
   Chain("Tide art",W::Dash,W::Melee,G::Art,7,14,57),
   Bridge("Pull line",W::Finish,G::Draw,26,S::Gun,6),
   Apex("Turning sprint",W::Shot,G::Dash,15,G::Art,14,28)}},
 {"Spring tide","Cast a spell, then trigger Nova to set up Moon relief.",{
   Body("Tide pace",S::Speed,3,7),
   Quick("Pull move",W::Cast,G::Art,7,14,50),
   Signature("Spring cycle",S::Haste,6,14),
   Chain("Moon relief",W::Cast,W::Nova,G::HP,3,6,68),
   Bridge("Swelling mist",W::Finish,G::Soak,36,S::Rate,7),
   Apex("Tide shower",W::Cast,G::Soak,36,G::Spell,14,43)}}
},
// Ashspeaker
{
 {"Pyre choir","Cast a spell, then score a kill to set up Pyre relief.",{
   Body("Embersong slug",S::Gun,3,6),
   Quick("Choir ember",W::Assist,G::Burn,14,26,58),
   Signature("Pyre drive",S::Power,11,24),
   Chain("Pyre relief",W::Cast,W::Kill,G::HP,3,6,70),
   Bridge("Funeral collar",W::Finish,G::Pet,21,S::Speed,7),
   Apex("Embersong den",W::Assist,G::Pet,21,G::HP,6,29)}},
 {"Last flame","Reload, then trigger Nova to set up Flame star.",{
   Body("Last shell",S::Armor,2,5),
   Quick("Funeral remedy",W::Nova,G::HP,3,6,64),
   Signature("Dirge cycle",S::Haste,6,14),
   Chain("Flame star",W::Reload,W::Nova,G::Nova,10,22,80),
   Bridge("Pyre balm",W::Start,G::HP,8,S::Accuracy,11),
   Apex("Last fire",W::Cast,G::Burn,30,G::Nova,22,44)}},
 {"Smoke rings","Strike in melee, then score a kill to set up Funeral dusk.",{
   Body("Rings fang",S::Strike,6,12),
   Quick("Pyre nectar",W::Melee,G::HP,3,6,61),
   Signature("Smoke rhythm",S::Life,8,18),
   Chain("Funeral dusk",W::Melee,W::Kill,G::Blind,6,12,62),
   Bridge("Ghostly strike",W::Finish,G::Stun,10,S::Rate,7),
   Apex("Rings mist",W::Melee,G::Blind,15,G::HP,6,40)}}
},
// Railweaver
{
 {"Line voltage","Land a shot, then use hero power to set up Line thunder.",{
   Body("Pulse scope",S::Accuracy,6,11),
   Quick("Voltage wave",W::Hero,G::Damage,20,42,56),
   Signature("Rail clock",S::Haste,6,14),
   Chain("Line thunder",W::Shot,W::Hero,G::Arc,13,25,73),
   Bridge("Arc reserve",W::Start,G::Ammo,21,S::Rate,7),
   Apex("Pulse bolt",W::Shot,G::Arc,30,G::Reload,6,35)}},
 {"Railgun","Cast a spell, then land a shot to set up Arc balm.",{
   Body("Railgun course",S::Speed,3,7),
   Quick("Rail thunder",W::Crit,G::Arc,13,25,56),
   Signature("Magnetic season",S::Life,8,18),
   Chain("Arc balm",W::Cast,W::Shot,G::HP,3,6,78),
   Bridge("Arc font",W::Finish,G::Mana,16,S::Strike,12),
   Apex("Railgun word",W::Cast,G::Spell,18,G::Ammo,17,31)}},
 {"Jump shot","Use hero power, then reload to set up Arc blast.",{
   Body("Shot lead",S::Gun,3,6),
   Quick("Rail belt",W::Hero,G::Ammo,8,17,61),
   Signature("Jump force",S::Power,11,24),
   Chain("Arc blast",W::Hero,W::Reload,G::Damage,20,42,82),
   Bridge("Skipping reserve",W::Finish,G::Ammo,21,S::Armor,5),
   Apex("Shot pulse",W::Shot,G::Damage,50,G::Reload,6,36)}}
},
// Rimeguard
{
 {"Glacial plate","Evade, then take a hit to set up Glacial halo.",{
   Body("Permafrost guard",S::Armor,2,5),
   Quick("Plate frost",W::Heal,G::Chill,13,25,51),
   Signature("Glacier engine",S::Power,11,24),
   Chain("Glacial halo",W::Dash,W::Hurt,G::Barrier,5,10,79),
   Bridge("Blue hail",W::Finish,G::Chill,30,S::Speed,7),
   Apex("Permafrost remedy",W::Hurt,G::HP,8,G::Barrier,10,33)}},
 {"Snowdrift","Take a hit, then strike in melee to set up Blue snow.",{
   Body("Snowdrift cut",S::Strike,6,12),
   Quick("Glacier shield",W::Hero,G::Barrier,5,10,52),
   Signature("Blizzard spring",S::Haste,6,14),
   Chain("Blue snow",W::Hurt,W::Melee,G::Chill,13,25,74),
   Bridge("Ice guard",W::Finish,G::Barrier,13,S::Gun,6),
   Apex("Snowdrift snow",W::Dash,G::Chill,30,G::Guard,14,34)}},
 {"Ice lance","Land a shot, then evade to set up Blue charm.",{
   Body("Lance rhythm",S::Rate,3,7),
   Quick("Glacier dome",W::Nova,G::Barrier,5,10,55),
   Signature("Ice season",S::Life,8,18),
   Chain("Blue charm",W::Shot,W::Dash,G::Spell,7,14,78),
   Bridge("Serac cold",W::Start,G::Chill,30,S::Accuracy,11),
   Apex("Lance cold",W::Cast,G::Chill,30,G::Barrier,10,47)}}
},
// Greensinger
{
 {"Canopy","Strike in melee, then cast a spell to set up Canopy heart.",{
   Body("Sapling sight",S::Accuracy,6,11),
   Quick("Emerald remedy",W::Cast,G::Heal,10,21,62),
   Signature("Leaf will",S::Power,11,24),
   Chain("Canopy heart",W::Melee,W::Cast,G::HP,3,6,70),
   Bridge("Grove salve",W::Finish,G::Heal,25,S::Speed,7),
   Apex("Sapling nectar",W::Hurt,G::HP,8,G::Guard,14,36)}},
 {"Ivy maze","Cast a spell, then land a shot to set up Maze pool.",{
   Body("Ivy rush",S::Rate,3,7),
   Quick("Emerald salve",W::Melee,G::Heal,10,21,57),
   Signature("Tendril cycle",S::Haste,6,14),
   Chain("Maze pool",W::Cast,W::Shot,G::Mana,5,11,81),
   Bridge("Grove aid",W::Start,G::Heal,25,S::Gun,6),
   Apex("Ivy balm",W::Nova,G::HP,8,G::Spell,14,39)}},
 {"Seed keeper","Reload, then land a shot to set up Emerald burst.",{
   Body("Keeper plate",S::Armor,2,5),
   Quick("Grove pulse",W::Reload,G::Heal,10,21,50),
   Signature("Seed span",S::Life,8,18),
   Chain("Emerald burst",W::Reload,W::Shot,G::Damage,20,42,82),
   Bridge("Acorn flare",W::Start,G::Nova,25,S::Strike,12),
   Apex("Keeper wave",W::Reload,G::Damage,50,G::Heal,21,47)}}
},
// Astronomer
{
 {"Dark matter","Cast a spell, then trigger Nova to set up Dark grasp.",{
   Body("Singularity pace",S::Speed,3,7),
   Quick("Matter halt",W::Nova,G::Stun,4,8,47),
   Signature("Suns spirit",S::Power,11,24),
   Chain("Dark grasp",W::Cast,W::Nova,G::Draw,10,20,74),
   Bridge("Twin chant",W::Finish,G::Spell,18,S::Armor,5),
   Apex("Singularity net",W::Nova,G::Draw,26,G::HP,6,29)}},
 {"Aphelion","Evade, then strike in melee to set up Twin tonic.",{
   Body("Aphelion blade",S::Strike,6,12),
   Quick("Suns spell",W::Dash,G::Spell,7,14,59),
   Signature("Comet span",S::Life,8,18),
   Chain("Twin tonic",W::Dash,W::Melee,G::HP,3,6,74),
   Bridge("Star hook",W::Start,G::Draw,26,S::Gun,6),
   Apex("Aphelion snare",W::Dash,G::Draw,26,G::Spell,14,31)}},
 {"Starfall","Use hero power, then land a shot to set up Suns blast.",{
   Body("Twin eye",S::Accuracy,6,11),
   Quick("Cinder ritual",W::Hero,G::Spell,7,14,53),
   Signature("Starfall dance",S::Haste,6,14),
   Chain("Suns blast",W::Hero,W::Shot,G::Nova,10,22,74),
   Bridge("Meteor ash",W::Finish,G::Burn,30,S::Rate,7),
   Apex("Twin ash",W::Shot,G::Burn,30,G::Spell,14,42)}}
},
// Sharpshooter
{
 {"Long barrel","Take a hit, then land a shot to set up Long gale.",{
   Body("Rifled cadence",S::Rate,3,7),
   Quick("Barrel loader",W::Hurt,G::Reload,3,6,50),
   Signature("Picture dance",S::Haste,6,14),
   Chain("Long gale",W::Hurt,W::Shot,G::Damage,20,42,83),
   Bridge("Sight pack",W::Finish,G::Ammo,21,S::Accuracy,11),
   Apex("Rifled blast",W::Reload,G::Damage,50,G::Reload,6,46)}},
 {"Range card","Reload, then land a gun crit to set up Card veil.",{
   Body("Range burst",S::Gun,3,6),
   Quick("Sight rack",W::Crit,G::Reload,3,6,50),
   Signature("Parallax reign",S::Life,8,18),
   Chain("Card veil",W::Reload,W::Crit,G::Barrier,5,10,71),
   Bridge("Picture latch",W::Start,G::Reload,9,S::Armor,5),
   Apex("Range bubble",W::Reload,G::Barrier,13,G::Damage,42,32)}},
 {"Eagle eye","Get an assist, then cast a spell to set up Sight roar.",{
   Body("Eye step",S::Speed,3,7),
   Quick("Picture slide",W::Assist,G::Reload,3,6,49),
   Signature("Eagle will",S::Power,11,24),
   Chain("Sight roar",W::Assist,W::Cast,G::Damage,20,42,56),
   Bridge("Spotter trail",W::Finish,G::Bond,24,S::Strike,12),
   Apex("Eye crash",W::Cast,G::Damage,50,G::Reload,6,30)}}
},
// Gunsmith
{
 {"Proof house","Land a shot, then reload to set up Proof flare.",{
   Body("Anvil flurry",S::Rate,3,7),
   Quick("House wave",W::Shot,G::Damage,20,42,51),
   Signature("Iron will",S::Power,11,24),
   Chain("Proof flare",W::Shot,W::Reload,G::Nova,10,22,76),
   Bridge("Round move",W::Finish,G::Art,18,S::Armor,5),
   Apex("Anvil blast",W::Reload,G::Nova,25,G::HP,6,47)}},
 {"Spare parts","Land a gun crit, then reload to set up Parts lock.",{
   Body("Spare line",S::Accuracy,6,11),
   Quick("Proof gale",W::Crit,G::Damage,20,42,64),
   Signature("Rivet pulse",S::Haste,6,14),
   Chain("Parts lock",W::Crit,W::Reload,G::Reload,3,6,72),
   Bridge("Round cinder",W::Start,G::Burn,30,S::Gun,6),
   Apex("Spare torch",W::Crit,G::Burn,30,G::Ammo,17,36)}},
 {"Gun oil","Evade, then land a shot to set up Proof cache.",{
   Body("Oil step",S::Strike,6,12),
   Quick("Round wave",W::Dash,G::Damage,20,42,68),
   Signature("Gun watch",S::Life,8,18),
   Chain("Proof cache",W::Dash,W::Shot,G::Ammo,8,17,58),
   Bridge("Greased blast",W::Finish,G::Damage,50,S::Speed,7),
   Apex("Oil path",W::Melee,G::Dash,15,G::Ammo,17,39)}}
},
// Musketeer
{
 {"Volley drill","Reload, then land a gun crit to set up Volley flame.",{
   Body("Platoon shell",S::Gun,3,6),
   Quick("Drill move",W::Crit,G::Art,7,14,54),
   Signature("Volley call",S::Haste,6,14),
   Chain("Volley flame",W::Reload,W::Crit,G::Burn,14,26,77),
   Bridge("Fire turn",W::Finish,G::Art,18,S::Accuracy,11),
   Apex("Platoon coal",W::Reload,G::Burn,30,G::Reload,6,31)}},
 {"Bayonet","Strike in melee, then evade to set up Fire blast.",{
   Body("Bayonet shell",S::Armor,2,5),
   Quick("Bayonet stagger",W::Reload,G::Stun,4,8,66),
   Signature("Socket force",S::Power,11,24),
   Chain("Fire blast",W::Melee,W::Dash,G::Damage,20,42,55),
   Bridge("Rank turn",W::Start,G::Art,18,S::Strike,12),
   Apex("Bayonet burst",W::Kill,G::Damage,50,G::HP,6,30)}},
 {"Drum beat","Get an assist, then cast a spell to set up Fire stance.",{
   Body("Beat step",S::Speed,3,7),
   Quick("Drummer shell",W::Assist,G::Barrier,5,10,49),
   Signature("Drum march",S::Life,8,18),
   Chain("Fire stance",W::Assist,W::Cast,G::Art,7,14,70),
   Bridge("Drummer bell",W::Finish,G::Reply,22,S::Rate,7),
   Apex("Beat collar",W::Reload,G::Pet,21,G::Art,14,43)}}
},
// Outrider
{
 {"Quick draw","Evade, then land a gun crit to set up Quick heel.",{
   Body("Revolver coat",S::Armor,2,5),
   Quick("Draw halt",W::Kill,G::Stun,4,8,53),
   Signature("Door spark",S::Haste,6,14),
   Chain("Quick heel",W::Dash,W::Crit,G::Dash,6,12,79),
   Bridge("Revolving roar",W::Start,G::Damage,50,S::Speed,7),
   Apex("Revolver blast",W::Dash,G::Damage,50,G::Dash,12,37)}},
 {"Dust trail","Evade, then strike in melee to set up Trail shield.",{
   Body("Dust point",S::Strike,6,12),
   Quick("Revolving haze",W::Crit,G::Blind,6,12,63),
   Signature("Outlaw march",S::Life,8,18),
   Chain("Trail shield",W::Dash,W::Melee,G::Guard,7,14,81),
   Bridge("Door lock",W::Start,G::Reload,9,S::Gun,6),
   Apex("Dust wing",W::Dash,G::Cape,30,G::Blind,12,48)}},
 {"Hot brass","Land a shot, then reload to set up Revolving torch.",{
   Body("Brass scope",S::Accuracy,6,11),
   Quick("Door stride",W::Reload,G::Dash,6,12,61),
   Signature("Hot spirit",S::Power,11,24),
   Chain("Revolving torch",W::Shot,W::Reload,G::Burn,14,26,63),
   Bridge("Cartridge drum",W::Finish,G::Ammo,21,S::Rate,7),
   Apex("Brass coal",W::Crit,G::Burn,30,G::Dash,12,30)}}
},
// Bombardier
{
 {"Shelling","Reload, then trigger Nova to set up Shelling stance.",{
   Body("Siege rush",S::Rate,3,7),
   Quick("Air sun",W::Hero,G::Nova,10,22,56),
   Signature("Cinder core",S::Power,11,24),
   Chain("Shelling stance",W::Reload,W::Nova,G::Art,7,14,65),
   Bridge("Strike coal",W::Start,G::Burn,30,S::Strike,12),
   Apex("Siege torch",W::Shot,G::Burn,30,G::Damage,42,36)}},
 {"Airburst","Trigger Nova, then reload to set up Air bloom.",{
   Body("Airburst guard",S::Armor,2,5),
   Quick("Strike pulse",W::Reload,G::Damage,20,42,66),
   Signature("Flak breath",S::Life,8,18),
   Chain("Air bloom",W::Nova,W::Reload,G::Nova,10,22,57),
   Bridge("Iron turn",W::Finish,G::Art,18,S::Speed,7),
   Apex("Airburst path",W::Nova,G::Art,18,G::Nova,22,39)}},
 {"Shaped charge","Reload, then land a shot to set up Air form.",{
   Body("Charge grip",S::Accuracy,6,11),
   Quick("Strike cinder",W::Reload,G::Burn,14,26,62),
   Signature("Shaped clock",S::Haste,6,14),
   Chain("Air form",W::Reload,W::Shot,G::Art,7,14,71),
   Bridge("Shrapnel ember",W::Finish,G::Burn,30,S::Gun,6),
   Apex("Charge roar",W::Shot,G::Damage,50,G::Art,14,31)}}
},
// Scattergunner
{
 {"Snake eyes","Strike in melee, then reload to set up Snake blast.",{
   Body("Buckshot burst",S::Gun,3,6),
   Quick("Eyes veil",W::Reload,G::Barrier,5,10,64),
   Signature("Choke reserve",S::Life,8,18),
   Chain("Snake blast",W::Melee,W::Reload,G::Damage,20,42,71),
   Bridge("Full bolt",W::Finish,G::Reload,9,S::Accuracy,11),
   Apex("Buckshot pulse",W::Melee,G::Damage,50,G::Barrier,10,46)}},
 {"Blunderbuss","Land a gun crit, then reload to set up Full blaze.",{
   Body("Blunderbuss rush",S::Rate,3,7),
   Quick("Choke dome",W::Crit,G::Barrier,5,10,66),
   Signature("Scattershot drive",S::Power,11,24),
   Chain("Full blaze",W::Crit,W::Reload,G::Burn,14,26,77),
   Bridge("Cinder veil",W::Start,G::Barrier,13,S::Speed,7),
   Apex("Blunderbuss torch",W::Reload,G::Burn,30,G::Damage,42,47)}},
 {"Brush guard","Trigger Nova, then reload to set up Full veil.",{
   Body("Guard blade",S::Strike,6,12),
   Quick("Choke shove",W::Nova,G::Impulse,11,21,67),
   Signature("Brush sweep",S::Haste,6,14),
   Chain("Full veil",W::Nova,W::Reload,G::Barrier,5,10,83),
   Bridge("Stock wake",W::Start,G::Impulse,27,S::Armor,5),
   Apex("Guard blast",W::Reload,G::Damage,50,G::Barrier,10,45)}}
},
// Railgunner
{
 {"Cap bank","Trigger Nova, then land a shot to set up Cap pool.",{
   Body("Cathode gait",S::Speed,3,7),
   Quick("Bank wire",W::Nova,G::Arc,13,25,45),
   Signature("Driver rhythm",S::Life,8,18),
   Chain("Cap pool",W::Nova,W::Shot,G::Mana,5,11,83),
   Bridge("Coil word",W::Finish,G::Spell,18,S::Accuracy,11),
   Apex("Cathode chant",W::Cast,G::Spell,18,G::Arc,25,39)}},
 {"Arc chamber","Cast a spell, then land a shot to set up Chamber arc.",{
   Body("Arc fire",S::Rate,3,7),
   Quick("Coil belt",W::Nova,G::Ammo,8,17,66),
   Signature("Polarity call",S::Haste,6,14),
   Chain("Chamber arc",W::Cast,W::Shot,G::Arc,13,25,60),
   Bridge("Driver move",W::Start,G::Art,18,S::Gun,6),
   Apex("Arc spark",W::Shot,G::Arc,30,G::Ammo,17,39)}},
 {"Iron dust","Use Heal, then cast a spell to set up Coil gale.",{
   Body("Dust guard",S::Armor,2,5),
   Quick("Driver shells",W::Heal,G::Ammo,8,17,67),
   Signature("Iron force",S::Power,11,24),
   Chain("Coil gale",W::Heal,W::Cast,G::Damage,20,42,74),
   Bridge("Ferrite pack",W::Start,G::Ammo,21,S::Strike,12),
   Apex("Dust blast",W::Cast,G::Damage,50,G::HP,6,30)}}
},
// Bowyer
{
 {"War bow","Land a shot, then score a kill to set up War cache.",{
   Body("Yewwood grip",S::Accuracy,6,11),
   Quick("Bow salve",W::Kill,G::Heal,10,21,56),
   Signature("Leaf pulse",S::Haste,6,14),
   Chain("War cache",W::Shot,W::Kill,G::Ammo,8,17,77),
   Bridge("Broadhead heart",W::Start,G::HP,8,S::Rate,7),
   Apex("Yewwood nectar",W::Crit,G::HP,8,G::Heal,21,48)}},
 {"Bowstring","Cast a spell, then land a shot to set up Broadhead wall.",{
   Body("Bowstring pace",S::Speed,3,7),
   Quick("Leaf aid",W::Hero,G::Heal,10,21,68),
   Signature("Braided might",S::Power,11,24),
   Chain("Broadhead wall",W::Cast,W::Shot,G::Guard,7,14,83),
   Bridge("Root move",W::Finish,G::Art,18,S::Strike,12),
   Apex("Bowstring bloom",W::Kill,G::HP,8,G::Heal,21,47)}},
 {"Flight fletch","Score a kill, then cast a spell to set up Broadhead remedy.",{
   Body("Fletch slug",S::Gun,3,6),
   Quick("Iron nest",W::Kill,G::Bond,9,18,65),
   Signature("Flight reserve",S::Life,8,18),
   Chain("Broadhead remedy",W::Kill,W::Cast,G::Heal,10,21,63),
   Bridge("Falcon voice",W::Finish,G::Reply,22,S::Armor,5),
   Apex("Fletch burst",W::Assist,G::Damage,50,G::Heal,21,29)}}
},
// Saboteur
{
 {"Quiet steps","Evade, then reload to set up Quiet flash.",{
   Body("Footfall guard",S::Armor,2,5),
   Quick("Step fog",W::Reload,G::Blind,6,12,45),
   Signature("Fuse reign",S::Life,8,18),
   Chain("Quiet flash",W::Dash,W::Reload,G::Nova,10,22,77),
   Bridge("Silent oath",W::Finish,G::Hero,24,S::Rate,7),
   Apex("Footfall flare",W::Reload,G::Nova,25,G::Blind,12,35)}},
 {"Sabotage","Take a hit, then strike in melee to set up Silent flame.",{
   Body("Sabotage caliber",S::Gun,3,6),
   Quick("Fuse salute",W::Reload,G::Hero,9,19,67),
   Signature("Detonator core",S::Power,11,24),
   Chain("Silent flame",W::Hurt,W::Melee,G::Burn,14,26,58),
   Bridge("Cinder call",W::Start,G::Hero,24,S::Accuracy,11),
   Apex("Sabotage coal",W::Reload,G::Burn,30,G::Guard,14,37)}},
 {"Egress","Evade, then land a shot to set up Fuse mist.",{
   Body("Silent fang",S::Strike,6,12),
   Quick("Night sign",W::Dash,G::Hero,9,19,55),
   Signature("Egress pulse",S::Haste,6,14),
   Chain("Fuse mist",W::Dash,W::Shot,G::Blind,6,12,76),
   Bridge("Escape skid",W::Start,G::Dash,15,S::Speed,7),
   Apex("Silent dusk",W::Reload,G::Blind,15,G::Hero,19,39)}}
},
// Dragoon
{
 {"Wing spear","Evade, then strike in melee to set up Wing mirror.",{
   Body("Lancer swing",S::Strike,6,12),
   Quick("Spear hem",W::Hero,G::Cape,12,23,52),
   Signature("Lance sweep",S::Haste,6,14),
   Chain("Wing mirror",W::Dash,W::Melee,G::Barrier,5,10,68),
   Bridge("Sky sash",W::Finish,G::Cape,30,S::Armor,5),
   Apex("Lancer dome",W::Shot,G::Barrier,13,G::Dash,12,36)}},
 {"Pike line","Strike in melee, then evade to set up Line cover.",{
   Body("Pike trail",S::Speed,3,7),
   Quick("Sky fold",W::Kill,G::Cape,12,23,54),
   Signature("Pikeman charge",S::Power,11,24),
   Chain("Line cover",W::Melee,W::Dash,G::Guard,7,14,66),
   Bridge("Lance fold",W::Finish,G::Cape,30,S::Accuracy,11),
   Apex("Pike roar",W::Kill,G::Damage,50,G::Stun,8,28)}},
 {"Cloud step","Strike in melee, then land a shot to set up Sky halo.",{
   Body("Step shell",S::Gun,3,6),
   Quick("Lance hem",W::Shot,G::Cape,12,23,46),
   Signature("Cloud reign",S::Life,8,18),
   Chain("Sky halo",W::Melee,W::Shot,G::Barrier,5,10,60),
   Bridge("Sunward hem",W::Finish,G::Cape,30,S::Rate,7),
   Apex("Step guard",W::Dash,G::Barrier,13,G::Dash,12,33)}}
},
// Swordmaster
{
 {"First cut","Strike in melee, then evade to set up First turn.",{
   Body("Scabbard edge",S::Strike,6,12),
   Quick("Cut roar",W::Kill,G::Damage,20,42,47),
   Signature("Cuts might",S::Power,11,24),
   Chain("First turn",W::Melee,W::Dash,G::Art,7,14,76),
   Bridge("Seven halt",W::Start,G::Stun,10,S::Rate,7),
   Apex("Scabbard balm",W::Dash,G::HP,8,G::Art,14,37)}},
 {"True parry","Take a hit, then strike in melee to set up Parry gale.",{
   Body("True padding",S::Armor,2,5),
   Quick("Seven path",W::Hurt,G::Art,7,14,68),
   Signature("Rapier march",S::Life,8,18),
   Chain("Parry gale",W::Hurt,W::Melee,G::Impulse,11,21,76),
   Bridge("Cuts stance",W::Finish,G::Art,18,S::Gun,6),
   Apex("True veil",W::Nova,G::Barrier,13,G::Guard,14,37)}},
 {"Sword storm","Evade, then strike in melee to set up Seven mind.",{
   Body("Storm course",S::Speed,3,7),
   Quick("Cuts turn",W::Kill,G::Art,7,14,48),
   Signature("Sword clock",S::Haste,6,14),
   Chain("Seven mind",W::Dash,W::Melee,G::Mana,5,11,74),
   Bridge("Claymore halt",W::Start,G::Stun,10,S::Accuracy,11),
   Apex("Storm roar",W::Kill,G::Damage,50,G::Art,14,45)}}
},
// Reaver
{
 {"War axe","Strike in melee, then score a kill to set up War nectar.",{
   Body("Execution gait",S::Speed,3,7),
   Quick("Axe eclipse",W::Kill,G::Blind,6,12,46),
   Signature("Keel dance",S::Haste,6,14),
   Chain("War nectar",W::Melee,W::Kill,G::HP,3,6,78),
   Bridge("Crimson fog",W::Finish,G::Blind,15,S::Strike,12),
   Apex("Execution slam",W::Melee,G::Stun,10,G::HP,6,35)}},
 {"Plunder","Evade, then strike in melee to set up Crimson cycle.",{
   Body("Plunder burst",S::Gun,3,6),
   Quick("Keel torrent",W::Kill,G::Soak,16,31,55),
   Signature("Boarding might",S::Power,11,24),
   Chain("Crimson cycle",W::Dash,W::Melee,G::Spell,7,14,73),
   Bridge("Brine feed",W::Finish,G::Reload,9,S::Rate,7),
   Apex("Plunder path",W::Shot,G::Dash,15,G::HP,6,47)}},
 {"Severance","Cast a spell, then trigger Nova to set up Keel path.",{
   Body("Crimson gauge",S::Accuracy,6,11),
   Quick("Night tonic",W::Cast,G::HP,3,6,62),
   Signature("Severance rhythm",S::Life,8,18),
   Chain("Keel path",W::Cast,W::Nova,G::Art,7,14,73),
   Bridge("Keel shade",W::Start,G::Blind,15,S::Armor,5),
   Apex("Crimson dust",W::Kill,G::Blind,15,G::HP,6,29)}}
},
// Shieldbearer
{
 {"Tower shield","Take a hit, then strike in melee to set up Tower herb.",{
   Body("Pavise eye",S::Accuracy,6,11),
   Quick("Shield shock",W::Heal,G::Damage,20,42,62),
   Signature("Rush will",S::Power,11,24),
   Chain("Tower herb",W::Hurt,W::Melee,G::Heal,10,21,60),
   Bridge("Shield mail",W::Finish,G::Guard,17,S::Speed,7),
   Apex("Pavise nectar",W::Melee,G::HP,8,G::Heal,21,45)}},
 {"Ram plate","Evade, then strike in melee to set up Plate oath.",{
   Body("Ram thrust",S::Strike,6,12),
   Quick("Shield kit",W::Dash,G::Heal,10,21,62),
   Signature("Battering reserve",S::Life,8,18),
   Chain("Plate oath",W::Dash,W::Melee,G::Hero,9,19,55),
   Bridge("Rush cloak",W::Start,G::Cape,30,S::Gun,6),
   Apex("Ram crash",W::Melee,G::Damage,50,G::Heal,21,38)}},
 {"Vow steel","Strike in melee, then take a hit to set up Shield shell.",{
   Body("Steel guard",S::Armor,2,5),
   Quick("Rush clinic",W::Nova,G::Heal,10,21,52),
   Signature("Vow spring",S::Haste,6,14),
   Chain("Shield shell",W::Melee,W::Hurt,G::Barrier,5,10,76),
   Bridge("Oath shove",W::Finish,G::Impulse,27,S::Rate,7),
   Apex("Steel bubble",W::Melee,G::Barrier,13,G::Heal,21,40)}}
},
// Pitfighter
{
 {"Uppercut","Strike in melee, then land a gun crit to set up Uppercut remedy.",{
   Body("Prizefighter fist",S::Strike,6,12),
   Quick("Title ash",W::Kill,G::Burn,14,26,44),
   Signature("Cinder drive",S::Power,11,24),
   Chain("Uppercut remedy",W::Melee,W::Crit,G::HP,3,6,62),
   Bridge("Bout ash",W::Start,G::Burn,30,S::Armor,5),
   Apex("Prizefighter halt",W::Dash,G::Stun,10,G::HP,6,35)}},
 {"Footwork","Evade, then strike in melee to set up Title remedy.",{
   Body("Footwork carbine",S::Gun,3,6),
   Quick("Bout relief",W::Shot,G::HP,3,6,54),
   Signature("Boxer pulse",S::Haste,6,14),
   Chain("Title remedy",W::Dash,W::Melee,G::Heal,10,21,67),
   Bridge("Night mist",W::Finish,G::Blind,15,S::Speed,7),
   Apex("Footwork veil",W::Crit,G::Blind,15,G::HP,6,29)}},
 {"Rope line","Land a gun crit, then trigger Nova to set up Title roar.",{
   Body("Line rhythm",S::Rate,3,7),
   Quick("Bout tonic",W::Crit,G::HP,3,6,46),
   Signature("Rope rhythm",S::Life,8,18),
   Chain("Title roar",W::Crit,W::Nova,G::Damage,20,42,75),
   Bridge("Ringside mind",W::Start,G::Mana,16,S::Accuracy,11),
   Apex("Line blast",W::Melee,G::Damage,50,G::Spell,14,38)}}
},
// Executioner
{
 {"Great blade","Land a gun crit, then strike in melee to set up Great helm.",{
   Body("Headsman plate",S::Armor,2,5),
   Quick("Blade bell",W::Crit,G::Stun,4,8,68),
   Signature("Verdict spark",S::Haste,6,14),
   Chain("Great helm",W::Crit,W::Melee,G::Guard,7,14,70),
   Bridge("Last remedy",W::Start,G::HP,8,S::Speed,7),
   Apex("Headsman net",W::Melee,G::Draw,26,G::Guard,14,45)}},
 {"Gallows","Cast a spell, then land a shot to set up Verdict aid.",{
   Body("Last flurry",S::Rate,3,7),
   Quick("Night dust",W::Cast,G::Blind,6,12,54),
   Signature("Gallows rhythm",S::Life,8,18),
   Chain("Verdict aid",W::Cast,W::Shot,G::Heal,10,21,66),
   Bridge("Dark daze",W::Start,G::Blind,15,S::Strike,12),
   Apex("Last rune",W::Nova,G::Spell,18,G::Guard,14,30)}},
 {"Sentence","Strike in melee, then land a shot to set up Verdict wave.",{
   Body("Last aim",S::Accuracy,6,11),
   Quick("Iron mail",W::Melee,G::Guard,7,14,54),
   Signature("Sentence engine",S::Power,11,24),
   Chain("Verdict wave",W::Melee,W::Shot,G::Damage,20,42,82),
   Bridge("Verdict flash",W::Finish,G::Nova,25,S::Gun,6),
   Apex("Last wave",W::Nova,G::Damage,50,G::Guard,14,32)}}
},
// Whipmaster
{
 {"Crack whip","Strike in melee, then evade to set up Crack belt.",{
   Body("Rawhide sprint",S::Speed,3,7),
   Quick("Whip path",W::Kill,G::Dash,6,12,56),
   Signature("Whip dance",S::Haste,6,14),
   Chain("Crack belt",W::Melee,W::Dash,G::Ammo,8,17,60),
   Bridge("Reel thunder",W::Finish,G::Arc,30,S::Strike,12),
   Apex("Rawhide wire",W::Dash,G::Arc,30,G::Dash,12,34)}},
 {"Long lash","Cast a spell, then land a shot to set up Lash heel.",{
   Body("Long fire",S::Rate,3,7),
   Quick("Reel net",W::Nova,G::Draw,10,20,49),
   Signature("Lariat reserve",S::Life,8,18),
   Chain("Lash heel",W::Cast,W::Shot,G::Dash,6,12,64),
   Bridge("Reel hook",W::Finish,G::Draw,26,S::Accuracy,11),
   Apex("Long ritual",W::Shot,G::Spell,18,G::Dash,12,40)}},
 {"Return knot","Strike in melee, then land a shot to set up Reel cape.",{
   Body("Knot caliber",S::Gun,3,6),
   Quick("Knot snare",W::Melee,G::Draw,10,20,48),
   Signature("Return core",S::Power,11,24),
   Chain("Reel cape",W::Melee,W::Shot,G::Cape,12,23,65),
   Bridge("Slipknot grasp",W::Start,G::Draw,26,S::Armor,5),
   Apex("Knot cape",W::Dash,G::Cape,30,G::Reload,6,30)}}
},
// Pikewarden
{
 {"Pike wall","Land a shot, then take a hit to set up Pike sap.",{
   Body("Bramble eye",S::Accuracy,6,11),
   Quick("Wall helm",W::Nova,G::Guard,7,14,48),
   Signature("Wall reign",S::Life,8,18),
   Chain("Pike sap",W::Shot,W::Hurt,G::HP,3,6,58),
   Bridge("Wall route",W::Finish,G::Art,18,S::Rate,7),
   Apex("Bramble relief",W::Cast,G::HP,8,G::Guard,14,47)}},
 {"Braced haft","Take a hit, then strike in melee to set up Haft bloom.",{
   Body("Braced fist",S::Strike,6,12),
   Quick("Wall wave",W::Hurt,G::Impulse,11,21,51),
   Signature("Halberd core",S::Power,11,24),
   Chain("Haft bloom",W::Hurt,W::Melee,G::HP,3,6,55),
   Bridge("Halberd wave",W::Finish,G::Impulse,27,S::Armor,5),
   Apex("Braced blast",W::Nova,G::Damage,50,G::Barrier,10,31)}},
 {"Field stakes","Land a shot, then trigger Nova to set up Wall shield.",{
   Body("Stakes shot",S::Gun,3,6),
   Quick("Stake wake",W::Shot,G::Impulse,11,21,44),
   Signature("Field call",S::Haste,6,14),
   Chain("Wall shield",W::Shot,W::Nova,G::Guard,7,14,84),
   Bridge("Stake kick",W::Start,G::Impulse,27,S::Speed,7),
   Apex("Stakes sap",W::Hurt,G::HP,8,G::Ammo,17,28)}}
},
// Hammerhand
{
 {"Hammerhead","Strike in melee, then trigger Nova to set up Hammerhead art.",{
   Body("Maul cadence",S::Rate,3,7),
   Quick("Iron flood",W::Melee,G::Soak,16,31,48),
   Signature("Brine reserve",S::Life,8,18),
   Chain("Hammerhead art",W::Melee,W::Nova,G::Art,7,14,56),
   Bridge("Tide flare",W::Start,G::Nova,25,S::Accuracy,11),
   Apex("Maul blast",W::Reload,G::Damage,50,G::Soak,31,30)}},
 {"Shaking ground","Cast a spell, then land a shot to set up Ground oath.",{
   Body("Shaking gait",S::Speed,3,7),
   Quick("Iron nova",W::Assist,G::Nova,10,22,59),
   Signature("Tremor clock",S::Haste,6,14),
   Chain("Ground oath",W::Cast,W::Shot,G::Hero,9,19,84),
   Bridge("Tide mist",W::Finish,G::Soak,36,S::Gun,6),
   Apex("Shaking shower",W::Nova,G::Soak,36,G::Nova,22,38)}},
 {"Block and turn","Take a hit, then trigger Nova to set up Turn shove.",{
   Body("Turn fist",S::Strike,6,12),
   Quick("Iron splash",W::Hurt,G::Soak,16,31,48),
   Signature("Block charge",S::Power,11,24),
   Chain("Turn shove",W::Hurt,W::Nova,G::Impulse,11,21,63),
   Bridge("Mallet flash",W::Start,G::Nova,25,S::Armor,5),
   Apex("Block wall",W::Hurt,G::Guard,17,G::Soak,31,37)}}
},
// Bladesinger
{
 {"Harmonic edge","Land a shot, then strike in melee to set up Harmonic chalice.",{
   Body("Tuning flight",S::Speed,3,7),
   Quick("Edge bell",W::Shot,G::Stun,4,8,60),
   Signature("Steel clock",S::Haste,6,14),
   Chain("Harmonic chalice",W::Shot,W::Melee,G::Mana,5,11,65),
   Bridge("Singing daze",W::Finish,G::Stun,10,S::Strike,12),
   Apex("Tuning shell",W::Kill,G::Barrier,13,G::Mana,11,36)}},
 {"Two step","Strike in melee, then evade to set up Step font.",{
   Body("Two guard",S::Armor,2,5),
   Quick("Singing mirror",W::Kill,G::Barrier,5,10,48),
   Signature("Ballroom spirit",S::Power,11,24),
   Chain("Step font",W::Melee,W::Dash,G::Mana,5,11,58),
   Bridge("Steel leap",W::Start,G::Dash,15,S::Gun,6),
   Apex("Two tonic",W::Shot,G::HP,8,G::Mana,11,40)}},
 {"Fanfare","Cast a spell, then trigger Nova to set up Steel rampart.",{
   Body("Singing fire",S::Rate,3,7),
   Quick("Solar veil",W::Cast,G::Barrier,5,10,49),
   Signature("Fanfare span",S::Life,8,18),
   Chain("Steel rampart",W::Cast,W::Nova,G::Guard,7,14,56),
   Bridge("Crescendo halo",W::Finish,G::Barrier,13,S::Accuracy,11),
   Apex("Singing chant",W::Shot,G::Spell,18,G::Mana,11,48)}}
},
// Nightblade
{
 {"Shade knife","Land a gun crit, then evade to set up Shade dusk.",{
   Body("Phantom gauge",S::Accuracy,6,11),
   Quick("Knife voice",W::Crit,G::Reply,9,18,59),
   Signature("Call drive",S::Power,11,24),
   Chain("Shade dusk",W::Crit,W::Dash,G::Blind,6,12,55),
   Bridge("Curtain voice",W::Start,G::Reply,22,S::Rate,7),
   Apex("Phantom haze",W::Dash,G::Blind,15,G::Ammo,17,41)}},
 {"Silencer","Take a hit, then strike in melee to set up Curtain dusk.",{
   Body("Silencer shell",S::Armor,2,5),
   Quick("Call bell",W::Hurt,G::Reply,9,18,44),
   Signature("Muffled spark",S::Haste,6,14),
   Chain("Curtain dusk",W::Hurt,W::Melee,G::Blind,6,12,81),
   Bridge("Night cry",W::Finish,G::Reply,22,S::Strike,12),
   Apex("Silencer dusk",W::Hurt,G::Blind,15,G::Guard,14,30)}},
 {"Night wings","Cast a spell, then land a gun crit to set up Curtain shade.",{
   Body("Wing slug",S::Gun,3,6),
   Quick("Call signal",W::Cast,G::Reply,9,18,66),
   Signature("Night span",S::Life,8,18),
   Chain("Curtain shade",W::Cast,W::Crit,G::Blind,6,12,72),
   Bridge("Raven collar",W::Start,G::Pet,21,S::Speed,7),
   Apex("Wing eclipse",W::Assist,G::Blind,15,G::Reply,18,34)}}
},
// Tactician
{
 {"Cross lanes","Reload, then land a shot to set up Cross remedy.",{
   Body("Flanking volley",S::Rate,3,7),
   Quick("Lanes pack",W::Nova,G::Pet,9,18,61),
   Signature("Move force",S::Power,11,24),
   Chain("Cross remedy",W::Reload,W::Shot,G::HP,3,6,76),
   Bridge("Pincer wing",W::Start,G::Pet,21,S::Armor,5),
   Apex("Flanking pulse",W::Reload,G::Damage,50,G::Nova,22,28)}},
 {"Sandbags","Use Heal, then take a hit to set up Pincer pulse.",{
   Body("Sandbags gauge",S::Accuracy,6,11),
   Quick("Move hunt",W::Heal,G::Pet,9,18,56),
   Signature("Defender march",S::Life,8,18),
   Chain("Pincer pulse",W::Heal,W::Hurt,G::Damage,20,42,77),
   Bridge("Iron pack",W::Start,G::Pet,21,S::Strike,12),
   Apex("Sandbags gale",W::Shot,G::Damage,50,G::HP,6,40)}},
 {"Signal flag","Cast a spell, then trigger Nova to set up Pincer halo.",{
   Body("Flag rush",S::Speed,3,7),
   Quick("Move call",W::Cast,G::Pet,9,18,57),
   Signature("Signal cycle",S::Haste,6,14),
   Chain("Pincer halo",W::Cast,W::Nova,G::Barrier,5,10,78),
   Bridge("Standard hunt",W::Finish,G::Pet,21,S::Gun,6),
   Apex("Flag shield",W::Nova,G::Barrier,13,G::Spell,14,48)}}
},
// Valkyrie
{
 {"Flight line","Evade, then land a shot to set up Flight volt.",{
   Body("Wingtip slug",S::Gun,3,6),
   Quick("Line wing",W::Crit,G::Cape,12,23,46),
   Signature("Charge reign",S::Life,8,18),
   Chain("Flight volt",W::Dash,W::Shot,G::Arc,13,25,81),
   Bridge("Winged fold",W::Start,G::Cape,30,S::Rate,7),
   Apex("Wingtip bolt",W::Dash,G::Arc,30,G::Ammo,17,46)}},
 {"Bright shield","Use Heal, then take a hit to set up Shield halo.",{
   Body("Bright eye",S::Accuracy,6,11),
   Quick("Winged hem",W::Cast,G::Cape,12,23,45),
   Signature("Aegis might",S::Power,11,24),
   Chain("Shield halo",W::Heal,W::Hurt,G::Barrier,5,10,60),
   Bridge("Charge balm",W::Start,G::Heal,25,S::Armor,5),
   Apex("Bright halo",W::Hurt,G::Barrier,13,G::Cape,23,37)}},
 {"Lightning dive","Strike in melee, then land a shot to set up Winged lever.",{
   Body("Dive swing",S::Strike,6,12),
   Quick("Charge cape",W::Melee,G::Cape,12,23,44),
   Signature("Lightning spring",S::Haste,6,14),
   Chain("Winged lever",W::Melee,W::Shot,G::Reload,3,6,67),
   Bridge("Skyrider bolt",W::Start,G::Arc,30,S::Speed,7),
   Apex("Dive thunder",W::Dash,G::Arc,30,G::Cape,23,39)}}
},
// Harrier
{
 {"Rapid advance","Evade, then reload to set up Rapid nectar.",{
   Body("Runner tempo",S::Rate,3,7),
   Quick("Advance spring",W::Hero,G::Reload,3,6,49),
   Signature("Breach charge",S::Power,11,24),
   Chain("Rapid nectar",W::Dash,W::Reload,G::HP,3,6,63),
   Bridge("Rolling feed",W::Finish,G::Reload,9,S::Gun,6),
   Apex("Runner remedy",W::Reload,G::HP,8,G::Damage,42,30)}},
 {"Cover hop","Evade, then strike in melee to set up Hop fang.",{
   Body("Cover edge",S::Strike,6,12),
   Quick("Rolling bolt",W::Heal,G::Reload,3,6,63),
   Signature("Vaulting cycle",S::Haste,6,14),
   Chain("Hop fang",W::Dash,W::Melee,G::Pet,9,18,59),
   Bridge("Breach hem",W::Start,G::Cape,30,S::Accuracy,11),
   Apex("Cover sap",W::Melee,G::HP,8,G::Reload,6,35)}},
 {"Hook shot","Cast a spell, then evade to set up Rolling spark.",{
   Body("Shot flight",S::Speed,3,7),
   Quick("Breach lever",W::Nova,G::Reload,3,6,55),
   Signature("Hook watch",S::Life,8,18),
   Chain("Rolling spark",W::Cast,W::Dash,G::Spell,7,14,82),
   Bridge("Barbed blast",W::Start,G::Damage,50,S::Armor,5),
   Apex("Shot wave",W::Shot,G::Damage,50,G::Spell,14,36)}}
},
// Warden
{
 {"Gate watch","Take a hit, then land a shot to set up Gate blast.",{
   Body("Sentinel hide",S::Armor,2,5),
   Quick("Watch shield",W::Hurt,G::Barrier,5,10,63),
   Signature("Barrier core",S::Power,11,24),
   Chain("Gate blast",W::Hurt,W::Shot,G::Nova,10,22,64),
   Bridge("Force gale",W::Finish,G::Impulse,27,S::Accuracy,11),
   Apex("Sentinel flare",W::Hurt,G::Nova,25,G::Barrier,10,35)}},
 {"Shield drill","Use Heal, then take a hit to set up Drill cover.",{
   Body("Shield trail",S::Speed,3,7),
   Quick("Force dome",W::Heal,G::Barrier,5,10,45),
   Signature("Watchtower pulse",S::Haste,6,14),
   Chain("Drill cover",W::Heal,W::Hurt,G::Guard,7,14,58),
   Bridge("Barrier bloom",W::Finish,G::HP,8,S::Gun,6),
   Apex("Shield tonic",W::Heal,G::HP,8,G::Barrier,10,39)}},
 {"Response","Land a shot, then trigger Nova to set up Barrier tonic.",{
   Body("Force step",S::Strike,6,12),
   Quick("Solar mirror",W::Shot,G::Barrier,5,10,48),
   Signature("Response reserve",S::Life,8,18),
   Chain("Barrier tonic",W::Shot,W::Nova,G::HP,3,6,74),
   Bridge("Deflection blast",W::Start,G::Impulse,27,S::Rate,7),
   Apex("Force wall",W::Hurt,G::Guard,17,G::Barrier,10,32)}}
},
// Falconer
{
 {"High flight","Land a shot, then cast a spell to set up High collar.",{
   Body("Peregrine caliber",S::Gun,3,6),
   Quick("Flight roar",W::Assist,G::Damage,20,42,68),
   Signature("Return reserve",S::Life,8,18),
   Chain("High collar",W::Shot,W::Cast,G::Pet,9,18,62),
   Bridge("Hunter verse",W::Finish,G::Duet,22,S::Speed,7),
   Apex("Peregrine pact",W::Shot,G::Bond,24,G::Pet,18,29)}},
 {"Hood and jess","Cast a spell, then land a shot to set up Hood den.",{
   Body("Hood rhythm",S::Rate,3,7),
   Quick("Jess bond",W::Cast,G::Duet,9,18,60),
   Signature("Jess clock",S::Haste,6,14),
   Chain("Hood den",W::Cast,W::Shot,G::Pet,9,18,69),
   Bridge("Hunter friend",W::Start,G::Bond,24,S::Accuracy,11),
   Apex("Hood halo",W::Nova,G::Barrier,13,G::Pet,18,40)}},
 {"Aerial turn","Get an assist, then land a shot to set up Hunter roar.",{
   Body("Turn point",S::Strike,6,12),
   Quick("Return pack",W::Assist,G::Pet,9,18,53),
   Signature("Aerial engine",S::Power,11,24),
   Chain("Hunter roar",W::Assist,W::Shot,G::Damage,20,42,70),
   Bridge("Pinion oath",W::Finish,G::Bond,24,S::Armor,5),
   Apex("Turn burst",W::Melee,G::Damage,50,G::Pet,18,29)}}
},
// Kennelmaster
{
 {"First scent","Get an assist, then strike in melee to set up First relief.",{
   Body("Tracker rhythm",S::Rate,3,7),
   Quick("Scent heart",W::Cast,G::Bond,9,18,55),
   Signature("Sprint season",S::Life,8,18),
   Chain("First relief",W::Assist,W::Melee,G::HP,3,6,82),
   Bridge("Pack bell",W::Finish,G::Reply,22,S::Speed,7),
   Apex("Tracker heart",W::Melee,G::HP,8,G::Bond,18,43)}},
 {"Bite and hold","Take a hit, then strike in melee to set up Hold call.",{
   Body("Bite padding",S::Armor,2,5),
   Quick("Hold friend",W::Hurt,G::Bond,9,18,51),
   Signature("Canine sweep",S::Haste,6,14),
   Chain("Hold call",W::Hurt,W::Melee,G::Reply,9,18,75),
   Bridge("Pack chorus",W::Finish,G::Duet,22,S::Strike,12),
   Apex("Bite remedy",W::Melee,G::HP,8,G::Guard,14,32)}},
 {"Running pack","Strike in melee, then land a shot to set up Pack bloom.",{
   Body("Pack rounds",S::Gun,3,6),
   Quick("Sprint pact",W::Melee,G::Bond,9,18,50),
   Signature("Running charge",S::Power,11,24),
   Chain("Pack bloom",W::Melee,W::Shot,G::HP,3,6,75),
   Bridge("Kennel signal",W::Finish,G::Reply,22,S::Accuracy,11),
   Apex("Pack tonic",W::Melee,G::HP,8,G::Dash,12,48)}}
},
// Reefcaller
{
 {"Foam trail","Get an assist, then cast a spell to set up Foam shower.",{
   Body("Dolphin tempo",S::Rate,3,7),
   Quick("Trail reply",W::Shot,G::Reply,9,18,53),
   Signature("Brine spark",S::Haste,6,14),
   Chain("Foam shower",W::Assist,W::Cast,G::Soak,16,31,84),
   Bridge("Pair pact",W::Finish,G::Bond,24,S::Speed,7),
   Apex("Dolphin flood",W::Assist,G::Soak,36,G::Reply,18,35)}},
 {"Surf song","Use Heal, then take a hit to set up Song mist.",{
   Body("Surf shell",S::Armor,2,5),
   Quick("Dolphin instinct",W::Heal,G::Reply,9,18,49),
   Signature("Seashell charge",S::Power,11,24),
   Chain("Song mist",W::Heal,W::Hurt,G::Soak,16,31,66),
   Bridge("Pair trust",W::Finish,G::Bond,24,S::Gun,6),
   Apex("Surf flood",W::Hurt,G::Soak,36,G::Reply,18,38)}},
 {"Bubble guard","Take a hit, then get an assist to set up Dolphin surge.",{
   Body("Guard sight",S::Accuracy,6,11),
   Quick("Pair bell",W::Assist,G::Reply,9,18,61),
   Signature("Bubble reign",S::Life,8,18),
   Chain("Dolphin surge",W::Hurt,W::Assist,G::Soak,16,31,57),
   Bridge("Pearl harmony",W::Start,G::Duet,22,S::Strike,12),
   Apex("Guard shower",W::Cast,G::Soak,36,G::Reply,18,46)}}
},
// Nestwarden
{
 {"Brood guard","Use Heal, then cast a spell to set up Brood bubble.",{
   Body("Hatchling shell",S::Gun,3,6),
   Quick("Guard chorus",W::Assist,G::Duet,9,18,67),
   Signature("Solar watch",S::Life,8,18),
   Chain("Brood bubble",W::Heal,W::Cast,G::Barrier,5,10,58),
   Bridge("Light nest",W::Start,G::Bond,24,S::Rate,7),
   Apex("Hatchling mirror",W::Cast,G::Barrier,13,G::Duet,18,28)}},
 {"Soft bedding","Use Heal, then take a hit to set up Bedding tonic.",{
   Body("Soft flight",S::Speed,3,7),
   Quick("Brood chant",W::Hurt,G::Duet,9,18,67),
   Signature("Downy clock",S::Haste,6,14),
   Chain("Bedding tonic",W::Heal,W::Hurt,G::Heal,10,21,71),
   Bridge("Light hunt",W::Finish,G::Pet,21,S::Accuracy,11),
   Apex("Soft relief",W::Hurt,G::HP,8,G::Duet,18,31)}},
 {"Nest alarm","Reload, then land a shot to set up Brood mirror.",{
   Body("Alarm padding",S::Armor,2,5),
   Quick("Light song",W::Reload,G::Duet,9,18,47),
   Signature("Nest will",S::Power,11,24),
   Chain("Brood mirror",W::Reload,W::Shot,G::Barrier,5,10,58),
   Bridge("Heron friend",W::Start,G::Bond,24,S::Strike,12),
   Apex("Alarm bubble",W::Assist,G::Barrier,13,G::Duet,18,42)}}
},
// Swarmwright
{
 {"Apiary","Get an assist, then land a shot to set up Apiary storm.",{
   Body("Honeycomb line",S::Accuracy,6,11),
   Quick("Hive answer",W::Reload,G::Reply,9,18,67),
   Signature("Arc might",S::Power,11,24),
   Chain("Apiary storm",W::Assist,W::Shot,G::Arc,13,25,67),
   Bridge("Signal hunt",W::Finish,G::Pet,21,S::Armor,5),
   Apex("Honeycomb flash",W::Shot,G::Arc,30,G::Nova,22,29)}},
 {"Swarm mind","Land a shot, then cast a spell to set up Mind friend.",{
   Body("Swarm step",S::Speed,3,7),
   Quick("Hive arc",W::Assist,G::Arc,13,25,58),
   Signature("Worker season",S::Life,8,18),
   Chain("Mind friend",W::Shot,W::Cast,G::Bond,9,18,80),
   Bridge("Signal harmony",W::Start,G::Duet,22,S::Gun,6),
   Apex("Swarm nest",W::Cast,G::Bond,24,G::Pet,18,30)}},
 {"Hornet sting","Get an assist, then cast a spell to set up Hive wing.",{
   Body("Sting surge",S::Rate,3,7),
   Quick("Signal answer",W::Nova,G::Reply,9,18,46),
   Signature("Hornet clock",S::Haste,6,14),
   Chain("Hive wing",W::Assist,W::Cast,G::Pet,9,18,63),
   Bridge("Wasp instinct",W::Start,G::Reply,22,S::Strike,12),
   Apex("Sting thunder",W::Nova,G::Arc,30,G::Pet,18,41)}}
},
// Beastbinder
{
 {"Leashcraft","Trigger Nova, then land a shot to set up Leashcraft pair.",{
   Body("Moonlit aim",S::Accuracy,6,11),
   Quick("Moon veil",W::Assist,G::Blind,6,12,60),
   Signature("Night core",S::Power,11,24),
   Chain("Leashcraft pair",W::Nova,W::Shot,G::Bond,9,18,75),
   Bridge("Leash bond",W::Start,G::Duet,22,S::Rate,7),
   Apex("Moonlit book",W::Shot,G::Spell,18,G::Bond,18,40)}},
 {"Spirit bond","Get an assist, then land a shot to set up Bond dust.",{
   Body("Spirit shot",S::Gun,3,6),
   Quick("Moon pair",W::Shot,G::Bond,9,18,59),
   Signature("Guardian dance",S::Haste,6,14),
   Chain("Bond dust",W::Assist,W::Shot,G::Blind,6,12,67),
   Bridge("Leash dance",W::Start,G::Duet,22,S::Speed,7),
   Apex("Spirit haze",W::Assist,G::Blind,15,G::Bond,18,39)}},
 {"Shared shadow","Evade, then land a shot to set up Moon lever.",{
   Body("Shadow cut",S::Strike,6,12),
   Quick("Leash oath",W::Dash,G::Bond,9,18,52),
   Signature("Shared rhythm",S::Life,8,18),
   Chain("Moon lever",W::Dash,W::Shot,G::Reload,3,6,76),
   Bridge("Familiar chorus",W::Finish,G::Duet,22,S::Armor,5),
   Apex("Shadow dusk",W::Assist,G::Blind,15,G::Dash,12,37)}}
},
// Sailmaker
{
 {"Spinnaker","Cast a spell, then evade to set up Full hem.",{
   Body("Spinnaker thrust",S::Strike,6,12),
   Quick("Sail shower",W::Shot,G::Soak,16,31,66),
   Signature("Wave call",S::Haste,6,14),
   Chain("Full hem",W::Cast,W::Dash,G::Cape,12,23,71),
   Bridge("Brine splash",W::Start,G::Soak,36,S::Gun,6),
   Apex("Spinnaker heel",W::Shot,G::Dash,15,G::Cape,23,47)}},
 {"Rigging","Cast a spell, then land a shot to set up Sail nova.",{
   Body("Full focus",S::Accuracy,6,11),
   Quick("Brine mist",W::Dash,G::Soak,16,31,68),
   Signature("Rigging rhythm",S::Life,8,18),
   Chain("Sail nova",W::Cast,W::Shot,G::Nova,10,22,59),
   Bridge("Wave charm",W::Finish,G::Spell,18,S::Rate,7),
   Apex("Full word",W::Cast,G::Spell,18,G::Cape,23,47)}},
 {"Fair winds","Cast a spell, then trigger Nova to set up Full cloak.",{
   Body("Winds step",S::Speed,3,7),
   Quick("Sail mist",W::Cast,G::Soak,16,31,51),
   Signature("Fair charge",S::Power,11,24),
   Chain("Full cloak",W::Cast,W::Nova,G::Cape,12,23,78),
   Bridge("Aftwind style",W::Start,G::Art,18,S::Armor,5),
   Apex("Winds spark",W::Dash,G::Spell,18,G::Cape,23,44)}}
},
// Stormwing
{
 {"Silver lining","Score a kill, then reload to set up Silver bloom.",{
   Body("Cloudbank plate",S::Armor,2,5),
   Quick("Lining volt",W::Kill,G::Arc,13,25,62),
   Signature("Silver span",S::Life,8,18),
   Chain("Silver bloom",W::Kill,W::Reload,G::HP,3,6,60),
   Bridge("Cloak mantle",W::Start,G::Cape,30,S::Speed,7),
   Apex("Cloudbank bloom",W::Reload,G::HP,8,G::Arc,25,41)}},
 {"Live hem","Cast a spell, then land a shot to set up Hem pact.",{
   Body("Live fire",S::Rate,3,7),
   Quick("Cloak hem",W::Reload,G::Cape,12,23,58),
   Signature("Stitched cycle",S::Haste,6,14),
   Chain("Hem pact",W::Cast,W::Shot,G::Class,7,15,62),
   Bridge("Hem skid",W::Finish,G::Dash,15,S::Accuracy,11),
   Apex("Live spark",W::Shot,G::Arc,30,G::HP,6,36)}},
 {"Thunder cape","Evade, then land a shot to set up Cloak helm.",{
   Body("Cape fang",S::Strike,6,12),
   Quick("Wingsail harmony",W::Dash,G::Duet,9,18,51),
   Signature("Thunder drive",S::Power,11,24),
   Chain("Cloak helm",W::Dash,W::Shot,G::Guard,7,14,55),
   Bridge("Wingsail thread",W::Finish,G::Cape,30,S::Gun,6),
   Apex("Cape thunder",W::Shot,G::Arc,30,G::Guard,14,30)}}
},
// Firetail
{
 {"Sun train","Cast a spell, then land a shot to set up Sun instinct.",{
   Body("Firetail step",S::Speed,3,7),
   Quick("Train oath",W::Crit,G::Bond,9,18,63),
   Signature("Sun dance",S::Haste,6,14),
   Chain("Sun instinct",W::Cast,W::Shot,G::Reply,9,18,55),
   Bridge("Trailing sprint",W::Start,G::Dash,15,S::Rate,7),
   Apex("Firetail blaze",W::Shot,G::Burn,30,G::Cape,23,40)}},
 {"Heat screen","Use Heal, then take a hit to set up Screen fire.",{
   Body("Heat grip",S::Accuracy,6,11),
   Quick("Trailing heel",W::Heal,G::Dash,6,12,57),
   Signature("Veiled breath",S::Life,8,18),
   Chain("Screen fire",W::Heal,W::Hurt,G::Burn,14,26,55),
   Bridge("Sun hem",W::Start,G::Cape,30,S::Armor,5),
   Apex("Heat coal",W::Crit,G::Burn,30,G::HP,6,29)}},
 {"Flame runner","Evade, then land a shot to set up Trailing ash.",{
   Body("Runner bore",S::Gun,3,6),
   Quick("Sun fold",W::Dash,G::Cape,12,23,64),
   Signature("Flame spirit",S::Power,11,24),
   Chain("Trailing ash",W::Dash,W::Shot,G::Burn,14,26,56),
   Bridge("Phoenix vault",W::Finish,G::Dash,15,S::Strike,12),
   Apex("Runner ember",W::Crit,G::Burn,30,G::Cape,23,28)}}
},
// Veilkeeper
{
 {"Cloak fold","Evade, then cast a spell to set up Cloak sash.",{
   Body("Velour carbine",S::Gun,3,6),
   Quick("Fold daze",W::Shot,G::Blind,6,12,45),
   Signature("Veil drive",S::Power,11,24),
   Chain("Cloak sash",W::Dash,W::Cast,G::Cape,12,23,63),
   Bridge("Vanishing shade",W::Start,G::Blind,15,S::Speed,7),
   Apex("Velour pace",W::Dash,G::Dash,15,G::Reload,6,29)}},
 {"Inner veil","Strike in melee, then evade to set up Veil dust.",{
   Body("Inner guard",S::Armor,2,5),
   Quick("Vanishing strike",W::Cast,G::Stun,4,8,61),
   Signature("Satin watch",S::Life,8,18),
   Chain("Veil dust",W::Melee,W::Dash,G::Blind,6,12,60),
   Bridge("Night cloak",W::Start,G::Cape,30,S::Strike,12),
   Apex("Inner shade",W::Kill,G::Blind,15,G::Stun,8,39)}},
 {"Blind side","Use Heal, then cast a spell to set up Vanishing fold.",{
   Body("Side grip",S::Accuracy,6,11),
   Quick("Veil daze",W::Heal,G::Blind,6,12,55),
   Signature("Blind clock",S::Haste,6,14),
   Chain("Vanishing fold",W::Heal,W::Cast,G::Cape,12,23,73),
   Bridge("Masking dusk",W::Start,G::Blind,15,S::Rate,7),
   Apex("Side remedy",W::Heal,G::HP,8,G::Cape,23,37)}}
},
// Sunweaver
{
 {"Gilded trim","Evade, then use Heal to set up Gilded mirror.",{
   Body("Golden step",S::Speed,3,7),
   Quick("Trim fold",W::Hurt,G::Cape,12,23,45),
   Signature("Trim spring",S::Haste,6,14),
   Chain("Gilded mirror",W::Dash,W::Heal,G::Barrier,5,10,78),
   Bridge("Thread bloom",W::Start,G::HP,8,S::Armor,5),
   Apex("Golden halo",W::Heal,G::Barrier,13,G::Cape,23,39)}},
 {"Sun stitch","Cast a spell, then land a shot to set up Stitch dome.",{
   Body("Sun flurry",S::Rate,3,7),
   Quick("Thread hem",W::Heal,G::Cape,12,23,50),
   Signature("Solar drive",S::Power,11,24),
   Chain("Stitch dome",W::Cast,W::Shot,G::Barrier,5,10,64),
   Bridge("Thread fount",W::Finish,G::Mana,16,S::Gun,6),
   Apex("Sun guard",W::Shot,G::Barrier,13,G::Cape,23,28)}},
 {"Sunburst","Cast a spell, then use Heal to set up Sunburst wall.",{
   Body("Thread line",S::Accuracy,6,11),
   Quick("Day mantle",W::Nova,G::Cape,12,23,51),
   Signature("Sunburst season",S::Life,8,18),
   Chain("Sunburst wall",W::Cast,W::Heal,G::Barrier,5,10,76),
   Bridge("Radiant wing",W::Finish,G::Cape,30,S::Strike,12),
   Apex("Thread bubble",W::Cast,G::Barrier,13,G::Spell,14,40)}}
},
// Tailwind
{
 {"Wind rider","Evade, then strike in melee to set up Wind bell.",{
   Body("Gliding carbine",S::Gun,3,6),
   Quick("Rider lure",W::Shot,G::Draw,10,20,68),
   Signature("Lift might",S::Power,11,24),
   Chain("Wind bell",W::Dash,W::Melee,G::Stun,4,8,60),
   Bridge("Lift bolt",W::Finish,G::Reload,9,S::Speed,7),
   Apex("Gliding path",W::Shot,G::Dash,15,G::Draw,20,35)}},
 {"Slipstream","Strike in melee, then evade to set up Star mantle.",{
   Body("Lift plate",S::Armor,2,5),
   Quick("Turn hook",W::Kill,G::Draw,10,20,67),
   Signature("Slipstream season",S::Life,8,18),
   Chain("Star mantle",W::Melee,W::Dash,G::Cape,12,23,57),
   Bridge("Star snare",W::Start,G::Draw,26,S::Rate,7),
   Apex("Lift remedy",W::Kill,G::HP,8,G::Cape,23,33)}},
 {"Air pocket","Take a hit, then trigger Nova to set up Lift sash.",{
   Body("Pocket blade",S::Strike,6,12),
   Quick("Pocket lure",W::Hurt,G::Draw,10,20,51),
   Signature("Air dance",S::Haste,6,14),
   Chain("Lift sash",W::Hurt,W::Nova,G::Cape,12,23,75),
   Bridge("Updraft loop",W::Start,G::Draw,26,S::Accuracy,11),
   Apex("Pocket shield",W::Hurt,G::Guard,17,G::Cape,23,28)}}
},
// Apothecary
{
 {"Tincture","Cast a spell, then use Heal to set up Tincture wall.",{
   Body("Herbal coat",S::Armor,2,5),
   Quick("Healing tonic",W::Hurt,G::HP,3,6,48),
   Signature("Leaf season",S::Life,8,18),
   Chain("Tincture wall",W::Cast,W::Heal,G::Guard,7,14,84),
   Bridge("Mist pulse",W::Finish,G::Heal,25,S::Accuracy,11),
   Apex("Herbal wall",W::Hurt,G::Guard,17,G::HP,6,31)}},
 {"Salve","Use Heal, then take a hit to set up Mist store.",{
   Body("Healing sprint",S::Speed,3,7),
   Quick("Leaf heart",W::Heal,G::HP,3,6,58),
   Signature("Salve sweep",S::Haste,6,14),
   Chain("Mist store",W::Heal,W::Hurt,G::Ammo,8,17,79),
   Bridge("Root bloom",W::Start,G::HP,8,S::Gun,6),
   Apex("Healing guard",W::Cast,G::Guard,17,G::Heal,21,34)}},
 {"Thorn tonic","Reload, then land a shot to set up Mist helm.",{
   Body("Healing rush",S::Rate,3,7),
   Quick("Leaf relief",W::Reload,G::HP,3,6,48),
   Signature("Tonic will",S::Power,11,24),
   Chain("Mist helm",W::Reload,W::Shot,G::Guard,7,14,70),
   Bridge("Thorn flare",W::Finish,G::Nova,25,S::Strike,12),
   Apex("Healing ray",W::Heal,G::Nova,25,G::HP,6,46)}}
},
// Chaplain
{
 {"First rite","Take a hit, then use Heal to set up First heart.",{
   Body("Chapel guard",S::Armor,2,5),
   Quick("Rite helm",W::Heal,G::Guard,7,14,56),
   Signature("Ground spark",S::Haste,6,14),
   Chain("First heart",W::Hurt,W::Heal,G::HP,3,6,63),
   Bridge("Sacred cover",W::Finish,G::Guard,17,S::Gun,6),
   Apex("Chapel shell",W::Heal,G::Barrier,13,G::HP,6,30)}},
 {"Radiance","Cast a spell, then land a shot to set up Sacred blast.",{
   Body("Radiance pace",S::Speed,3,7),
   Quick("Ground fort",W::Cast,G::Guard,7,14,59),
   Signature("Hallowed season",S::Life,8,18),
   Chain("Sacred blast",W::Cast,W::Shot,G::Damage,20,42,55),
   Bridge("Solar wall",W::Start,G::Barrier,13,S::Rate,7),
   Apex("Radiance veil",W::Cast,G::Barrier,13,G::Guard,14,39)}},
 {"Oath song","Use hero power, then cast a spell to set up Sacred guard.",{
   Body("Song focus",S::Accuracy,6,11),
   Quick("Ground plate",W::Hero,G::Guard,7,14,62),
   Signature("Oath will",S::Power,11,24),
   Chain("Sacred guard",W::Hero,W::Cast,G::Barrier,5,10,68),
   Bridge("Blessing sap",W::Finish,G::HP,8,S::Strike,12),
   Apex("Song bubble",W::Cast,G::Barrier,13,G::Heal,21,38)}}
},
// Alchemist
{
 {"Volatile brew","Cast a spell, then reload to set up Volatile chalice.",{
   Body("Reagent plate",S::Armor,2,5),
   Quick("Brew blaze",W::Cast,G::Burn,14,26,51),
   Signature("Point span",S::Life,8,18),
   Chain("Volatile chalice",W::Cast,W::Reload,G::Mana,5,11,63),
   Bridge("Boiling balm",W::Start,G::Heal,25,S::Accuracy,11),
   Apex("Reagent nectar",W::Cast,G::HP,8,G::Mana,11,30)}},
 {"Catalysis","Land a shot, then reload to set up Boiling soul.",{
   Body("Catalysis shell",S::Gun,3,6),
   Quick("Point flood",W::Crit,G::Soak,16,31,45),
   Signature("Solvent pulse",S::Haste,6,14),
   Chain("Boiling soul",W::Shot,W::Reload,G::Mana,5,11,82),
   Bridge("Brine surge",W::Finish,G::Soak,36,S::Speed,7),
   Apex("Catalysis stock",W::Shot,G::Ammo,21,G::Mana,11,43)}},
 {"Flask trap","Trigger Nova, then land a shot to set up Boiling spark.",{
   Body("Trap rush",S::Rate,3,7),
   Quick("Point soul",W::Nova,G::Mana,5,11,56),
   Signature("Flask might",S::Power,11,24),
   Chain("Boiling spark",W::Nova,W::Shot,G::Burn,14,26,83),
   Bridge("Retort roar",W::Start,G::Damage,50,S::Strike,12),
   Apex("Trap blaze",W::Reload,G::Burn,30,G::Mana,11,29)}}
},
// Oracle
{
 {"Forecast","Cast a spell, then land a gun crit to set up Forecast wall.",{
   Body("Foretold volley",S::Rate,3,7),
   Quick("Seeing shout",W::Nova,G::Hero,9,19,49),
   Signature("Solar charge",S::Power,11,24),
   Chain("Forecast wall",W::Cast,W::Crit,G::Barrier,5,10,65),
   Bridge("Star fount",W::Finish,G::Mana,16,S::Speed,7),
   Apex("Foretold veil",W::Crit,G::Barrier,13,G::Spell,14,44)}},
 {"Hour hand","Evade, then strike in melee to set up Hand snow.",{
   Body("Hour fang",S::Strike,6,12),
   Quick("Seeing anchor",W::Crit,G::Draw,10,20,57),
   Signature("Prophet dance",S::Haste,6,14),
   Chain("Hand snow",W::Dash,W::Melee,G::Chill,13,25,72),
   Bridge("Star flare",W::Finish,G::Hero,24,S::Gun,6),
   Apex("Hour heel",W::Dash,G::Dash,15,G::Draw,20,39)}},
 {"Star chart","Score a kill, then land a shot to set up Seeing shell.",{
   Body("Chart grip",S::Accuracy,6,11),
   Quick("Star signal",W::Kill,G::Hero,9,19,66),
   Signature("Star march",S::Life,8,18),
   Chain("Seeing shell",W::Kill,W::Shot,G::Barrier,5,10,56),
   Bridge("Constellation ray",W::Finish,G::Nova,25,S::Armor,5),
   Apex("Chart shield",W::Reload,G::Barrier,13,G::Hero,19,35)}}
},
// Runesmith
{
 {"Steel rune","Cast a spell, then land a shot to set up Steel pause.",{
   Body("Etched course",S::Speed,3,7),
   Quick("Rune sleet",W::Kill,G::Chill,13,25,49),
   Signature("Seal sweep",S::Haste,6,14),
   Chain("Steel pause",W::Cast,W::Shot,G::Stun,4,8,76),
   Bridge("Twin hail",W::Finish,G::Chill,30,S::Strike,12),
   Apex("Etched salve",W::Melee,G::HP,8,G::Art,14,37)}},
 {"Ice tablet","Use hero power, then cast a spell to set up Tablet word.",{
   Body("Ice tempo",S::Rate,3,7),
   Quick("Twin stance",W::Hero,G::Art,7,14,55),
   Signature("Tablet breath",S::Life,8,18),
   Chain("Tablet word",W::Hero,W::Cast,G::Spell,7,14,56),
   Bridge("Seal cold",W::Finish,G::Chill,30,S::Accuracy,11),
   Apex("Ice snow",W::Shot,G::Chill,30,G::Art,14,46)}},
 {"Deep seal","Use Heal, then cast a spell to set up Twin bloom.",{
   Body("Seal hide",S::Armor,2,5),
   Quick("Seal turn",W::Heal,G::Art,7,14,64),
   Signature("Deep engine",S::Power,11,24),
   Chain("Twin bloom",W::Heal,W::Cast,G::HP,3,6,65),
   Bridge("Sigil chill",W::Finish,G::Chill,30,S::Gun,6),
   Apex("Seal chill",W::Shot,G::Chill,30,G::HP,6,38)}}
},
// Dreamcaller
{
 {"Night bloom","Cast a spell, then trigger Nova to set up Night balm.",{
   Body("Dreaming pace",S::Speed,3,7),
   Quick("Bloom word",W::Heal,G::Spell,7,14,68),
   Signature("Night reserve",S::Life,8,18),
   Chain("Night balm",W::Cast,W::Nova,G::Heal,10,21,71),
   Bridge("Sleepwalker fog",W::Finish,G::Blind,15,S::Armor,5),
   Apex("Dreaming fog",W::Hurt,G::Blind,15,G::Spell,14,33)}},
 {"Sleep dust","Cast a spell, then land a shot to set up Dust frost.",{
   Body("Sleep gauge",S::Accuracy,6,11),
   Quick("Sleepwalker haze",W::Nova,G::Blind,6,12,53),
   Signature("Slumber drive",S::Power,11,24),
   Chain("Dust frost",W::Cast,W::Shot,G::Chill,13,25,78),
   Bridge("Night eclipse",W::Finish,G::Blind,15,S::Rate,7),
   Apex("Sleep chalice",W::Cast,G::Mana,16,G::Spell,14,35)}},
 {"Night terror","Strike in melee, then trigger Nova to set up Sleepwalker rune.",{
   Body("Terror edge",S::Strike,6,12),
   Quick("Night dusk",W::Melee,G::Blind,6,12,48),
   Signature("Night call",S::Haste,6,14),
   Chain("Sleepwalker rune",W::Melee,W::Nova,G::Spell,7,14,58),
   Bridge("Nightmare mist",W::Finish,G::Blind,15,S::Gun,6),
   Apex("Terror shield",W::Melee,G::Guard,17,G::Spell,14,39)}}
},
// Cartographer
{
 {"Star compass","Land a shot, then cast a spell to set up Star step.",{
   Body("Compass burst",S::Gun,3,6),
   Quick("Compass pair",W::Melee,G::Duet,9,18,50),
   Signature("Star spring",S::Haste,6,14),
   Chain("Star step",W::Shot,W::Cast,G::Dash,6,12,78),
   Bridge("Map net",W::Finish,G::Draw,26,S::Speed,7),
   Apex("Compass loop",W::Shot,G::Draw,26,G::Duet,18,39)}},
 {"Meridian","Cast a spell, then land a shot to set up Map kick.",{
   Body("Star sight",S::Accuracy,6,11),
   Quick("Star verse",W::Shot,G::Duet,9,18,62),
   Signature("Meridian force",S::Power,11,24),
   Chain("Map kick",W::Cast,W::Shot,G::Impulse,11,21,74),
   Bridge("Orbit line",W::Finish,G::Draw,26,S::Armor,5),
   Apex("Star lure",W::Shot,G::Draw,26,G::Spell,14,40)}},
 {"Survey line","Cast a spell, then trigger Nova to set up Map stock.",{
   Body("Star rush",S::Rate,3,7),
   Quick("Star duet",W::Nova,G::Duet,9,18,47),
   Signature("Line watch",S::Life,8,18),
   Chain("Map stock",W::Cast,W::Nova,G::Ammo,8,17,62),
   Bridge("Survey snare",W::Start,G::Draw,26,S::Strike,12),
   Apex("Star grasp",W::Nova,G::Draw,26,G::Duet,18,34)}}
},
// Machinist
{
 {"Assembly line","Reload, then land a gun crit to set up Assembly move.",{
   Body("Lathe plate",S::Armor,2,5),
   Quick("Line nova",W::Crit,G::Nova,10,22,59),
   Signature("Gun rhythm",S::Life,8,18),
   Chain("Assembly move",W::Reload,W::Crit,G::Art,7,14,68),
   Bridge("Walking bloom",W::Finish,G::Nova,25,S::Accuracy,11),
   Apex("Lathe blast",W::Crit,G::Damage,50,G::Art,14,35)}},
 {"Auto loader","Get an assist, then land a shot to set up Loader collar.",{
   Body("Auto burst",S::Gun,3,6),
   Quick("Walking move",W::Assist,G::Art,7,14,66),
   Signature("Loader spark",S::Haste,6,14),
   Chain("Loader collar",W::Assist,W::Shot,G::Pet,9,18,60),
   Bridge("Gun blast",W::Finish,G::Damage,50,S::Rate,7),
   Apex("Auto wave",W::Assist,G::Damage,50,G::Art,14,40)}},
 {"Bearing race","Reload, then trigger Nova to set up Gun relief.",{
   Body("Walking gait",S::Speed,3,7),
   Quick("Iron art",W::Reload,G::Art,7,14,45),
   Signature("Race spirit",S::Power,11,24),
   Chain("Gun relief",W::Reload,W::Nova,G::HP,3,6,68),
   Bridge("Bearing charm",W::Start,G::Spell,18,S::Strike,12),
   Apex("Walking wave",W::Cast,G::Damage,50,G::Art,14,28)}}
},
// Bombsmith
{
 {"Spark bombs","Land a shot, then trigger Nova to set up Spark blast.",{
   Body("Cluster rhythm",S::Rate,3,7),
   Quick("Bombs star",W::Shot,G::Nova,10,22,60),
   Signature("Arc engine",S::Power,11,24),
   Chain("Spark blast",W::Shot,W::Nova,G::Damage,20,42,80),
   Bridge("Fuse storm",W::Finish,G::Arc,30,S::Armor,5),
   Apex("Cluster storm",W::Shot,G::Arc,30,G::Damage,42,42)}},
 {"Blast shield","Take a hit, then strike in melee to set up Cluster flash.",{
   Body("Shield edge",S::Strike,6,12),
   Quick("Fuse spark",W::Hurt,G::Arc,13,25,45),
   Signature("Blast dance",S::Haste,6,14),
   Chain("Cluster flash",W::Hurt,W::Melee,G::Nova,10,22,63),
   Bridge("Arc thunder",W::Start,G::Arc,30,S::Gun,6),
   Apex("Shield fort",W::Nova,G::Guard,17,G::Nova,22,38)}},
 {"Shaped arc","Land a shot, then cast a spell to set up Cluster book.",{
   Body("Arc scope",S::Accuracy,6,11),
   Quick("Fuse wire",W::Shot,G::Arc,13,25,54),
   Signature("Shaped rhythm",S::Life,8,18),
   Chain("Cluster book",W::Shot,W::Cast,G::Spell,7,14,56),
   Bridge("Fusebox star",W::Start,G::Nova,25,S::Speed,7),
   Apex("Arc ritual",W::Cast,G::Spell,18,G::Mana,11,44)}}
},
// Automaton
{
 {"Dual relay","Reload, then cast a spell to set up Dual star.",{
   Body("Switchboard shell",S::Armor,2,5),
   Quick("Relay latch",W::Cast,G::Reload,3,6,66),
   Signature("Arc clock",S::Haste,6,14),
   Chain("Dual star",W::Reload,W::Cast,G::Nova,10,22,73),
   Bridge("Overclock spark",W::Finish,G::Arc,30,S::Rate,7),
   Apex("Switchboard storm",W::Nova,G::Arc,30,G::Reload,6,37)}},
 {"Drive core","Strike in melee, then evade to set up Core volt.",{
   Body("Drive point",S::Strike,6,12),
   Quick("Overclock rack",W::Dash,G::Reload,3,6,57),
   Signature("Flywheel core",S::Power,11,24),
   Chain("Core volt",W::Melee,W::Dash,G::Arc,13,25,71),
   Bridge("Arc daze",W::Start,G::Stun,10,S::Gun,6),
   Apex("Drive bolt",W::Cast,G::Arc,30,G::Reload,6,39)}},
 {"Arc knuckle","Cast a spell, then reload to set up Overclock flash.",{
   Body("Knuckle sprint",S::Speed,3,7),
   Quick("Arc rack",W::Kill,G::Reload,3,6,68),
   Signature("Arc rhythm",S::Life,8,18),
   Chain("Overclock flash",W::Cast,W::Reload,G::Arc,13,25,84),
   Bridge("Solenoid stagger",W::Finish,G::Stun,10,S::Accuracy,11),
   Apex("Knuckle flash",W::Dash,G::Arc,30,G::Reload,6,37)}}
},
// Clockmaker
{
 {"Counterweight","Reload, then evade to set up Counterweight ice.",{
   Body("Pendulum step",S::Strike,6,12),
   Quick("Rewind instinct",W::Dash,G::Reply,9,18,65),
   Signature("Ice watch",S::Life,8,18),
   Chain("Counterweight ice",W::Reload,W::Dash,G::Chill,13,25,65),
   Bridge("Spring slide",W::Start,G::Reload,9,S::Speed,7),
   Apex("Pendulum snow",W::Dash,G::Chill,30,G::Reply,18,31)}},
 {"Pocket watch","Strike in melee, then evade to set up Watch spark.",{
   Body("Pocket shell",S::Armor,2,5),
   Quick("Rewind signal",W::Kill,G::Reply,9,18,68),
   Signature("Watchmaker spark",S::Haste,6,14),
   Chain("Watch spark",W::Melee,W::Dash,G::Spell,7,14,74),
   Bridge("Spring snow",W::Finish,G::Chill,30,S::Rate,7),
   Apex("Pocket hail",W::Reload,G::Chill,30,G::Reply,18,45)}},
 {"Alarm spring","Strike in melee, then trigger Nova to set up Rewind cold.",{
   Body("Spring bore",S::Gun,3,6),
   Quick("Ice reply",W::Melee,G::Reply,9,18,62),
   Signature("Alarm will",S::Power,11,24),
   Chain("Rewind cold",W::Melee,W::Nova,G::Chill,13,25,61),
   Bridge("Chiming echo",W::Start,G::Reply,22,S::Accuracy,11),
   Apex("Spring sleet",W::Melee,G::Chill,30,G::Guard,14,34)}}
},
// Shipwright
{
 {"Shipyard","Reload, then strike in melee to set up Moving splash.",{
   Body("Shipyard sights",S::Accuracy,6,11),
   Quick("Port oath",W::Reload,G::Bond,9,18,54),
   Signature("Wave season",S::Life,8,18),
   Chain("Moving splash",W::Reload,W::Melee,G::Soak,16,31,68),
   Bridge("Brine pair",W::Start,G::Bond,24,S::Armor,5),
   Apex("Shipyard mist",W::Shot,G::Soak,36,G::Nova,22,44)}},
 {"Pilot cutter","Get an assist, then land a shot to set up Cutter shower.",{
   Body("Pilot lead",S::Gun,3,6),
   Quick("Moving trust",W::Assist,G::Bond,9,18,45),
   Signature("Cutter core",S::Power,11,24),
   Chain("Cutter shower",W::Assist,W::Shot,G::Soak,16,31,59),
   Bridge("Port heart",W::Finish,G::Bond,24,S::Rate,7),
   Apex("Pilot surf",W::Assist,G::Soak,36,G::Pet,18,41)}},
 {"Anchor watch","Land a shot, then trigger Nova to set up Port book.",{
   Body("Moving rush",S::Speed,3,7),
   Quick("Brine trust",W::Nova,G::Bond,9,18,58),
   Signature("Watch spring",S::Haste,6,14),
   Chain("Port book",W::Shot,W::Nova,G::Spell,7,14,82),
   Bridge("Anchor mist",W::Start,G::Soak,36,S::Strike,12),
   Apex("Moving shower",W::Reload,G::Soak,36,G::Bond,18,31)}}
},
