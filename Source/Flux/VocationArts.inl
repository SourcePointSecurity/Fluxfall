// Class and branch order is stable. Each After event is followed by six
// selectable focus events, one for each skill in that branch, in row order.

// Gunner / Belt drive
Power("Thunder spool",
 "Fire eight steel rounds. Reload part of your magazine midway through the volley.",
 "three belted tracer rounds",
 F::Volley,T::Steel,8,3100.f,260.f,2.6f,12.f,0.33f,
 E(B::Half,S::Caster,A::Ammo,17.f),                // Main
 E(B::Open,S::Left,A::Fork,0.21f),                 // Flywheel
 E(B::Impact,S::Right,A::Fork,0.24f),              // Loose links
 E(B::End,S::Caster,A::Ammo,16.f),                 // Spare drum
 E(B::Impact,S::Last,A::Lance,0.43f),              // Belt splice
 E(B::Open,S::Caster,A::Guard,12.f),               // Shrouded feed
 E(B::Half,S::Caster,A::Orbit,0.31f)),             // Iron torrent

// Gunner / Heat sink
Power("Furnace mortar",
 "Drop three shells around your aim. The first hit ignites the landing zone.",
 "vented muzzle with fire plume",
 F::Bombard,T::Fire,3,2650.f,430.f,4.5f,14.f,0.82f,
 E(B::Impact,S::Aim,A::Burn,3.1f),                 // Main
 E(B::Open,S::Origin,A::Repel,1.6f),               // Pressure valve
 E(B::Half,S::Caster,A::Nova,1.5f),                // Hot brass
 E(B::End,S::Last,A::Burst,0.47f),                 // Boiler jacket
 E(B::Half,S::Left,A::Burn,2.6f),                  // Scalding cloud
 E(B::End,S::Aim,A::Repel,2.1f),                   // Blowdown
 E(B::Impact,S::Right,A::Burst,0.66f)),            // Furnace door

// Gunner / Breach team
Power("Bulwark charge",
 "Rush past a front line of enemies. Knock foes away from the path behind you.",
 "a ram cap splitting steel",
 F::Evade,T::Steel,3,640.f,330.f,2.4f,11.f,0.68f,
 E(B::End,S::Origin,A::Repel,2.6f),                // Main
 E(B::Open,S::Aim,A::Stun,0.5f),                   // Link runner
 E(B::Impact,S::Caster,A::Guard,12.f),             // Hard entry
 E(B::Half,S::Caster,A::Evade,0.7f),               // Fresh barrel
 E(B::Impact,S::Last,A::Pull,1.5f),                // Takedown pin
 E(B::Open,S::Caster,A::Orbit,0.22f),              // Drum shield
 E(B::End,S::Caster,A::Lance,0.63f)),              // Walking fire

// Medic / Field surgeon
Power("Surgical light",
 "Bind a target in a strand of light. The first contact heals you.",
 "cross and paired sutures",
 F::Tether,T::Light,5,2320.f,490.f,6.5f,15.f,0.4f,
 E(B::Impact,S::Caster,A::Heal,7.f),               // Main
 E(B::Open,S::Aim,A::Lance,0.37f),                 // Micro optics
 E(B::Impact,S::Caster,A::HealCD,1.7f),            // Suture
 E(B::Half,S::Last,A::Burst,0.4f),                 // Steady pulse
 E(B::End,S::Caster,A::Guard,15.f),                // Second opinion
 E(B::Open,S::Caster,A::Guard,11.f),               // Triage tent
 E(B::Half,S::Caster,A::Heal,8.f)),                // Vital signs

// Medic / Redoubt
Power("Sterile capsule",
 "Raise an ice ward and chill the enemies that crowd your original position.",
 "hospital shield under ice",
 F::Ward,T::Frost,4,1260.f,520.f,6.2f,16.f,0.46f,
 E(B::Open,S::Origin,A::Freeze,3.2f),              // Main
 E(B::Impact,S::Caster,A::Repel,1.4f),             // Cabinet wall
 E(B::Half,S::Caster,A::Freeze,2.f),               // Sterile room
 E(B::End,S::Origin,A::Stun,0.8f),                 // Long shift
 E(B::Impact,S::Caster,A::Ammo,17.f),              // Tight dressing
 E(B::End,S::Caster,A::Ammo,19.f),                 // Night watch
 E(B::Half,S::Nearby,A::Stun,1.2f)),               // Cold compress

// Medic / First responder
Power("Rescue flight",
 "Call in a winged medic. Its final pass clears a path around your pet.",
 "winged drone and beacon",
 F::Summon,T::Light,6,2870.f,450.f,7.5f,17.f,0.37f,
 E(B::End,S::Pet,A::Repel,3.f),                    // Main
 E(B::Open,S::Caster,A::Evade,0.8f),               // Running call
 E(B::Impact,S::Caster,A::Pet,2.f),                // Distress flare
 E(B::Open,S::Caster,A::Hero,1.8f),                // Standby crew
 E(B::Half,S::Pet,A::Lance,0.49f),                 // Air corridor
 E(B::End,S::Caster,A::Evade,1.2f),                // Recovery van
 E(B::End,S::Pet,A::Burst,0.61f)),                 // Evacuation

// Arcanist / Counterspell
Power("Margin notes",
 "Bounce ink bolts through a group. The last hit sends a wave back toward you.",
 "flying ink quill and ink droplets",
 F::Ricochet,T::Shadow,5,2900.f,700.f,3.6f,13.f,0.49f,
 E(B::End,S::Last,A::Return,0.52f),                // Main
 E(B::Open,S::Left,A::Lance,0.36f),                // Runic sights
 E(B::Impact,S::Caster,A::Spell,0.8f),             // Cross script
 E(B::Half,S::Last,A::Fork,0.22f),                 // Long refrain
 E(B::Impact,S::Caster,A::Mana,11.f),              // Answering ink
 E(B::Open,S::Caster,A::Spell,0.8f),               // Opening glyph
 E(B::End,S::Last,A::Orbit,0.31f)),                // Return address

// Arcanist / Nova choir
Power("Choral vortex",
 "Unwind a spiral of light. Its middle note pulls enemies into the vortex.",
 "ring of resonance lines",
 F::Spiral,T::Light,7,2320.f,510.f,5.4f,15.f,0.35f,
 E(B::Half,S::Aim,A::Pull,2.6f),                   // Main
 E(B::Open,S::Right,A::Fork,0.21f),                // Sight reader
 E(B::Impact,S::Caster,A::Nova,1.5f),              // Plucked string
 E(B::End,S::Aim,A::Burst,0.5f),                   // Louder answer
 E(B::Half,S::Caster,A::Hero,1.8f),                // False cadence
 E(B::End,S::Last,A::Shock,3.f),                   // Final note
 E(B::Impact,S::Last,A::Burst,0.63f)),             // Resonator

// Arcanist / Wellspring
Power("Well of stars",
 "Weigh down the pack in a star field. Recover mana when the well collapses.",
 "fountain of star fragments",
 F::Field,T::Gravity,5,2410.f,530.f,6.2f,16.f,0.46f,
 E(B::End,S::Caster,A::Mana,21.f),                 // Main
 E(B::Open,S::Caster,A::Evade,0.7f),               // Gossamer step
 E(B::Half,S::Caster,A::Mana,12.f),                // Loose pages
 E(B::Impact,S::Aim,A::Freeze,2.3f),               // Rapid recital
 E(B::End,S::Caster,A::Spell,1.1f),                // Harvest rite
 E(B::Open,S::Caster,A::Guard,12.f),               // Deep breath
 E(B::Half,S::Aim,A::Fork,0.32f)),                 // Overflow

// Paladin / Oathkeeper
Power("Citadel reply",
 "Meet incoming attacks with radiant counterfire. Your first reply stuns nearby foes.",
 "castle wall reflecting a bolt",
 F::Retaliate,T::Light,4,2440.f,370.f,6.1f,15.f,0.59f,
 E(B::Impact,S::Nearby,A::Stun,1.f),               // Main
 E(B::Open,S::Caster,A::Orbit,0.19f),              // Tempered oath
 E(B::Impact,S::Caster,A::Guard,14.f),             // Knock at dusk
 E(B::Half,S::Origin,A::Repel,1.9f),               // Hold vigil
 E(B::Impact,S::Last,A::Burst,0.51f),              // Answer steel
 E(B::Open,S::Caster,A::HealCD,2.1f),              // Castle gate
 E(B::End,S::Aim,A::Lance,0.69f)),                 // Rebuke

// Paladin / Beacon guard
Power("Lantern march",
 "Circle yourself with lanterns. Your pet pulses with light halfway through the procession.",
 "orbiting procession lamps",
 F::Orbit,T::Light,6,1980.f,380.f,7.3f,16.f,0.36f,
 E(B::Half,S::Pet,A::Burst,0.52f),                 // Main
 E(B::Open,S::Caster,A::Evade,0.7f),               // Procession
 E(B::Impact,S::Pet,A::Freeze,2.3f),               // Field prayer
 E(B::Half,S::Caster,A::Hero,1.7f),                // Matins
 E(B::Impact,S::Caster,A::Pet,2.f),                // Litany
 E(B::End,S::Last,A::Return,0.51f),                // Homeward light
 E(B::End,S::Caster,A::Guard,21.f)),               // Mantle of dawn

// Paladin / Sun hammer
Power("Hammer of noon",
 "Sweep a hammer of sunlight across the front rank. The final blow burns at your aim.",
 "hammer head with sun rays",
 F::Blade,T::Light,3,610.f,410.f,2.9f,13.f,0.81f,
 E(B::End,S::Aim,A::Burn,3.4f),                    // Main
 E(B::Impact,S::Nearby,A::Repel,1.7f),             // War mallet
 E(B::Open,S::Nearby,A::Burn,2.3f),                // Thurible
 E(B::Half,S::Aim,A::Fork,0.24f),                  // Noon bell
 E(B::Impact,S::Caster,A::Nova,1.8f),              // Gold sparks
 E(B::End,S::Right,A::Burst,0.51f),                // Judgment
 E(B::Half,S::Nearby,A::Lance,0.72f)),             // Radiant lash

// Sorcerer / Ember spoke
Power("Ember pinwheel",
 "Spin a wheel of fire over the pack. Two more flames split off to your left.",
 "three spiraling hot embers",
 F::Spiral,T::Fire,6,2650.f,510.f,4.5f,14.f,0.4f,
 E(B::Half,S::Left,A::Fork,0.29f),                 // Main
 E(B::Open,S::Aim,A::Lance,0.39f),                 // Flame tongue
 E(B::Impact,S::Caster,A::Ammo,15.f),              // Hot thumb
 E(B::Half,S::Right,A::Burst,0.48f),               // Flare wheel
 E(B::End,S::Last,A::Burn,3.f),                    // Ash to glass
 E(B::Open,S::Caster,A::Mana,14.f),                // Pilot light
 E(B::End,S::Aim,A::Orbit,0.37f)),                 // Fire carousel

// Sorcerer / Rime spoke
Power("Rime aperture",
 "Frame the pack in an ice gate. A cold snap stuns enemies caught at the first hit.",
 "ice portal with open shutter",
 F::Gate,T::Frost,5,2260.f,475.f,6.4f,15.f,0.42f,
 E(B::Impact,S::Last,A::Stun,0.9f),                // Main
 E(B::Open,S::Caster,A::Guard,13.f),               // Ice scales
 E(B::Half,S::Origin,A::Freeze,2.4f),              // Blue wake
 E(B::End,S::Last,A::Pull,1.7f),                   // Frozen hour
 E(B::Impact,S::Caster,A::Heal,6.f),               // Meltwater
 E(B::End,S::Caster,A::Guard,17.f),                // Rime plate
 E(B::Half,S::Aim,A::Freeze,3.7f)),                // Snow globe

// Sorcerer / Spark spoke
Power("Spark cascade",
 "Send a spark arcing across five targets. A lance fires from the final contact.",
 "jumping lightning arcs",
 F::Ricochet,T::Volt,5,3070.f,750.f,3.1f,13.f,0.51f,
 E(B::End,S::Last,A::Lance,0.61f),                 // Main
 E(B::Open,S::Right,A::Lance,0.37f),               // Live sights
 E(B::Half,S::Caster,A::Mana,12.f),                // Touch arc
 E(B::Half,S::Caster,A::Spell,0.8f),               // Slip ring
 E(B::Impact,S::Left,A::Shock,2.9f),               // Two terminals
 E(B::Open,S::Caster,A::Nova,2.1f),                // Overcharge
 E(B::End,S::Right,A::Fork,0.33f)),                // Thunderwheel

// Fighter / Shield breaker
Power("Splinter rush",
 "Sweep a broad blade around the breach. The first cut sends the front rank flying.",
 "sword splitting a buckler",
 F::Blade,T::Steel,4,565.f,390.f,3.2f,12.f,0.6f,
 E(B::Impact,S::Aim,A::Repel,2.7f),                // Main
 E(B::Open,S::Caster,A::Burst,0.36f),              // Weighted hilt
 E(B::Open,S::Nearby,A::Repel,1.6f),               // Shoulder check
 E(B::Half,S::Caster,A::Orbit,0.23f),              // Broad blade
 E(B::Impact,S::Last,A::Stun,0.8f),                // Guard break
 E(B::Open,S::Caster,A::Guard,13.f),               // Front rank
 E(B::End,S::Aim,A::Lance,0.7f)),                  // Line splitter

// Fighter / Double drill
Power("Cadence drill",
 "Place a twin gun at the breach. A second firing line opens on the right.",
 "twin-bore drill gun",
 F::Turret,T::Steel,8,2040.f,335.f,5.6f,14.f,0.32f,
 E(B::Half,S::Right,A::Fork,0.26f),                // Main
 E(B::Open,S::Left,A::Fork,0.2f),                  // Quick cycle
 E(B::Impact,S::Caster,A::Ammo,16.f),              // Sleeve ammo
 E(B::Half,S::Caster,A::Hero,1.8f),                // Sparring hours
 E(B::Impact,S::Last,A::Return,0.51f),             // Repetition
 E(B::End,S::Caster,A::Ammo,21.f),                 // On the march
 E(B::Half,S::Nearby,A::Burst,0.66f)),             // Bayonet drill

// Fighter / Stone stance
Power("Granite answer",
 "Brace for a steel counterattack. At the last beat, cover your retreat with a shield.",
 "spiked metal counterguard",
 F::Retaliate,T::Steel,3,1780.f,420.f,6.2f,15.f,0.76f,
 E(B::End,S::Caster,A::Guard,19.f),                // Main
 E(B::Open,S::Origin,A::Stun,0.7f),                // Gorget
 E(B::Impact,S::Nearby,A::Fork,0.2f),              // Dent and ding
 E(B::Half,S::Caster,A::Evade,0.9f),               // Stand ready
 E(B::Half,S::Caster,A::Guard,16.f),               // Cold steel
 E(B::End,S::Caster,A::HealCD,2.2f),               // Rear guard
 E(B::Half,S::Caster,A::Repel,3.2f)),              // Last bastion

// Rogue / Night sight
Power("Eclipse shot",
 "Fire a narrow shadow volley. Its first impact splits a second pair of rounds.",
 "black moon and a piercing tracer",
 F::Volley,T::Shadow,4,3750.f,270.f,1.9f,12.f,0.65f,
 E(B::Impact,S::Last,A::Fork,0.27f),               // Main
 E(B::Open,S::Aim,A::Lance,0.38f),                 // Quiet bore
 E(B::End,S::Last,A::Return,0.45f),                // Dead letter
 E(B::Half,S::Right,A::Lance,0.45f),               // Heavy shadow
 E(B::Impact,S::Caster,A::Ammo,19.f),              // Second chamber
 E(B::Open,S::Caster,A::Ammo,18.f),                // Dark adapt
 E(B::End,S::Caster,A::Hero,3.f)),                 // Black powder

// Rogue / Escape artist
Power("Decoy curtain",
 "Leave a shadow at your starting point. It stuns pursuers when the curtain falls.",
 "fading cloak and return arrow",
 F::Recall,T::Shadow,4,1440.f,360.f,4.7f,14.f,0.51f,
 E(B::End,S::Origin,A::Stun,1.1f),                 // Main
 E(B::Open,S::Caster,A::Evade,0.7f),               // Felt soles
 E(B::Open,S::Origin,A::Stun,0.7f),                // Caltrops
 E(B::Half,S::Origin,A::Freeze,2.5f),              // Long blackout
 E(B::Impact,S::Caster,A::Heal,6.f),               // Loose knot
 E(B::End,S::Caster,A::Guard,16.f),                // Smoke screen
 E(B::Half,S::Origin,A::Orbit,0.32f)),             // False trail

// Rogue / Veil knife
Power("Velvet stiletto",
 "Flick a hidden blade at close range. A second cut arcs in from the left.",
 "leaf blade in a dark veil",
 F::Blade,T::Shadow,3,525.f,345.f,2.1f,11.f,0.73f,
 E(B::Half,S::Left,A::Lance,0.52f),                // Main
 E(B::Impact,S::Nearby,A::Burst,0.4f),             // Hidden tooth
 E(B::Impact,S::Caster,A::Mana,13.f),              // Poison well
 E(B::Half,S::Caster,A::Evade,0.9f),               // Dusk falls
 E(B::End,S::Caster,A::Spell,1.1f),                // Steel spell
 E(B::Open,S::Origin,A::Freeze,2.8f),              // Shadow cloak
 E(B::End,S::Last,A::Burn,4.2f)),                  // Night bloom

// Berserker / Red harvest
Power("Crimson reaper",
 "Scythe through the pack with a burning blade. The second swing restores health.",
 "heated sickle cutting a crescent",
 F::Blade,T::Fire,4,570.f,390.f,3.3f,13.f,0.61f,
 E(B::Half,S::Caster,A::Heal,7.f),                 // Main
 E(B::Open,S::Caster,A::Orbit,0.2f),               // Heavy haft
 E(B::Impact,S::Caster,A::Heal,6.f),               // Leech
 E(B::End,S::Caster,A::Hero,1.9f),                 // Extra breath
 E(B::Impact,S::Caster,A::Guard,16.f),             // Grit teeth
 E(B::End,S::Caster,A::Evade,1.2f),                // Aftercare
 E(B::End,S::Nearby,A::Stun,1.2f)),                // Ravenous

// Berserker / Powder keg
Power("Cinder charge",
 "Seed the floor with live powder charges. The first blast electrifies nearby foes.",
 "burning powder barrel",
 F::Mines,T::Fire,3,1710.f,410.f,7.2f,15.f,0.86f,
 E(B::Impact,S::Last,A::Shock,3.3f),               // Main
 E(B::Open,S::Caster,A::Guard,11.f),               // Boar hide
 E(B::Impact,S::Caster,A::Nova,1.7f),              // Rattle cage
 E(B::Half,S::Aim,A::Burst,0.48f),                 // Ruin maker
 E(B::End,S::Last,A::Burn,3.1f),                   // Red dust
 E(B::Open,S::Caster,A::Repel,1.9f),               // War cry
 E(B::Half,S::Nearby,A::Fork,0.33f)),              // Outrage

// Berserker / Pursuit
Power("Hound pursuit",
 "Surge forward with three fiery strikes. Ignite enemies along your starting line.",
 "three heat claws in motion",
 F::Evade,T::Fire,3,730.f,360.f,2.5f,12.f,0.64f,
 E(B::Open,S::Origin,A::Burn,3.f),                 // Main
 E(B::Open,S::Caster,A::Evade,0.7f),               // Long stride
 E(B::Impact,S::Caster,A::Evade,0.9f),             // Eager feet
 E(B::Half,S::Aim,A::Lance,0.48f),                 // Short fuse
 E(B::End,S::Last,A::Return,0.51f),                // Run them down
 E(B::Open,S::Nearby,A::Pull,1.7f),                // First blood
 E(B::End,S::Aim,A::Burst,0.66f)),                 // Wild stride

// Warlock / Blood pact
Power("Sanguine pact",
 "Bind foes in a blood knot. Pull stragglers toward your aim on first contact.",
 "two drops bound by a thread",
 F::Tether,T::Shadow,5,2270.f,575.f,6.6f,15.f,0.46f,
 E(B::Impact,S::Aim,A::Pull,2.7f),                 // Main
 E(B::Open,S::Caster,A::Repel,1.5f),               // Scar tissue
 E(B::Impact,S::Caster,A::Mana,12.f),              // Cut palm
 E(B::Half,S::Last,A::Lance,0.47f),                // Deep wound
 E(B::End,S::Caster,A::Heal,7.f),                  // Debt collector
 E(B::Half,S::Caster,A::Guard,17.f),               // Blood bond
 E(B::End,S::Last,A::Burst,0.69f)),                // Sanguine knot

// Warlock / Marionette
Power("Puppet theatre",
 "Summon a shadow puppet. Your pet fires two extra bolts halfway through the act.",
 "hanging puppet crossbar",
 F::Summon,T::Shadow,7,2940.f,420.f,7.5f,16.f,0.34f,
 E(B::Half,S::Pet,A::Fork,0.31f),                  // Main
 E(B::Open,S::Aim,A::Lance,0.36f),                 // Threaded bore
 E(B::Open,S::Caster,A::Pet,1.7f),                 // Spool
 E(B::Half,S::Last,A::Return,0.4f),                // Long strings
 E(B::Half,S::Caster,A::Hero,2.2f),                // Hand over hand
 E(B::End,S::Right,A::Lance,0.52f),                // Curtain call
 E(B::End,S::Caster,A::Spell,1.5f)),               // Master's hand

// Warlock / Blight
Power("Fever orchard",
 "Catch the pack in a living trap. Burn what remains at the last strike.",
 "toxic flowering pods",
 F::Trap,T::Growth,4,2160.f,460.f,5.9f,14.f,0.55f,
 E(B::End,S::Last,A::Burn,3.5f),                   // Main
 E(B::Open,S::Nearby,A::Burst,0.38f),              // Fever blade
 E(B::Impact,S::Last,A::Shock,2.6f),               // Ailing host
 E(B::Half,S::Caster,A::Spell,0.8f),               // Relapse
 E(B::Half,S::Aim,A::Freeze,2.8f),                 // Fever chills
 E(B::Open,S::Origin,A::Burn,3.f),                 // Plague carrier
 E(B::End,S::Aim,A::Orbit,0.34f)),                 // Red fever

// Necromancer / Honor guard
Power("Spectral watch",
 "Post a spectral rifle at your aim. Its first shot cuts the pet timer.",
 "rifle gripped by spectral hands",
 F::Turret,T::Shadow,8,2750.f,390.f,7.6f,16.f,0.33f,
 E(B::Impact,S::Caster,A::Pet,2.3f),               // Main
 E(B::Open,S::Right,A::Fork,0.21f),                // Rifle salute
 E(B::Half,S::Caster,A::Ammo,16.f),                // Old comrades
 E(B::End,S::Pet,A::Lance,0.45f),                  // Last patrol
 E(B::Half,S::Pet,A::Pull,2.2f),                   // Roll call
 E(B::Open,S::Caster,A::Pet,2.f),                  // Reveille
 E(B::Half,S::Last,A::Fork,0.35f)),                // Firing squad

// Necromancer / Ossuary
Power("Bone sanctuary",
 "Cover the ground in bone armor. When it breaks, splinters drive enemies away.",
 "skeletal dome",
 F::Ward,T::Shadow,5,1770.f,490.f,6.8f,16.f,0.38f,
 E(B::End,S::Aim,A::Repel,2.8f),                   // Main
 E(B::Open,S::Origin,A::Repel,1.6f),               // Bone weave
 E(B::Impact,S::Caster,A::Guard,14.f),             // Rib cage
 E(B::Half,S::Origin,A::Burst,0.46f),              // Ivory ward
 E(B::Half,S::Caster,A::Guard,17.f),               // Pale gate
 E(B::End,S::Aim,A::Stun,0.9f),                    // Tombstone
 E(B::End,S::Last,A::Burst,0.67f)),                // Broken bones

// Necromancer / Grave robbing
Power("Grave spiral",
 "Wind spirits through the pack. The middle of the spiral restores mana.",
 "spiraling spirit skulls",
 F::Spiral,T::Shadow,6,2630.f,495.f,4.9f,14.f,0.41f,
 E(B::Half,S::Caster,A::Mana,18.f),                // Main
 E(B::Open,S::Caster,A::Evade,0.8f),               // Quick shovel
 E(B::Impact,S::Caster,A::Mana,12.f),              // Soul tithe
 E(B::Half,S::Caster,A::Spell,0.9f),               // Grave shift
 E(B::End,S::Caster,A::Hero,2.1f),                 // Unearthed
 E(B::End,S::Caster,A::Spell,1.1f),                // Afterlife
 E(B::Half,S::Last,A::Return,0.61f)),              // Life for life

// Ranger / Glass ridge
Power("Horizon needle",
 "Send three icicles down a long firing lane. The first hit chills the target area.",
 "scope eye and ice needle",
 F::Volley,T::Frost,3,4100.f,230.f,1.8f,11.f,0.77f,
 E(B::Impact,S::Last,A::Freeze,3.4f),              // Main
 E(B::Open,S::Nearby,A::Lance,0.38f),              // Sight picture
 E(B::Impact,S::Caster,A::Guard,12.f),             // Wind reading
 E(B::Half,S::Last,A::Lance,0.49f),                // True bearing
 E(B::End,S::Aim,A::Fork,0.24f),                   // One clean shot
 E(B::Open,S::Aim,A::Repel,2.f),                   // Vantage
 E(B::Impact,S::Caster,A::Hero,2.9f)),             // Clear horizon

// Ranger / Tracker
Power("Kestrel chase",
 "Call a diving hawk. A return wave flies from your pet as the chase ends.",
 "diving hawk",
 F::Summon,T::Growth,7,3160.f,530.f,8.f,17.f,0.35f,
 E(B::End,S::Pet,A::Return,0.56f),                 // Main
 E(B::Open,S::Origin,A::Pull,1.6f),                // Soft tread
 E(B::Half,S::Caster,A::Pet,1.7f),                 // Blood scent
 E(B::Half,S::Pet,A::Orbit,0.23f),                 // Long trail
 E(B::Impact,S::Pet,A::Stun,0.8f),                 // Hand signal
 E(B::End,S::Caster,A::Pet,2.2f),                  // Fresh prints
 E(B::End,S::Caster,A::Ammo,30.f)),                // Bay and chase

// Ranger / Tripwire
Power("Snare lattice",
 "Set a steel snare. The first caught enemy pulls the pack into its wires.",
 "wire trip grid",
 F::Trap,T::Steel,4,2140.f,450.f,5.3f,14.f,0.54f,
 E(B::Impact,S::Last,A::Pull,2.9f),                // Main
 E(B::Open,S::Origin,A::Stun,0.6f),                // Briar coat
 E(B::Open,S::Aim,A::Freeze,2.4f),                 // Snare loop
 E(B::Half,S::Caster,A::Evade,0.8f),               // Second look
 E(B::Half,S::Origin,A::Repel,2.f),                // Slip knot
 E(B::End,S::Last,A::Freeze,3.3f),                 // Ice pit
 E(B::Half,S::Aim,A::Stun,1.2f)),                  // False path

// Engineer / Fire control
Power("Salvo cradle",
 "Plant a charged sentry. The second half opens with a piercing beam.",
 "twin electric sentry",
 F::Turret,T::Volt,9,2880.f,420.f,7.8f,17.f,0.3f,
 E(B::Half,S::Aim,A::Lance,0.56f),                 // Main
 E(B::Open,S::Right,A::Lance,0.37f),               // Traverse
 E(B::End,S::Caster,A::Pet,1.9f),                  // Relay pin
 E(B::Impact,S::Last,A::Fork,0.22f),               // Double charge
 E(B::Impact,S::Caster,A::Hero,2.1f),              // Coaxial mount
 E(B::Open,S::Caster,A::Ammo,19.f),                // Ready rack
 E(B::End,S::Pet,A::Fork,0.36f)),                  // Flechette

// Engineer / Fortification
Power("Rampart screen",
 "Roll out a steel ward and bolster your shield as you take position.",
 "reinforced steel baffle",
 F::Ward,T::Steel,4,1540.f,520.f,7.1f,16.f,0.45f,
 E(B::Open,S::Caster,A::Guard,19.f),               // Main
 E(B::Open,S::Origin,A::Stun,0.6f),                // Flak apron
 E(B::Impact,S::Caster,A::HealCD,1.6f),            // Patch kit
 E(B::Half,S::Nearby,A::Repel,1.9f),               // Endurance test
 E(B::Half,S::Caster,A::Ammo,19.f),                // Rolling shutter
 E(B::End,S::Caster,A::Guard,16.f),                // Welding mask
 E(B::End,S::Caster,A::Heal,9.f)),                 // Bunker crew

// Engineer / Capacitor
Power("Copper portal",
 "Open a copper gate. A closing arc electrifies enemies near its last hit.",
 "linked contacts and magnetism",
 F::Gate,T::Volt,6,2430.f,440.f,5.f,15.f,0.39f,
 E(B::End,S::Last,A::Shock,3.5f),                  // Main
 E(B::Open,S::Left,A::Fork,0.21f),                 // Copper mesh
 E(B::Impact,S::Caster,A::Mana,12.f),              // Stored charge
 E(B::Half,S::Caster,A::Spell,0.9f),               // Quick assembly
 E(B::Impact,S::Right,A::Shock,2.8f),              // Charge dump
 E(B::Open,S::Caster,A::Nova,2.2f),                // Transformer
 E(B::End,S::Aim,A::Burst,0.66f)),                 // Overvoltage

// Gunslinger / Crossfire
Power("Scatter salute",
 "Bounce six shots across the crowd. A final pair sweeps the left flank.",
 "two mirrored ricochets",
 F::Ricochet,T::Steel,6,3180.f,685.f,3.4f,13.f,0.42f,
 E(B::End,S::Left,A::Fork,0.29f),                  // Main
 E(B::Open,S::Left,A::Fork,0.21f),                 // Hair trigger
 E(B::Impact,S::Caster,A::Ammo,14.f),              // Spare rounds
 E(B::End,S::Right,A::Orbit,0.23f),                // Long draw
 E(B::Impact,S::Nearby,A::Lance,0.49f),            // Fan the hammer
 E(B::End,S::Caster,A::Ammo,20.f),                 // Good measure
 E(B::Half,S::Caster,A::Guard,22.f)),              // Two hands

// Gunslinger / Showdown
Power("Silver sunrise",
 "Loose a bright volley. A beam pierces the left flank before the first shot lands.",
 "revolver cylinder halo",
 F::Volley,T::Light,4,3670.f,295.f,2.3f,13.f,0.65f,
 E(B::Open,S::Left,A::Lance,0.51f),                // Main
 E(B::Open,S::Right,A::Lance,0.36f),               // Brass bead
 E(B::Open,S::Caster,A::Hero,1.7f),                // Calling card
 E(B::End,S::Last,A::Burst,0.5f),                  // Heavy grain
 E(B::Half,S::Right,A::Stun,0.8f),                 // No warning
 E(B::Half,S::Aim,A::Stun,0.9f),                   // Narrow eyes
 E(B::End,S::Caster,A::Heal,8.f)),                 // Silver dollar

// Gunslinger / Dust devil
Power("Sirocco step",
 "Cut through a dust cloud. Pull enemies back toward the spot you left.",
 "spinning dust and spur",
 F::Evade,T::Gravity,3,675.f,390.f,2.5f,12.f,0.69f,
 E(B::End,S::Origin,A::Pull,2.5f),                 // Main
 E(B::Open,S::Origin,A::Repel,1.5f),               // Spurred boots
 E(B::Open,S::Caster,A::Ammo,16.f),                // Speed loader
 E(B::Half,S::Caster,A::Hero,1.9f),                // Sundial
 E(B::Impact,S::Caster,A::Nova,1.9f),              // Quick draw
 E(B::End,S::Nearby,A::Repel,2.3f),                // Dust cloud
 E(B::Half,S::Origin,A::Stun,1.2f)),               // High step

// Druid / Orchard
Power("Harvest circle",
 "Grow a healing circle. Collect the last harvest when the field closes.",
 "fruit tree growing in a circle",
 F::Field,T::Growth,6,2050.f,560.f,7.4f,17.f,0.33f,
 E(B::End,S::Caster,A::Heal,9.f),                  // Main
 E(B::Open,S::Origin,A::Pull,1.4f),                // Thick bark
 E(B::Impact,S::Caster,A::Mana,12.f),              // Sweet sap
 E(B::Half,S::Aim,A::Pull,1.8f),                   // Deep roots
 E(B::Half,S::Caster,A::Guard,16.f),               // Fruit season
 E(B::Half,S::Caster,A::Heal,7.f),                 // Late harvest
 E(B::End,S::Caster,A::HealCD,3.1f)),              // Spring rain

// Druid / Thorn wall
Power("Briar rebuke",
 "Turn an enemy attack into a lash of thorns. The first lash chills the pack.",
 "barbed thorn wreath",
 F::Retaliate,T::Growth,4,1500.f,420.f,6.7f,15.f,0.58f,
 E(B::Impact,S::Nearby,A::Freeze,3.2f),            // Main
 E(B::Open,S::Nearby,A::Orbit,0.21f),              // Ironwood
 E(B::Impact,S::Caster,A::Burst,0.41f),            // Burrs
 E(B::End,S::Aim,A::Pull,2.f),                     // Taproot
 E(B::Impact,S::Caster,A::Nova,1.9f),              // Blackthorn
 E(B::Open,S::Nearby,A::Stun,0.9f),                // Sudden growth
 E(B::Half,S::Last,A::Lance,0.69f)),               // Bramble whip

// Druid / Wild garden
Power("Seedling swarm",
 "Scatter explosive seed pods. Your pet gains a second chance to attack.",
 "seeds shedding twin leaves",
 F::Mines,T::Growth,4,2350.f,380.f,6.f,15.f,0.59f,
 E(B::Half,S::Caster,A::Pet,2.4f),                 // Main
 E(B::Open,S::Caster,A::Evade,0.8f),               // Foxpath
 E(B::Impact,S::Pet,A::Fork,0.24f),                // Birdsong
 E(B::Open,S::Caster,A::Pet,1.8f),                 // Early bloom
 E(B::Impact,S::Caster,A::Heal,7.f),               // Seed trail
 E(B::End,S::Caster,A::Guard,17.f),                // Leaf cover
 E(B::End,S::Pet,A::Burst,0.68f)),                 // Wild growth

// Monk / Mountain path
Power("Summit return",
 "Leave a radiant echo behind. At the end, blast a circle around your starting point.",
 "looping trail over two peaks",
 F::Recall,T::Light,3,1480.f,380.f,4.6f,14.f,0.67f,
 E(B::End,S::Origin,A::Burst,0.62f),               // Main
 E(B::Open,S::Caster,A::Guard,13.f),               // Granite skin
 E(B::Impact,S::Caster,A::Evade,0.9f),             // Low center
 E(B::Half,S::Origin,A::Pull,1.9f),                // Long climb
 E(B::Impact,S::Caster,A::Guard,15.f),             // Hold your form
 E(B::End,S::Nearby,A::Stun,0.9f),                 // Summit
 E(B::Half,S::Caster,A::Orbit,0.34f)),             // Empty gate

// Monk / Iron palm
Power("Lotus breaker",
 "Break open a knot of gravity. The opening shock draws foes into your palm.",
 "impact palm and broken stone",
 F::Shatter,T::Gravity,3,780.f,450.f,3.4f,13.f,0.81f,
 E(B::Open,S::Caster,A::Pull,2.6f),                // Main
 E(B::Impact,S::Caster,A::Repel,1.5f),             // Wrapped fists
 E(B::Impact,S::Caster,A::Nova,1.6f),              // Breath strike
 E(B::Half,S::Aim,A::Lance,0.45f),                 // Stone chisel
 E(B::End,S::Last,A::Return,0.52f),                // Step inside
 E(B::Open,S::Caster,A::Evade,1.1f),               // Horse stance
 E(B::Impact,S::Nearby,A::Stun,1.2f)),             // Open palm

// Monk / River steps
Power("River crossing",
 "Slide along a ribbon of ice. Chill enemies to your left as you take off.",
 "ice stepping stones",
 F::Evade,T::Frost,4,745.f,320.f,2.6f,12.f,0.54f,
 E(B::Open,S::Left,A::Freeze,3.6f),                // Main
 E(B::Open,S::Left,A::Repel,1.6f),                 // Swift water
 E(B::Impact,S::Caster,A::Spell,0.9f),             // River bend
 E(B::Half,S::Caster,A::Mana,12.f),                // Still mind
 E(B::Impact,S::Last,A::Freeze,2.7f),              // Lotus pond
 E(B::End,S::Caster,A::Mana,17.f),                 // Calm surface
 E(B::End,S::Origin,A::Return,0.63f)),             // Breaking wave

// Bard / Marching band
Power("Parade volley",
 "Fire a line of lightning to a marching beat. The middle beat brings back your evade.",
 "electric drums firing",
 F::Volley,T::Volt,7,2630.f,365.f,3.5f,14.f,0.36f,
 E(B::Half,S::Caster,A::Evade,1.2f),               // Main
 E(B::Open,S::Right,A::Fork,0.21f),                // Metronome
 E(B::Impact,S::Caster,A::Evade,0.8f),             // Snare roll
 E(B::Half,S::Nearby,A::Shock,2.5f),               // Overtone
 E(B::Impact,S::Aim,A::Fork,0.24f),                // Downbeat
 E(B::Open,S::Aim,A::Shock,2.5f),                  // Drum major
 E(B::Half,S::Caster,A::Hero,3.f)),                // Double time

// Bard / Aria
Power("Crystal octave",
 "Sing a note that cracks bright crystal. The final note electrifies the crowd.",
 "breaking musical glass",
 F::Shatter,T::Light,4,1960.f,505.f,4.1f,15.f,0.61f,
 E(B::End,S::Aim,A::Shock,3.4f),                   // Main
 E(B::Open,S::Left,A::Lance,0.38f),                // Clear pitch
 E(B::Open,S::Caster,A::Mana,12.f),                // Prelude
 E(B::Half,S::Aim,A::Orbit,0.23f),                 // Sostenuto
 E(B::Impact,S::Caster,A::Spell,1.1f),             // Counterpoint
 E(B::End,S::Last,A::Burst,0.57f),                 // Finale
 E(B::Half,S::Nearby,A::Stun,1.2f)),               // Glass soprano

// Bard / Duet
Power("Harmony links",
 "Link the band in a living chord. At the opening beat, call your pet back sooner.",
 "two interlocking flowers",
 F::Tether,T::Growth,6,2550.f,600.f,7.1f,17.f,0.36f,
 E(B::Open,S::Caster,A::Pet,2.3f),                 // Main
 E(B::Open,S::Pet,A::Repel,1.6f),                  // Concert dress
 E(B::Open,S::Caster,A::Heal,6.f),                 // Call and answer
 E(B::Half,S::Pet,A::Fork,0.24f),                  // Encore
 E(B::Half,S::Caster,A::HealCD,2.1f),              // In unison
 E(B::End,S::Pet,A::Lance,0.52f),                  // Pick up
 E(B::End,S::Caster,A::Mana,21.f)),                // Close harmony

// Chronomancer / Hourglass
Power("Sundial shards",
 "Fracture the dial into shadows. A final pulse detonates on the nearest foe.",
 "hourglass breaking at noon",
 F::Shatter,T::Shadow,4,2380.f,435.f,4.7f,15.f,0.61f,
 E(B::End,S::Nearby,A::Burst,0.6f),                // Main
 E(B::Open,S::Right,A::Lance,0.37f),               // Fine grains
 E(B::Impact,S::Last,A::Freeze,2.1f),              // Sands of time
 E(B::Half,S::Aim,A::Burst,0.48f),                 // Stored moment
 E(B::Impact,S::Caster,A::Ammo,18.f),              // Glass neck
 E(B::End,S::Aim,A::Lance,0.54f),                  // Zero hour
 E(B::Half,S::Last,A::Shock,3.8f)),                // Time fracture

// Chronomancer / Clockwork
Power("Escapement gate",
 "Set a gravity gate. The first turn of its gears advances both spell timers.",
 "gears over a clock portal",
 F::Gate,T::Gravity,5,2190.f,450.f,5.2f,14.f,0.47f,
 E(B::Impact,S::Caster,A::Spell,1.4f),             // Main
 E(B::Open,S::Right,A::Fork,0.21f),                // Escapement
 E(B::Impact,S::Caster,A::Hero,1.7f),              // Tick
 E(B::Half,S::Origin,A::Pull,1.9f),                // Fast forward
 E(B::Half,S::Caster,A::Nova,1.9f),                // Tock
 E(B::Open,S::Caster,A::Hero,2.1f),                // Alarm
 E(B::End,S::Caster,A::Spell,1.6f)),               // Time skip

// Chronomancer / Second chance
Power("Yesterday's echo",
 "Trace your path back through time. Recover health before you start your retreat.",
 "counterclockwise dial",
 F::Recall,T::Gravity,4,1300.f,430.f,4.3f,15.f,0.55f,
 E(B::Open,S::Caster,A::Heal,8.f),                 // Main
 E(B::Open,S::Nearby,A::Pull,1.4f),                // Pendulum
 E(B::Impact,S::Origin,A::Freeze,2.5f),            // Snooze
 E(B::Half,S::Last,A::Return,0.46f),               // Stolen second
 E(B::Half,S::Caster,A::Guard,16.f),               // Yesterday
 E(B::End,S::Caster,A::Evade,1.2f),                // Rewind
 E(B::End,S::Origin,A::Freeze,4.f)),               // Missing frame

// Beastmaster / Hunt whistle
Power("Copperhead call",
 "Call a steel hunter. It sends a piercing shot from your pet's side on first contact.",
 "metal animal and whistle",
 F::Summon,T::Steel,7,2970.f,475.f,8.1f,17.f,0.36f,
 E(B::Impact,S::Pet,A::Lance,0.56f),               // Main
 E(B::Open,S::Pet,A::Lance,0.37f),                 // Trail sight
 E(B::Impact,S::Pet,A::Orbit,0.22f),               // Recall
 E(B::Half,S::Pet,A::Burst,0.5f),                  // Pack alpha
 E(B::Impact,S::Caster,A::Ammo,18.f),              // Follow through
 E(B::Open,S::Pet,A::Shock,3.1f),                  // Signal flare
 E(B::Impact,S::Right,A::Fork,0.35f)),             // Wild volley

// Beastmaster / Claws
Power("Twin fang rush",
 "Slash with twin fangs. Send the next cut back from your pet to your position.",
 "paired fangs",
 F::Blade,T::Growth,4,590.f,360.f,3.1f,13.f,0.59f,
 E(B::Half,S::Pet,A::Return,0.53f),                // Main
 E(B::Open,S::Pet,A::Orbit,0.2f),                  // Fang necklace
 E(B::Impact,S::Pet,A::Pull,1.8f),                 // Blood trail
 E(B::Half,S::Nearby,A::Burst,0.48f),              // Endless hunt
 E(B::Half,S::Caster,A::Guard,15.f),               // Pack shelter
 E(B::End,S::Pet,A::Repel,2.3f),                   // Back to back
 E(B::End,S::Caster,A::Heal,9.f)),                 // Frenzied bite

// Beastmaster / Familiar
Power("Glimmer pack",
 "Summon a charged hunting spirit. Its final leap electrifies foes near your pet.",
 "sparking animal spirits",
 F::Summon,T::Volt,6,2590.f,530.f,7.6f,16.f,0.4f,
 E(B::End,S::Pet,A::Shock,3.6f),                   // Main
 E(B::Open,S::Caster,A::Guard,12.f),               // Woven collar
 E(B::Impact,S::Caster,A::Mana,12.f),              // Mystic bond
 E(B::End,S::Caster,A::Hero,1.9f),                 // Whispered call
 E(B::Half,S::Caster,A::Spell,1.f),                // Spirit guide
 E(B::Open,S::Pet,A::Pull,2.2f),                   // Lend a paw
 E(B::End,S::Pet,A::Fork,0.34f)),                  // Twin souls

// Duelist / Riposte
Power("Mirror reprisal",
 "Answer an attack with ice. The first reply sends a wave back along the duel line.",
 "mirror disc reflecting a sword",
 F::Retaliate,T::Frost,3,2450.f,365.f,6.2f,15.f,0.78f,
 E(B::Impact,S::Last,A::Return,0.58f),             // Main
 E(B::Open,S::Left,A::Orbit,0.2f),                 // Basket hilt
 E(B::Impact,S::Caster,A::Hero,1.8f),              // Gauntlet
 E(B::Half,S::Right,A::Lance,0.49f),               // Steel point
 E(B::End,S::Nearby,A::Freeze,2.7f),               // Return cut
 E(B::Open,S::Caster,A::Hero,2.2f),                // Salute
 E(B::End,S::Caster,A::Heal,8.f)),                 // Blood price

// Duelist / Sidestep
Power("Second pistol",
 "Step aside in a flash. A piercing shot follows from the right flank.",
 "sidestep and luminous pistol",
 F::Evade,T::Light,3,650.f,340.f,2.2f,11.f,0.66f,
 E(B::Impact,S::Right,A::Lance,0.57f),             // Main
 E(B::Open,S::Left,A::Lance,0.35f),                // Fencer's eye
 E(B::Open,S::Aim,A::Freeze,2.3f),                 // Cross step
 E(B::Half,S::Caster,A::Ammo,17.f),                // Turn of heel
 E(B::Impact,S::Origin,A::Stun,0.8f),              // Stop thrust
 E(B::End,S::Caster,A::Evade,1.2f),                // False opening
 E(B::Half,S::Last,A::Fork,0.34f)),                // Pistol salute

// Duelist / Honor code
Power("Judgment ring",
 "Claim a ring of steel. Repel opponents standing too close when the duel begins.",
 "crossed swords in a dueling ring",
 F::Field,T::Steel,5,1780.f,480.f,6.5f,14.f,0.44f,
 E(B::Open,S::Caster,A::Repel,2.6f),               // Main
 E(B::Open,S::Caster,A::Orbit,0.2f),               // Steel jacket
 E(B::Half,S::Aim,A::Repel,1.9f),                  // Stand aside
 E(B::Half,S::Nearby,A::Orbit,0.24f),              // Extra round
 E(B::Impact,S::Caster,A::HealCD,2.1f),            // No quarter
 E(B::End,S::Aim,A::Burst,0.53f),                  // Last word
 E(B::End,S::Last,A::Stun,1.2f)),                  // Ring of honor

// Stormcaller / Lightning rod
Power("Conductor link",
 "String a live wire through the pack. Midway, shock the enemy closest to you.",
 "two forked lightning conductors",
 F::Tether,T::Volt,5,2390.f,695.f,5.5f,14.f,0.47f,
 E(B::Half,S::Nearby,A::Shock,3.2f),               // Main
 E(B::Open,S::Nearby,A::Pull,1.4f),                // Wire wrap
 E(B::Impact,S::Caster,A::Shock,2.4f),             // Live contact
 E(B::Half,S::Right,A::Burst,0.49f),               // High voltage
 E(B::Impact,S::Caster,A::Guard,15.f),             // Charge carrier
 E(B::Open,S::Caster,A::Shock,3.f),                // Earthing
 E(B::End,S::Nearby,A::Lance,0.68f)),              // Thunderclap

// Stormcaller / Cloud runner
Power("Tempest orbit",
 "Carry a moving ring of lightning. A second ring spins around your starting point.",
 "lightning orbiting a cloud",
 F::Orbit,T::Volt,7,1870.f,415.f,7.3f,16.f,0.33f,
 E(B::Half,S::Origin,A::Orbit,0.28f),              // Main
 E(B::Open,S::Left,A::Repel,1.6f),                 // Tailwind
 E(B::Open,S::Origin,A::Shock,2.4f),               // Rain slick
 E(B::End,S::Last,A::Orbit,0.24f),                 // Storm front
 E(B::Impact,S::Caster,A::Nova,1.9f),              // Storm chaser
 E(B::End,S::Origin,A::Repel,2.2f),                // Outflow
 E(B::Half,S::Caster,A::Spell,1.4f)),              // Ball lightning

// Stormcaller / Relay tower
Power("Antenna storm",
 "Sweep electrical arcs in a widening spiral. Twin bolts split from the last strike.",
 "electric tower summoning a storm",
 F::Spiral,T::Volt,8,2860.f,530.f,5.7f,15.f,0.32f,
 E(B::End,S::Last,A::Fork,0.32f),                  // Main
 E(B::Open,S::Pet,A::Fork,0.2f),                   // Copper sights
 E(B::Impact,S::Caster,A::Spell,0.8f),             // Rectifier
 E(B::Open,S::Caster,A::Hero,1.7f),                // Fast relay
 E(B::Impact,S::Aim,A::Pull,2.1f),                 // Closed loop
 E(B::Half,S::Pet,A::Shock,2.7f),                  // Battery bank
 E(B::Half,S::Aim,A::Shock,4.1f)),                 // Forked sky

// Pyromancer / Fire lane
Power("Flash furnace",
 "Open a furnace on your firing line. A burst erupts to its right as it closes.",
 "flaming furnace doorway",
 F::Gate,T::Fire,6,2630.f,395.f,5.8f,15.f,0.41f,
 E(B::End,S::Right,A::Burst,0.61f),                // Main
 E(B::Open,S::Nearby,A::Fork,0.2f),                // Hot load
 E(B::Impact,S::Caster,A::Ammo,16.f),              // Ember cache
 E(B::End,S::Last,A::Burn,2.7f),                   // Slow burn
 E(B::Half,S::Aim,A::Burn,2.9f),                   // Flash point
 E(B::Open,S::Origin,A::Burn,3.1f),                // Heat haze
 E(B::End,S::Caster,A::Nova,2.9f)),                // Firestorm

// Pyromancer / Salamander
Power("Salamander skin",
 "Clad yourself in hot scales. The first counterattack ignites foes at your feet.",
 "fiery lizard scales",
 F::Retaliate,T::Fire,4,1530.f,380.f,6.3f,15.f,0.57f,
 E(B::Impact,S::Caster,A::Burn,3.2f),              // Main
 E(B::Open,S::Caster,A::Guard,12.f),               // Charred scales
 E(B::Impact,S::Nearby,A::Burn,2.4f),              // Spit sparks
 E(B::Half,S::Left,A::Lance,0.47f),                // White heat
 E(B::Impact,S::Caster,A::Heal,6.f),               // Fire eating
 E(B::End,S::Origin,A::Freeze,3.2f),               // Smoke veil
 E(B::End,S::Caster,A::Burst,0.69f)),              // Backdraft

// Pyromancer / Wildfire
Power("Kindling wind",
 "Fan fire across a wide patch. Pull the pack toward the last strike halfway through.",
 "wind sweeping a flame",
 F::Field,T::Fire,5,2520.f,565.f,6.6f,16.f,0.45f,
 E(B::Half,S::Last,A::Pull,2.7f),                  // Main
 E(B::Open,S::Right,A::Repel,1.5f),                // Wind shift
 E(B::Half,S::Origin,A::Burn,2.4f),                // Cinder trail
 E(B::Impact,S::Caster,A::Spell,0.9f),             // Flint
 E(B::Open,S::Caster,A::Mana,13.f),                // Feed the flame
 E(B::Open,S::Aim,A::Burst,0.5f),                  // Fire starter
 E(B::Half,S::Caster,A::Spell,1.5f)),              // Ash cloud

// Cryomancer / Frost sight
Power("Quartz prism",
 "Refract a frost shot from target to target. Its first hit sends twin bolts to the right.",
 "ice prism splitting a ray",
 F::Ricochet,T::Frost,5,3440.f,715.f,3.3f,13.f,0.51f,
 E(B::Impact,S::Right,A::Fork,0.27f),              // Main
 E(B::Open,S::Aim,A::Lance,0.38f),                 // Clear lens
 E(B::Impact,S::Last,A::Freeze,2.4f),              // Diamond dust
 E(B::Half,S::Last,A::Burst,0.49f),                // Brittle glass
 E(B::Half,S::Caster,A::Ammo,19.f),                // Glass cutter
 E(B::Open,S::Caster,A::Guard,14.f),               // Blue light
 E(B::End,S::Last,A::Fork,0.34f)),                 // Mirror shot

// Cryomancer / Ice breaker
Power("Glacier hammer",
 "Drive a hammer through the ice. Stun the center of the impact before the shards settle.",
 "cracked ice slab",
 F::Shatter,T::Frost,4,870.f,440.f,3.5f,14.f,0.59f,
 E(B::Half,S::Aim,A::Stun,1.f),                    // Main
 E(B::Impact,S::Nearby,A::Lance,0.37f),            // Ice pick
 E(B::Open,S::Origin,A::Freeze,2.4f),              // Cracked floor
 E(B::Half,S::Caster,A::Evade,0.9f),               // Black ice
 E(B::Impact,S::Last,A::Burst,0.5f),               // Skate blade
 E(B::End,S::Right,A::Lance,0.54f),                // Last splinter
 E(B::End,S::Nearby,A::Orbit,0.34f)),              // Ice quake

// Cryomancer / Glacier
Power("Winter bastion",
 "Hold enemies in an ice trap. Raise a shield when the cold begins to fade.",
 "snow fort erupting into ice",
 F::Trap,T::Frost,5,1840.f,515.f,7.2f,16.f,0.43f,
 E(B::Half,S::Caster,A::Guard,17.f),               // Main
 E(B::Open,S::Caster,A::Repel,1.5f),               // Packed snow
 E(B::Impact,S::Caster,A::Spell,0.9f),             // Frostbite
 E(B::End,S::Aim,A::Freeze,2.8f),                  // Deep freeze
 E(B::Impact,S::Caster,A::Guard,14.f),             // Ice shelter
 E(B::Open,S::Nearby,A::Freeze,3.f),               // Snowdrift
 E(B::End,S::Caster,A::Guard,22.f)),               // Winter coat

// Demolitionist / Mine layer
Power("Tripwire charge",
 "Lay four steel mines. The first blast stuns foes at your aim point.",
 "trip mines in a triangle",
 F::Mines,T::Steel,4,2220.f,370.f,7.3f,16.f,0.62f,
 E(B::Impact,S::Aim,A::Stun,1.1f),                 // Main
 E(B::Open,S::Left,A::Repel,1.6f),                 // Quick retreat
 E(B::Half,S::Caster,A::Nova,1.8f),                // Trip flare
 E(B::End,S::Left,A::Burst,0.44f),                 // Long fuse
 E(B::Half,S::Aim,A::Pull,2.1f),                   // Snare wire
 E(B::Open,S::Aim,A::Stun,0.9f),                   // Perimeter
 E(B::End,S::Left,A::Burn,4.f)),                   // Blast trail

// Demolitionist / Artillery
Power("Howitzer rain",
 "Call down five steel shells. An extra round pierces the right side of the barrage.",
 "falling mortar shells",
 F::Bombard,T::Steel,5,3580.f,435.f,4.4f,16.f,0.51f,
 E(B::Half,S::Right,A::Lance,0.56f),               // Main
 E(B::Open,S::Aim,A::Lance,0.39f),                 // Rifled shell
 E(B::Impact,S::Caster,A::Hero,1.9f),              // Powder store
 E(B::Half,S::Last,A::Burst,0.51f),                // High yield
 E(B::Impact,S::Caster,A::Ammo,19.f),              // Chain reaction
 E(B::End,S::Caster,A::Nova,2.4f),                 // Final salvo
 E(B::End,S::Aim,A::Burst,0.69f)),                 // Bombardment

// Demolitionist / Sapper
Power("Breach implosion",
 "Collapse a firing lane inward with a gravity barrage. Push survivors away at the end.",
 "demolition charge crushing metal",
 F::Bombard,T::Gravity,3,1780.f,485.f,3.6f,14.f,0.76f,
 E(B::End,S::Last,A::Repel,2.9f),                  // Main
 E(B::Open,S::Caster,A::Orbit,0.21f),              // Blast vest
 E(B::Impact,S::Aim,A::Repel,1.8f),                // Crowbar
 E(B::Half,S::Caster,A::Spell,0.8f),               // Wire cutters
 E(B::Impact,S::Caster,A::Evade,1.f),              // Safe distance
 E(B::Open,S::Right,A::Repel,2.1f),                // Blast curtain
 E(B::Half,S::Caster,A::Guard,22.f)),              // Shaped charge


// Corsair / Wake pistols
Power("Brine broadside",
 "Brine broadside bounces between targets. First hit returns 6% ammo.",
 "brine ricochet with a water inlay",
 F::Ricochet,T::Water,5,2922.f,678.f,3.6f,14.f,0.46826f,
 E(B::End,S::Caster,A::Return,0.34f), // Main
 E(B::Impact,S::Aim,A::Lance,0.34f), // Brine carbine
 E(B::Impact,S::Caster,A::Heal,6.f), // Pistol tide
 E(B::Impact,S::Caster,A::Bond,1.9f), // Tide watch
 E(B::Impact,S::Caster,A::Pet,1.7f), // Wake feed
 E(B::Impact,S::Caster,A::HealCD,2.3f), // Raking splash
 E(B::Impact,S::Caster,A::Duet,2.2f)), // Brine lever

// Corsair / Deck raid
Power("Grapnel charge",
 "Grapnel charge cuts a path through a crowd. First hit returns 6% ammo.",
 "grapnel evade with a steel inlay",
 F::Evade,T::Steel,3,534.f,374.f,2.6f,12.f,0.6037f,
 E(B::Open,S::Caster,A::Cape,3.3f), // Main
 E(B::Impact,S::Last,A::Orbit,0.17f), // Deck edge
 E(B::Impact,S::Caster,A::Ammo,16.f), // Raking rack
 E(B::Half,S::Caster,A::Spell,1.4f), // Grapnel cycle
 E(B::Impact,S::Nearby,A::Lance,0.31f), // Raid belt
 E(B::Impact,S::Caster,A::Mana,13.f), // Tide thread
 E(B::Impact,S::Nearby,A::Burst,0.3f)), // Deck shock

// Corsair / Black powder
Power("Barrel bonfire",
 "Barrel bonfire sets four mines across a lane. First hit returns 6% ammo.",
 "barrel mines with a fire inlay",
 F::Mines,T::Fire,4,2260.f,376.f,6.1f,16.f,0.51858f,
 E(B::End,S::Caster,A::Ammo,21.f), // Main
 E(B::Impact,S::Caster,A::Guard,13.f), // Powder guard
 E(B::Impact,S::Origin,A::Burst,0.23f), // Tide crash
 E(B::Impact,S::Nearby,A::Burn,2.f), // Black core
 E(B::Open,S::Caster,A::Nova,2.f), // Raking pouch
 E(B::Impact,S::Origin,A::Fork,0.15f), // Barrel cinder
 E(B::Impact,S::Caster,A::Hero,2.6f)), // Powder blaze

// Hydromancer / High tide
Power("Breaker surge",
 "Breaker surge pulses five times where you aim. First hit cuts Heal wait by 1.3s.",
 "breaker field with a water inlay",
 F::Field,T::Water,5,2452.f,487.f,5.2f,15.f,0.36616f,
 E(B::Half,S::Left,A::Return,0.33f), // Main
 E(B::End,S::Caster,A::Guard,14.f), // Breaker padding
 E(B::Open,S::Caster,A::Spell,1.6f), // Tide ritual
 E(B::Impact,S::Caster,A::Heal,6.f), // Brine spring
 E(B::Impact,S::Caster,A::Duet,1.7f), // High splash
 E(B::End,S::Caster,A::Ammo,15.f), // Floodplain book
 E(B::Impact,S::Caster,A::Evade,1.3f)), // Breaker rain

// Hydromancer / Clear pool
Power("Azure fountain",
 "Azure fountain protects a circle around you. First hit sets a 9% shield floor.",
 "azure ward with a light inlay",
 F::Ward,T::Light,4,1450.f,476.f,5.3f,18.f,0.38925f,
 E(B::Half,S::Last,A::Fork,0.2f), // Main
 E(B::Half,S::Caster,A::Evade,1.f), // Clear pace
 E(B::Half,S::Caster,A::HealCD,1.9f), // Floodplain remedy
 E(B::Impact,S::Nearby,A::Burst,0.28f), // Azure spirit
 E(B::Impact,S::Caster,A::Spell,1.6f), // Pool cycle
 E(B::Impact,S::Last,A::Lance,0.3f), // Solar tonic
 E(B::Open,S::Caster,A::Heal,7.f)), // Clear veil

// Hydromancer / Whirlpool
Power("Spindrift cage",
 "Spindrift cage sends seven blasts spiraling out. First hit cuts path waits by 0.6s.",
 "spindrift spiral with a water inlay",
 F::Spiral,T::Water,7,2652.f,491.f,5.4f,17.f,0.30221f,
 E(B::End,S::Left,A::Return,0.34f), // Main
 E(B::Impact,S::Origin,A::Fork,0.14f), // Floodplain volley
 E(B::End,S::Caster,A::Mana,13.f), // Wave ritual
 E(B::Half,S::Caster,A::Heal,6.f), // Whirlpool breath
 E(B::Impact,S::Caster,A::Pet,1.6f), // Brine mind
 E(B::Impact,S::Aim,A::Orbit,0.17f), // Spindrift shower
 E(B::Impact,S::Caster,A::Guard,15.f)), // Floodplain surf

// Volcanist / Ash fall
Power("Pumice shower",
 "Pumice shower drops four blasts on a marked area. First hit cuts path waits by 0.6s.",
 "pumice bombard with a fire inlay",
 F::Bombard,T::Fire,4,2714.f,445.f,4.3f,14.f,0.48545f,
 E(B::End,S::Left,A::Burn,2.3f), // Main
 E(B::Impact,S::Caster,A::Guard,15.f), // Pumice guard
 E(B::Impact,S::Caster,A::Nova,2.f), // Fall sun
 E(B::Impact,S::Origin,A::Burst,0.26f), // Cinder engine
 E(B::Impact,S::Caster,A::Mana,11.f), // Ash torch
 E(B::Open,S::Caster,A::Ammo,18.f), // Caldera signal
 E(B::Impact,S::Caster,A::Heal,7.f)), // Pumice flame

// Volcanist / Lava vein
Power("Basalt cleaver",
 "Basalt cleaver makes four cuts as you turn. First hit cuts evade wait by 0.6s.",
 "basalt blade with a fire inlay",
 F::Blade,T::Fire,4,549.f,357.f,2.9f,13.f,0.57125f,
 E(B::Impact,S::Last,A::Burn,2.3f), // Main
 E(B::Open,S::Caster,A::Evade,1.2f), // Lava flight
 E(B::Open,S::Caster,A::Nova,2.f), // Caldera nova
 E(B::Impact,S::Caster,A::Spell,1.4f), // Basalt spring
 E(B::Open,S::Caster,A::Heal,7.f), // Vein sap
 E(B::Impact,S::Last,A::Orbit,0.2f), // Cinder fire
 E(B::Open,S::Nearby,A::Stun,0.8f)), // Lava ash

// Volcanist / Fume hood
Power("Scoria mantle",
 "Scoria mantle protects a circle around you. First hit cuts Heal wait by 1.3s.",
 "scoria ward with a shadow inlay",
 F::Ward,T::Shadow,4,1330.f,524.f,5.3f,18.f,0.39121f,
 E(B::Impact,S::Origin,A::Stun,0.7f), // Main
 E(B::Impact,S::Aim,A::Lance,0.37f), // Hood lead
 E(B::Half,S::Caster,A::Nova,2.1f), // Night blast
 E(B::Half,S::Caster,A::Heal,6.f), // Fume breath
 E(B::Impact,S::Caster,A::Duet,1.8f), // Caldera daze
 E(B::Open,S::Caster,A::HealCD,2.3f), // Scoria tonic
 E(B::Impact,S::Caster,A::Hero,2.6f)), // Hood mist

// Galvanist / Open circuit
Power("Relay lattice",
 "Relay lattice links a target to a neighbor. First hit restores 6 mana.",
 "relay tether with a volt inlay",
 F::Tether,T::Volt,5,2502.f,507.f,5.6f,17.f,0.39548f,
 E(B::Half,S::Right,A::Shock,1.9f), // Main
 E(B::Impact,S::Caster,A::Evade,1.1f), // Relay pace
 E(B::Half,S::Caster,A::Mana,12.f), // Circuit chalice
 E(B::Impact,S::Aim,A::Burst,0.25f), // Leads core
 E(B::Open,S::Caster,A::Spell,1.5f), // Open volt
 E(B::Impact,S::Caster,A::Duet,1.7f), // Jump stance
 E(B::Impact,S::Caster,A::Cape,3.f)), // Relay storm

// Galvanist / Overload
Power("Inductor storm",
 "Inductor storm sets a gun near your aim. First hit restores 6 mana.",
 "inductor turret with a volt inlay",
 F::Turret,T::Volt,8,2616.f,360.f,6.9f,17.f,0.26507f,
 E(B::End,S::Left,A::Shock,1.8f), // Main
 E(B::Half,S::Caster,A::Guard,13.f), // Overload guard
 E(B::End,S::Caster,A::Mana,12.f), // Leads volt
 E(B::Impact,S::Caster,A::Heal,6.f), // Inductor reign
 E(B::End,S::Caster,A::Nova,2.1f), // Jump chalice
 E(B::Impact,S::Nearby,A::Fork,0.16f), // Arc practice
 E(B::End,S::Caster,A::Hero,2.3f)), // Overload nova

// Galvanist / Safety switch
Power("Insulator dome",
 "Insulator dome protects a circle around you. First hit restores 6 mana.",
 "insulator ward with a steel inlay",
 F::Ward,T::Steel,4,1282.f,506.f,5.3f,17.f,0.39584f,
 E(B::Impact,S::Caster,A::Mana,14.f), // Main
 E(B::Half,S::Last,A::Lance,0.36f), // Switch shot
 E(B::Impact,S::Origin,A::Burst,0.27f), // Leads shock
 E(B::Half,S::Caster,A::Spell,1.3f), // Safety dance
 E(B::Impact,S::Caster,A::Nova,2.f), // Jump glow
 E(B::End,S::Caster,A::HealCD,2.3f), // Insulator aid
 E(B::Impact,S::Caster,A::Pet,2.1f)), // Switch salve

// Saltwright / Tide shield
Power("Coral shelter",
 "Coral shelter turns three hits into counters. First hit sets a 9% shield floor.",
 "coral retaliate with a water inlay",
 F::Retaliate,T::Water,3,2528.f,348.f,4.5f,16.f,0.62056f,
 E(B::Open,S::Left,A::Return,0.33f), // Main
 E(B::Half,S::Origin,A::Lance,0.3f), // Coral burst
 E(B::Impact,S::Last,A::Repel,2.f), // Shield blast
 E(B::Open,S::Caster,A::Spell,1.4f), // Cathedral cycle
 E(B::Impact,S::Caster,A::Pet,1.6f), // Tide wall
 E(B::Impact,S::Caster,A::Cape,2.6f), // Salt shower
 E(B::Impact,S::Caster,A::Mana,15.f)), // Coral surge

// Saltwright / Rock salt
Power("Halite rupture",
 "Halite rupture breaks ground in widening circles. First hit sets a 9% shield floor.",
 "halite shatter with a steel inlay",
 F::Shatter,T::Steel,4,2604.f,529.f,4.7f,14.f,0.53082f,
 E(B::End,S::Caster,A::Lance,0.41f), // Main
 E(B::Impact,S::Last,A::Fork,0.15f), // Rock flurry
 E(B::Impact,S::Caster,A::Guard,12.f), // Salt helm
 E(B::Impact,S::Nearby,A::Burst,0.27f), // Halite core
 E(B::Half,S::Caster,A::Spell,1.6f), // Salt ritual
 E(B::Half,S::Caster,A::Ammo,18.f), // Cathedral wave
 E(B::Half,S::Caster,A::Mana,13.f)), // Rock pulse

// Saltwright / Sea glass
Power("Seaglass beacon",
 "Seaglass beacon sweeps a line of piercing beams. First hit sets a 9% shield floor.",
 "seaglass gate with a water inlay",
 F::Gate,T::Water,5,2370.f,493.f,5.2f,15.f,0.39851f,
 E(B::Impact,S::Left,A::Return,0.31f), // Main
 E(B::Impact,S::Caster,A::Evade,1.1f), // Glass sprint
 E(B::Half,S::Caster,A::Guard,12.f), // Cathedral shower
 E(B::Open,S::Caster,A::Heal,6.f), // Sea rhythm
 E(B::End,S::Caster,A::Mana,11.f), // Salt shield
 E(B::Impact,S::Nearby,A::Orbit,0.21f), // Seaglass spring
 E(B::Impact,S::Caster,A::Nova,2.6f)), // Glass spell

// Firebrand / Charred edge
Power("Torch scimitar",
 "Torch scimitar makes four cuts as you turn. First hit heals 4% HP.",
 "torch blade with a fire inlay",
 F::Blade,T::Fire,4,490.f,321.f,2.9f,12.f,0.52507f,
 E(B::End,S::Pet,A::Burn,2.5f), // Main
 E(B::Half,S::Aim,A::Orbit,0.17f), // Torch fist
 E(B::Impact,S::Aim,A::Stun,0.6f), // Edge salve
 E(B::Impact,S::Caster,A::Ammo,15.f), // Cinder march
 E(B::Impact,S::Caster,A::HealCD,2.2f), // Charred strike
 E(B::End,S::Caster,A::Guard,12.f), // Parade torch
 E(B::Impact,S::Caster,A::Pet,1.9f)), // Torch coal

// Firebrand / Flashover
Power("Firedancer leap",
 "Firedancer leap cuts a path through a crowd. First hit heals 4% HP.",
 "firedancer evade with a fire inlay",
 F::Evade,T::Fire,3,534.f,362.f,2.6f,14.f,0.58114f,
 E(B::Impact,S::Nearby,A::Burn,2.4f), // Main
 E(B::Impact,S::Aim,A::Lance,0.38f), // Flashover burst
 E(B::Impact,S::Caster,A::Heal,6.f), // Parade salve
 E(B::End,S::Last,A::Burst,0.29f), // Firedancer core
 E(B::End,S::Caster,A::Cape,2.9f), // Torch cinder
 E(B::Impact,S::Nearby,A::Fork,0.17f), // Cinder bloom
 E(B::Impact,S::Caster,A::Bond,2.1f)), // Flashover flame

// Firebrand / Heat haze
Power("Smoke curtain",
 "Smoke curtain leaves a point you can return to. First hit heals 4% HP.",
 "smoke recall with a shadow inlay",
 F::Recall,T::Shadow,4,2264.f,414.f,5.3f,15.f,0.48044f,
 E(B::End,S::Right,A::Stun,0.6f), // Main
 E(B::Half,S::Caster,A::Evade,1.1f), // Haze flight
 E(B::Open,S::Caster,A::Cape,2.9f), // Parade haze
 E(B::Impact,S::Caster,A::Spell,1.5f), // Heat dance
 E(B::Half,S::Caster,A::Heal,6.f), // Torch salve
 E(B::Half,S::Caster,A::Ammo,19.f), // Smoke daze
 E(B::Impact,S::Caster,A::Hero,2.8f)), // Haze leap

// Thunderer / Static fist
Power("Knuckle storm",
 "Knuckle storm makes four cuts as you turn. First hit cuts evade wait by 0.6s.",
 "knuckle blade with a volt inlay",
 F::Blade,T::Volt,4,501.f,309.f,2.9f,14.f,0.56162f,
 E(B::Open,S::Nearby,A::Shock,1.8f), // Main
 E(B::Impact,S::Nearby,A::Orbit,0.19f), // Knuckle edge
 E(B::Impact,S::Origin,A::Stun,0.6f), // Fist slam
 E(B::Open,S::Caster,A::Spell,1.6f), // Arc spring
 E(B::Impact,S::Caster,A::Evade,1.2f), // Static step
 E(B::Impact,S::Caster,A::Bond,1.7f), // Afterclap pause
 E(B::Impact,S::Caster,A::Hero,2.8f)), // Knuckle spark

// Thunderer / Thunderhead
Power("Cloudsplitter",
 "Cloudsplitter drops four blasts on a marked area. First hit cuts evade wait by 0.6s.",
 "cloudsplitter bombard with a volt inlay",
 F::Bombard,T::Volt,4,2906.f,397.f,4.3f,16.f,0.46641f,
 E(B::End,S::Nearby,A::Shock,1.7f), // Main
 E(B::Open,S::Caster,A::Guard,11.f), // Thunderhead plate
 E(B::Half,S::Caster,A::Evade,1.2f), // Arc vault
 E(B::Half,S::Caster,A::Heal,7.f), // Spark season
 E(B::Open,S::Caster,A::Nova,2.3f), // Afterclap volt
 E(B::Impact,S::Last,A::Fork,0.15f), // Spark burst
 E(B::Impact,S::Caster,A::Duet,2.4f)), // Thunderhead spark

// Thunderer / Spring heel
Power("Striker vault",
 "Striker vault cuts a path through a crowd. First hit cuts evade wait by 0.6s.",
 "striker evade with a steel inlay",
 F::Evade,T::Steel,3,614.f,398.f,2.6f,14.f,0.56795f,
 E(B::Half,S::Last,A::Lance,0.39f), // Main
 E(B::Impact,S::Caster,A::Cape,2.4f), // Heel burst
 E(B::Half,S::Caster,A::Nova,2.f), // Iron path
 E(B::Impact,S::Origin,A::Burst,0.24f), // Spring charge
 E(B::Impact,S::Caster,A::Pet,1.7f), // Afterclap wave
 E(B::End,S::Caster,A::Ammo,17.f), // Striker skid
 E(B::End,S::Caster,A::HealCD,2.4f)), // Heel wave

// Rainsinger / Morning dew
Power("Drizzle chorus",
 "Drizzle chorus protects a circle around you. First hit cuts Heal wait by 1.3s.",
 "drizzle ward with a water inlay",
 F::Ward,T::Water,4,1402.f,512.f,5.3f,17.f,0.37442f,
 E(B::Impact,S::Pet,A::Return,0.35f), // Main
 E(B::Impact,S::Caster,A::Heal,6.f), // Drizzle guard
 E(B::Impact,S::Caster,A::Bond,1.8f), // Dew flood
 E(B::Impact,S::Caster,A::Cape,2.9f), // Refrain season
 E(B::End,S::Caster,A::Spell,1.6f), // Morning pulse
 E(B::Open,S::Caster,A::Ammo,19.f), // Rain splash
 E(B::Half,S::Caster,A::Hero,2.3f)), // Drizzle salve

// Rainsinger / Rain dance
Power("Monsoon waltz",
 "Monsoon waltz picks targets as you move. First hit cuts Heal wait by 1.3s.",
 "monsoon orbit with a water inlay",
 F::Orbit,T::Water,6,2184.f,288.f,5.9f,16.f,0.32485f,
 E(B::Open,S::Origin,A::Return,0.33f), // Main
 E(B::Impact,S::Aim,A::Orbit,0.19f), // Rain fist
 E(B::Impact,S::Origin,A::Stun,0.6f), // Refrain slam
 E(B::Impact,S::Aim,A::Burst,0.29f), // Monsoon engine
 E(B::End,S::Caster,A::Heal,6.f), // Dance tide
 E(B::Half,S::Caster,A::HealCD,1.9f), // Brine clinic
 E(B::Impact,S::Caster,A::Duet,2.2f)), // Rain surge

// Rainsinger / Glass bells
Power("Carillon gate",
 "Carillon gate sweeps a line of piercing beams. First hit cuts Heal wait by 1.3s.",
 "carillon gate with a light inlay",
 F::Gate,T::Light,5,2538.f,475.f,5.2f,15.f,0.4083f,
 E(B::Impact,S::Aim,A::Fork,0.19f), // Main
 E(B::Half,S::Caster,A::Evade,1.1f), // Bell course
 E(B::Impact,S::Caster,A::HealCD,2.3f), // Refrain kit
 E(B::Open,S::Caster,A::Spell,1.5f), // Glass spring
 E(B::Impact,S::Caster,A::Guard,12.f), // Rain shell
 E(B::Half,S::Caster,A::Mana,13.f), // Carillon glow
 E(B::Half,S::Caster,A::Heal,8.f)), // Bell guard

// Furnacer / Blast tube
Power("Smelter burst",
 "Smelter burst sweeps your aim with seven shots. First hit returns 6% ammo.",
 "smelter volley with a fire inlay",
 F::Volley,T::Fire,7,3100.f,228.f,2.9f,11.f,0.37056f,
 E(B::End,S::Caster,A::Burn,2.4f), // Main
 E(B::Impact,S::Origin,A::Lance,0.33f), // Smelter slug
 E(B::Impact,S::Caster,A::Pet,1.8f), // Tube coal
 E(B::Half,S::Caster,A::Heal,6.f), // Line reign
 E(B::Impact,S::Caster,A::HealCD,2.1f), // Blast stock
 E(B::Impact,S::Caster,A::Cape,2.8f), // Smelting lock
 E(B::Impact,S::Caster,A::Nova,2.2f)), // Smelter store

// Furnacer / Bellows
Power("Piston cannon",
 "Piston cannon sets a gun near your aim. First hit cuts path waits by 0.6s.",
 "piston turret with a steel inlay",
 F::Turret,T::Steel,8,2568.f,372.f,6.9f,17.f,0.26354f,
 E(B::Half,S::Nearby,A::Repel,1.9f), // Main
 E(B::Impact,S::Caster,A::Guard,12.f), // Bellows padding
 E(B::Impact,S::Aim,A::Lance,0.37f), // Line rack
 E(B::Impact,S::Caster,A::Spell,1.4f), // Piston cycle
 E(B::Impact,S::Last,A::Burst,0.27f), // Smelting gale
 E(B::Impact,S::Origin,A::Orbit,0.19f), // Iron loader
 E(B::Impact,S::Caster,A::Mana,13.f)), // Bellows shock

// Furnacer / Air intake
Power("Draft cyclone",
 "Draft cyclone sends seven blasts spiraling out. First hit restores 6 mana.",
 "draft spiral with a fire inlay",
 F::Spiral,T::Fire,7,2460.f,491.f,5.4f,15.f,0.32448f,
 E(B::Open,S::Left,A::Burn,2.1f), // Main
 E(B::Impact,S::Aim,A::Fork,0.15f), // Intake tempo
 E(B::Open,S::Caster,A::Ammo,19.f), // Line feed
 E(B::Impact,S::Aim,A::Burst,0.28f), // Air engine
 E(B::Open,S::Caster,A::Spell,1.5f), // Smelting torch
 E(B::Impact,S::Caster,A::Duet,2.f), // Draft practice
 E(B::Impact,S::Caster,A::Hero,2.3f)), // Intake torch

// Arclighter / Fault current
Power("Dynamos awake",
 "Dynamos awake sets four mines across a lane. First hit cuts path waits by 0.6s.",
 "dynamos mines with a volt inlay",
 F::Mines,T::Volt,4,2500.f,370.f,6.1f,16.f,0.51655f,
 E(B::Half,S::Caster,A::Shock,1.8f), // Main
 E(B::Half,S::Caster,A::Guard,13.f), // Dynamos padding
 E(B::Impact,S::Caster,A::Duet,1.9f), // Current form
 E(B::Half,S::Caster,A::Spell,1.4f), // Field cycle
 E(B::Impact,S::Caster,A::HealCD,2.2f), // Fault flare
 E(B::Impact,S::Caster,A::Ammo,16.f), // Static arc
 E(B::Impact,S::Caster,A::Evade,1.2f)), // Dynamos flash

// Arclighter / Magnet boots
Power("Lodestone run",
 "Lodestone run cuts a path through a crowd. First hit cuts path waits by 0.6s.",
 "lodestone evade with a gravity inlay",
 F::Evade,T::Gravity,3,622.f,368.f,2.6f,12.f,0.59149f,
 E(B::Impact,S::Right,A::Pull,2.f), // Main
 E(B::Impact,S::Origin,A::Lance,0.3f), // Magnet slug
 E(B::End,S::Caster,A::Duet,1.7f), // Static route
 E(B::Impact,S::Aim,A::Burst,0.3f), // Lodestone might
 E(B::End,S::Caster,A::Heal,6.f), // Boot mantle
 E(B::Impact,S::Caster,A::Hero,2.3f), // Field anchor
 E(B::End,S::Caster,A::Nova,2.6f)), // Magnet line

// Arclighter / Arc fence
Power("Voltage gate",
 "Voltage gate sweeps a line of piercing beams. First hit cuts path waits by 0.6s.",
 "voltage gate with a volt inlay",
 F::Gate,T::Volt,5,2538.f,517.f,5.2f,16.f,0.3996f,
 E(B::End,S::Caster,A::Shock,1.9f), // Main
 E(B::Impact,S::Origin,A::Fork,0.17f), // Fence cadence
 E(B::Open,S::Caster,A::Duet,2.f), // Field style
 E(B::Impact,S::Caster,A::Bond,2.f), // Arc reign
 E(B::Impact,S::Caster,A::Pet,1.8f), // Static bolt
 E(B::Impact,S::Origin,A::Orbit,0.21f), // Voltage rune
 E(B::Half,S::Caster,A::HealCD,2.8f)), // Fence thunder

// Harpooner / Spear line
Power("Marlin tether",
 "Marlin tether links a target to a neighbor. First hit cuts evade wait by 0.6s.",
 "marlin tether with a water inlay",
 F::Tether,T::Water,5,2430.f,477.f,5.6f,15.f,0.37332f,
 E(B::End,S::Origin,A::Return,0.29f), // Main
 E(B::Half,S::Caster,A::Evade,1.1f), // Marlin gait
 E(B::Impact,S::Caster,A::Spell,1.6f), // Line vault
 E(B::Open,S::Caster,A::Mana,13.f), // Brine march
 E(B::Impact,S::Caster,A::Pet,1.8f), // Spear surge
 E(B::Impact,S::Caster,A::Ammo,17.f), // Deep well
 E(B::End,S::Caster,A::Nova,2.6f)), // Marlin mist

// Harpooner / Dockside
Power("Dockside snare",
 "Dockside snare holds a group with four pulses. First hit cuts evade wait by 0.6s.",
 "dockside trap with a water inlay",
 F::Trap,T::Water,4,2140.f,418.f,5.7f,15.f,0.46449f,
 E(B::Half,S::Aim,A::Return,0.35f), // Main
 E(B::Impact,S::Nearby,A::Orbit,0.19f), // Deep thrust
 E(B::Impact,S::Origin,A::Repel,1.7f), // Brine wake
 E(B::Impact,S::Nearby,A::Burst,0.25f), // Dockside charge
 E(B::Open,S::Caster,A::Guard,14.f), // Line plate
 E(B::Impact,S::Caster,A::Cape,2.6f), // Wave surge
 E(B::Impact,S::Caster,A::Evade,1.1f)), // Deep rain

// Harpooner / Gaff hook
Power("Winch recall",
 "Winch recall leaves a point you can return to. First hit cuts evade wait by 0.6s.",
 "winch recall with a steel inlay",
 F::Recall,T::Steel,4,2240.f,426.f,5.3f,17.f,0.49164f,
 E(B::Half,S::Origin,A::Lance,0.35f), // Main
 E(B::Half,S::Caster,A::Cape,2.3f), // Hook burst
 E(B::Impact,S::Caster,A::Nova,1.9f), // Line path
 E(B::Open,S::Caster,A::Spell,1.4f), // Gaff sweep
 E(B::Impact,S::Origin,A::Burst,0.26f), // Deep wave
 E(B::Impact,S::Nearby,A::Fork,0.15f), // Winch step
 E(B::Impact,S::Caster,A::Bond,2.3f)), // Hook pulse

// Kilnkeeper / Cookfire
Power("Hearth refuge",
 "Hearth refuge protects a circle around you. First hit sets a 9% shield floor.",
 "hearth ward with a fire inlay",
 F::Ward,T::Fire,4,1306.f,518.f,5.3f,16.f,0.39827f,
 E(B::End,S::Nearby,A::Burn,2.1f), // Main
 E(B::Impact,S::Caster,A::Evade,1.2f), // Hearth line
 E(B::Half,S::Caster,A::Duet,2.f), // Fireroom cover
 E(B::Open,S::Caster,A::Spell,1.5f), // Coal clock
 E(B::End,S::Caster,A::Cape,2.8f), // Cookfire torch
 E(B::Open,S::Caster,A::Bond,1.7f), // Cinder aid
 E(B::End,S::Caster,A::Pet,2.1f)), // Hearth fire

// Kilnkeeper / Copper pot
Power("Kettle eruption",
 "Kettle eruption pulses five times where you aim. First hit sets a 9% shield floor.",
 "kettle field with a fire inlay",
 F::Field,T::Fire,5,2380.f,475.f,5.2f,17.f,0.37083f,
 E(B::Half,S::Nearby,A::Burn,2.3f), // Main
 E(B::Open,S::Caster,A::Heal,6.f), // Copper guard
 E(B::Impact,S::Caster,A::Cape,2.6f), // Fireroom cinder
 E(B::Impact,S::Caster,A::Pet,1.9f), // Kettle watch
 E(B::Impact,S::Caster,A::Bond,2.f), // Pot nectar
 E(B::Impact,S::Last,A::Orbit,0.19f), // Cinder wall
 E(B::Impact,S::Caster,A::Nova,2.1f)), // Copper remedy

// Kilnkeeper / Coal bed
Power("Coalbed mines",
 "Coalbed mines sets four mines across a lane. First hit sets a 9% shield floor.",
 "coalbed mines with a steel inlay",
 F::Mines,T::Steel,4,2428.f,418.f,6.1f,17.f,0.53332f,
 E(B::End,S::Caster,A::Nova,2.5f), // Main
 E(B::Impact,S::Last,A::Fork,0.18f), // Bed flurry
 E(B::Impact,S::Aim,A::Lance,0.34f), // Iron cover
 E(B::Impact,S::Nearby,A::Burst,0.23f), // Coal spirit
 E(B::Open,S::Caster,A::Duet,1.8f), // Fireroom ray
 E(B::Impact,S::Caster,A::Mana,13.f), // Coalbed shock
 E(B::End,S::Caster,A::Bond,1.9f)), // Bed roar

// Skybreaker / Sky charge
Power("Stormbird dive",
 "Stormbird dive calls a companion to hunt the pack. First hit cuts cape wait by 1.5s.",
 "stormbird summon with a volt inlay",
 F::Summon,T::Volt,6,2598.f,426.f,6.7f,17.f,0.34076f,
 E(B::Impact,S::Pet,A::Shock,1.9f), // Main
 E(B::Impact,S::Nearby,A::Lance,0.35f), // Stormbird shot
 E(B::Impact,S::Caster,A::Cape,2.7f), // Charge wing
 E(B::Open,S::Caster,A::Spell,1.6f), // Arc call
 E(B::Half,S::Caster,A::Bond,1.8f), // Sky thunder
 E(B::Impact,S::Caster,A::Evade,1.2f), // Flashpoint answer
 E(B::Impact,S::Caster,A::Nova,2.2f)), // Stormbird arc

// Skybreaker / High wire
Power("Catenary burst",
 "Catenary burst sends seven blasts spiraling out. First hit cuts cape wait by 1.5s.",
 "catenary spiral with a volt inlay",
 F::Spiral,T::Volt,7,2604.f,467.f,5.4f,16.f,0.31003f,
 E(B::Open,S::Origin,A::Shock,1.8f), // Main
 E(B::Half,S::Caster,A::Ammo,15.f), // High focus
 E(B::Half,S::Caster,A::Cape,2.5f), // Flashpoint flash
 E(B::Impact,S::Nearby,A::Burst,0.26f), // Catenary drive
 E(B::Impact,S::Caster,A::Heal,6.f), // Wire stitch
 E(B::Impact,S::Nearby,A::Fork,0.17f), // Arc well
 E(B::Impact,S::Caster,A::HealCD,2.8f)), // High cycle

// Skybreaker / Dust cloud
Power("Windborne leap",
 "Windborne leap cuts a path through a crowd. First hit cuts cape wait by 1.5s.",
 "windborne evade with a gravity inlay",
 F::Evade,T::Gravity,3,534.f,398.f,2.6f,14.f,0.60596f,
 E(B::Half,S::Nearby,A::Pull,1.6f), // Main
 E(B::Open,S::Origin,A::Orbit,0.2f), // Cloud point
 E(B::Open,S::Caster,A::Hero,2.4f), // Star net
 E(B::Open,S::Caster,A::Heal,5.f), // Dust season
 E(B::Open,S::Caster,A::Duet,2.f), // Flashpoint cape
 E(B::Open,S::Caster,A::Guard,13.f), // Windborne bolt
 E(B::Open,S::Caster,A::Bond,1.9f)), // Cloud stride

// Mistwalker / Sea mist
Power("Breakwater step",
 "Breakwater step leaves a point you can return to. First hit cuts cape wait by 1.5s.",
 "breakwater recall with a water inlay",
 F::Recall,T::Water,4,2168.f,456.f,5.3f,16.f,0.44246f,
 E(B::Impact,S::Caster,A::Return,0.28f), // Main
 E(B::Impact,S::Nearby,A::Orbit,0.17f), // Breakwater swing
 E(B::End,S::Caster,A::Cape,2.9f), // Mist guard
 E(B::End,S::Caster,A::Heal,6.f), // Brine breath
 E(B::Impact,S::Caster,A::Mana,12.f), // Sea path
 E(B::Impact,S::Caster,A::Ammo,18.f), // Fret shower
 E(B::Impact,S::Caster,A::Pet,2.f)), // Breakwater mist

// Mistwalker / Drowned steps
Power("Undertow strike",
 "Undertow strike cuts a path through a crowd. First hit cuts cape wait by 1.5s.",
 "undertow evade with a water inlay",
 F::Evade,T::Water,3,582.f,338.f,2.6f,13.f,0.64174f,
 E(B::Impact,S::Right,A::Return,0.29f), // Main
 E(B::Open,S::Nearby,A::Lance,0.31f), // Drowned shot
 E(B::Half,S::Caster,A::Guard,15.f), // Sea shield
 E(B::Open,S::Caster,A::Spell,1.7f), // Undertow clock
 E(B::Impact,S::Caster,A::Duet,2.2f), // Step feed
 E(B::Impact,S::Last,A::Fork,0.16f), // Fret flood
 E(B::Impact,S::Caster,A::HealCD,2.6f)), // Drowned splash

// Mistwalker / Hidden reef
Power("Reef ambusher",
 "Reef ambusher holds a group with four pulses. First hit sets a 9% shield floor.",
 "reef trap with a shadow inlay",
 F::Trap,T::Shadow,4,2140.f,436.f,5.7f,15.f,0.45948f,
 E(B::Impact,S::Right,A::Stun,0.6f), // Main
 E(B::Impact,S::Caster,A::Heal,6.f), // Reef coat
 E(B::Half,S::Caster,A::Duet,1.8f), // Fret dusk
 E(B::Impact,S::Origin,A::Burst,0.23f), // Hidden might
 E(B::Impact,S::Caster,A::Hero,2.1f), // Sea mail
 E(B::Half,S::Caster,A::Ammo,18.f), // Reef fog
 E(B::Impact,S::Caster,A::Nova,2.2f)), // Reef wall

// Glassblower / Glass skin
Power("Vitreous armor",
 "Vitreous armor turns three hits into counters. First hit restores 6 mana.",
 "vitreous retaliate with a frost inlay",
 F::Retaliate,T::Frost,3,2408.f,378.f,4.5f,15.f,0.55938f,
 E(B::End,S::Aim,A::Freeze,2.6f), // Main
 E(B::End,S::Aim,A::Orbit,0.21f), // Vitreous step
 E(B::Open,S::Caster,A::Mana,12.f), // Skin snow
 E(B::Half,S::Caster,A::Heal,6.f), // Ice reserve
 E(B::Impact,S::Caster,A::Spell,1.4f), // Glass fount
 E(B::Impact,S::Caster,A::HealCD,1.9f), // Lampwork sleet
 E(B::Impact,S::Caster,A::Duet,2.3f)), // Vitreous guard

// Glassblower / Blowpipe
Power("Crucible helix",
 "Crucible helix sends seven blasts spiraling out. First hit cuts path waits by 0.6s.",
 "crucible spiral with a fire inlay",
 F::Spiral,T::Fire,7,2628.f,473.f,5.4f,17.f,0.3153f,
 E(B::Open,S::Pet,A::Burn,2.1f), // Main
 E(B::Impact,S::Caster,A::Evade,1.2f), // Blowpipe gait
 E(B::Half,S::Caster,A::HealCD,2.f), // Cinder pool
 E(B::Impact,S::Origin,A::Burst,0.27f), // Crucible core
 E(B::End,S::Caster,A::Duet,2.1f), // Lampwork turn
 E(B::End,S::Caster,A::Ammo,15.f), // Coal fire
 E(B::Impact,S::Caster,A::Bond,2.1f)), // Blowpipe flame

// Glassblower / Fine shards
Power("Silica shiver",
 "Silica shiver breaks ground in widening circles. First hit restores 6 mana.",
 "silica shatter with a frost inlay",
 F::Shatter,T::Frost,4,2484.f,517.f,4.7f,16.f,0.51926f,
 E(B::End,S::Origin,A::Freeze,2.2f), // Main
 E(B::Impact,S::Aim,A::Fork,0.15f), // Shard fire
 E(B::Impact,S::Caster,A::Mana,12.f), // Ice chill
 E(B::End,S::Caster,A::Spell,1.4f), // Fine pulse
 E(B::Half,S::Caster,A::Guard,14.f), // Lampwork fount
 E(B::Impact,S::Origin,A::Lance,0.31f), // Silica ice
 E(B::Impact,S::Caster,A::Heal,6.f)), // Shard rune

// Aurorist / North lights
Power("Boreal cascade",
 "Boreal cascade sweeps your aim with seven shots. First hit returns 6% ammo.",
 "boreal volley with a volt inlay",
 F::Volley,T::Volt,7,3244.f,258.f,2.9f,12.f,0.33817f,
 E(B::Half,S::Last,A::Shock,2.1f), // Main
 E(B::Impact,S::Nearby,A::Lance,0.33f), // Boreal carbine
 E(B::Impact,S::Caster,A::Spell,1.5f), // Lights spark
 E(B::Open,S::Caster,A::Heal,6.f), // Arc march
 E(B::Impact,S::Caster,A::Duet,1.9f), // North feed
 E(B::Impact,S::Caster,A::Mana,12.f), // Polar thunder
 E(B::End,S::Caster,A::Cape,2.9f)), // Boreal bolt

// Aurorist / Solar wind
Power("Geomagnetic arc",
 "Geomagnetic arc picks targets as you move. First hit cuts evade wait by 0.6s.",
 "geomagnetic orbit with a volt inlay",
 F::Orbit,T::Volt,6,2232.f,288.f,5.9f,15.f,0.33283f,
 E(B::End,S::Right,A::Shock,2.2f), // Main
 E(B::Impact,S::Caster,A::Evade,1.1f), // Solar gait
 E(B::End,S::Caster,A::Spell,1.6f), // Polar rune
 E(B::Half,S::Nearby,A::Burst,0.25f), // Geomagnetic force
 E(B::Impact,S::Aim,A::Stun,0.6f), // Wind step
 E(B::Impact,S::Caster,A::Guard,12.f), // Lights flash
 E(B::Impact,S::Caster,A::Heal,7.f)), // Solar bolt

// Aurorist / Ice stars
Power("Starlit beacon",
 "Starlit beacon sweeps a line of piercing beams. First hit restores 6 mana.",
 "starlit gate with a frost inlay",
 F::Gate,T::Frost,5,2418.f,475.f,5.2f,16.f,0.4128f,
 E(B::Half,S::Last,A::Freeze,2.3f), // Main
 E(B::Impact,S::Nearby,A::Fork,0.17f), // Star volley
 E(B::Impact,S::Caster,A::Cape,2.9f), // Lights ritual
 E(B::Open,S::Caster,A::Ammo,17.f), // Ice spark
 E(B::Open,S::Caster,A::Evade,1.1f), // Polar mind
 E(B::Half,S::Aim,A::Orbit,0.18f), // Starlit rime
 E(B::Open,S::Caster,A::Pet,1.8f)), // Star ice

// Undertaker / Lost divers
Power("Diver squadron",
 "Diver squadron calls a companion to hunt the pack. First hit cuts pet wait by 1.1s.",
 "diver summon with a water inlay",
 F::Summon,T::Water,6,2694.f,426.f,6.7f,17.f,0.35487f,
 E(B::Impact,S::Caster,A::Bond,2.2f), // Main
 E(B::Impact,S::Origin,A::Lance,0.36f), // Diver slug
 E(B::Impact,S::Nearby,A::Return,0.31f), // Divers surge
 E(B::Impact,S::Nearby,A::Burst,0.24f), // Crew will
 E(B::Impact,S::Caster,A::Duet,1.9f), // Lost pack
 E(B::Half,S::Caster,A::Evade,1.2f), // Drowned pair
 E(B::Impact,S::Caster,A::Heal,6.f)), // Diver pair

// Undertaker / Wreckage
Power("Shipwreck reef",
 "Shipwreck reef holds a group with four pulses. First hit cuts pet wait by 1.1s.",
 "shipwreck trap with a steel inlay",
 F::Trap,T::Steel,4,2140.f,430.f,5.7f,16.f,0.41949f,
 E(B::Impact,S::Aim,A::Lance,0.35f), // Main
 E(B::Impact,S::Last,A::Orbit,0.19f), // Wreckage edge
 E(B::Impact,S::Last,A::Repel,2.1f), // Crew gust
 E(B::Open,S::Caster,A::Heal,6.f), // Shipwreck march
 E(B::End,S::Caster,A::Pet,1.9f), // Drowned fang
 E(B::Impact,S::Caster,A::Ammo,16.f), // Iron shove
 E(B::Impact,S::Aim,A::Burst,0.35f)), // Wreckage shock

// Undertaker / Sunken bell
Power("Abyssal toll",
 "Abyssal toll pulses five times where you aim. First hit cuts pet wait by 1.1s.",
 "abyssal field with a water inlay",
 F::Field,T::Water,5,2452.f,529.f,5.2f,17.f,0.36512f,
 E(B::End,S::Aim,A::Return,0.29f), // Main
 E(B::Open,S::Caster,A::Pet,1.7f), // Bell coat
 E(B::Impact,S::Caster,A::Hero,2.3f), // Crew wing
 E(B::End,S::Caster,A::Nova,1.8f), // Sunken pulse
 E(B::End,S::Caster,A::Evade,1.1f), // Drowned shower
 E(B::Open,S::Aim,A::Fork,0.17f), // Abyssal helm
 E(B::Half,S::Caster,A::Bond,1.9f)), // Bell mist

// Coalrunner / Hot pursuit
Power("Flare pursuit",
 "Flare pursuit cuts a path through a crowd. First hit cuts evade wait by 0.6s.",
 "flare evade with a fire inlay",
 F::Evade,T::Fire,3,598.f,398.f,2.6f,14.f,0.59192f,
 E(B::Half,S::Pet,A::Burn,2.3f), // Main
 E(B::Half,S::Caster,A::Heal,6.f), // Flare step
 E(B::Half,S::Caster,A::Bond,1.7f), // Pursuit coal
 E(B::Impact,S::Last,A::Burst,0.23f), // Starter charge
 E(B::End,S::Caster,A::Spell,1.6f), // Hot pace
 E(B::Impact,S::Origin,A::Orbit,0.21f), // Fire latch
 E(B::Open,S::Caster,A::Pet,1.8f)), // Flare fold

// Coalrunner / Rail spur
Power("Boiler barrage",
 "Boiler barrage sweeps your aim with seven shots. First hit cuts evade wait by 0.6s.",
 "boiler volley with a steel inlay",
 F::Volley,T::Steel,7,3364.f,216.f,2.9f,11.f,0.35738f,
 E(B::End,S::Right,A::Lance,0.36f), // Main
 E(B::Half,S::Caster,A::Duet,1.8f), // Rail shell
 E(B::Impact,S::Aim,A::Burst,0.25f), // Fire gale
 E(B::Open,S::Caster,A::Spell,1.4f), // Boiler cycle
 E(B::Open,S::Caster,A::Evade,1.1f), // Spur skid
 E(B::Impact,S::Origin,A::Fork,0.14f), // Starter slide
 E(B::Impact,S::Caster,A::Bond,2.4f)), // Rail stock

// Coalrunner / Burning tracks
Power("Firebreak wave",
 "Firebreak wave sweeps a line of piercing beams. First hit cuts evade wait by 0.6s.",
 "firebreak gate with a fire inlay",
 F::Gate,T::Fire,5,2490.f,505.f,5.2f,14.f,0.39973f,
 E(B::Impact,S::Right,A::Burn,2.3f), // Main
 E(B::Half,S::Caster,A::Ammo,17.f), // Tracks focus
 E(B::Impact,S::Caster,A::Duet,2.f), // Starter ember
 E(B::End,S::Caster,A::Heal,6.f), // Burning season
 E(B::Half,S::Caster,A::Pet,1.7f), // Fire font
 E(B::End,S::Caster,A::Cape,2.7f), // Firebreak rune
 E(B::End,S::Caster,A::Evade,1.4f)), // Tracks cycle

// Conduit / Bridge wire
Power("Conductive web",
 "Conductive web links a target to a neighbor. First hit cuts path waits by 0.6s.",
 "conductive tether with a volt inlay",
 F::Tether,T::Volt,5,2310.f,471.f,5.6f,16.f,0.38923f,
 E(B::Impact,S::Caster,A::Hero,2.3f), // Main
 E(B::Impact,S::Nearby,A::Fork,0.15f), // Conductive rush
 E(B::Impact,S::Last,A::Shock,1.6f), // Wire shout
 E(B::End,S::Caster,A::Ammo,18.f), // Current span
 E(B::Impact,S::Caster,A::Bond,1.7f), // Bridge arc
 E(B::Open,S::Caster,A::Evade,1.f), // Paired banner
 E(B::Half,S::Caster,A::Duet,2.f)), // Conductive flash

// Conduit / Twin terminals
Power("Cable carbine",
 "Cable carbine bounces between targets. First hit returns 6% ammo.",
 "cable ricochet with a volt inlay",
 F::Ricochet,T::Volt,5,2730.f,720.f,3.6f,13.f,0.42414f,
 E(B::Half,S::Origin,A::Shock,1.8f), // Main
 E(B::Impact,S::Origin,A::Lance,0.37f), // Twin shell
 E(B::Open,S::Caster,A::Hero,2.2f), // Paired sign
 E(B::End,S::Caster,A::Spell,1.5f), // Cable spring
 E(B::Impact,S::Caster,A::Cape,2.9f), // Terminals flash
 E(B::Impact,S::Caster,A::Guard,14.f), // Current stock
 E(B::Impact,S::Caster,A::Evade,1.3f)), // Twin wire

// Conduit / Ground fault
Power("Earthing crack",
 "Earthing crack breaks ground in widening circles. First hit restores 6 mana.",
 "earthing shatter with a steel inlay",
 F::Shatter,T::Steel,4,2748.f,541.f,4.7f,16.f,0.50456f,
 E(B::End,S::Caster,A::Hero,2.4f), // Main
 E(B::Open,S::Caster,A::Ammo,17.f), // Fault scope
 E(B::Half,S::Origin,A::Lance,0.33f), // Current salute
 E(B::Impact,S::Aim,A::Burst,0.27f), // Ground force
 E(B::End,S::Caster,A::Mana,11.f), // Paired blast
 E(B::Impact,S::Origin,A::Orbit,0.19f), // Earthing shout
 E(B::Impact,S::Caster,A::Duet,2.2f)), // Fault crash

// Tidekeeper / Low water
Power("Lunar shallows",
 "Lunar shallows pulses five times where you aim. First hit cuts path waits by 0.6s.",
 "lunar field with a water inlay",
 F::Field,T::Water,5,2548.f,523.f,5.2f,16.f,0.39812f,
 E(B::End,S::Right,A::Return,0.31f), // Main
 E(B::Half,S::Caster,A::Duet,1.9f), // Lunar shell
 E(B::Half,S::Caster,A::Pet,1.6f), // Water practice
 E(B::Impact,S::Last,A::Burst,0.26f), // Pull force
 E(B::Open,S::Caster,A::Bond,1.8f), // Low tide
 E(B::Open,S::Caster,A::Ammo,17.f), // Moon wall
 E(B::Half,S::Caster,A::HealCD,2.4f)), // Lunar splash

// Tidekeeper / Turning tide
Power("Rotation gate",
 "Rotation gate leaves a point you can return to. First hit cuts path waits by 0.6s.",
 "rotation recall with a gravity inlay",
 F::Recall,T::Gravity,4,2240.f,420.f,5.3f,17.f,0.49333f,
 E(B::Impact,S::Caster,A::Pull,1.6f), // Main
 E(B::End,S::Origin,A::Orbit,0.2f), // Turning swing
 E(B::Impact,S::Caster,A::Duet,1.8f), // Moon grasp
 E(B::End,S::Caster,A::Spell,1.6f), // Rotation breath
 E(B::Impact,S::Caster,A::HealCD,2.f), // Tide art
 E(B::Impact,S::Origin,A::Lance,0.31f), // Pull line
 E(B::Half,S::Caster,A::Mana,16.f)), // Turning sprint

// Tidekeeper / Spring tide
Power("Swelling wall",
 "Swelling wall sweeps a line of piercing beams. First hit cuts path waits by 0.6s.",
 "swelling gate with a water inlay",
 F::Gate,T::Water,5,2394.f,457.f,5.2f,16.f,0.39926f,
 E(B::Half,S::Last,A::Return,0.28f), // Main
 E(B::End,S::Caster,A::Hero,2.2f), // Tide pace
 E(B::End,S::Caster,A::Duet,2.f), // Pull move
 E(B::End,S::Caster,A::HealCD,2.1f), // Spring cycle
 E(B::Half,S::Caster,A::Cape,2.7f), // Moon relief
 E(B::Half,S::Origin,A::Fork,0.14f), // Swelling mist
 E(B::Half,S::Caster,A::Bond,2.f)), // Tide shower

// Ashspeaker / Pyre choir
Power("Embersong host",
 "Embersong host calls a companion to hunt the pack. First hit heals 4% HP.",
 "embersong summon with a fire inlay",
 F::Summon,T::Fire,6,2814.f,384.f,6.7f,17.f,0.34348f,
 E(B::Impact,S::Pet,A::Burn,2.5f), // Main
 E(B::Impact,S::Aim,A::Lance,0.32f), // Embersong slug
 E(B::Impact,S::Caster,A::Guard,13.f), // Choir ember
 E(B::Impact,S::Aim,A::Burst,0.28f), // Pyre drive
 E(B::Open,S::Caster,A::Heal,7.f), // Pyre relief
 E(B::Impact,S::Caster,A::Hero,2.3f), // Funeral collar
 E(B::Half,S::Caster,A::HealCD,2.6f)), // Embersong den

// Ashspeaker / Last flame
Power("Dirge eruption",
 "Dirge eruption drops four blasts on a marked area. First hit heals 4% HP.",
 "dirge bombard with a fire inlay",
 F::Bombard,T::Fire,4,2954.f,391.f,4.3f,16.f,0.46034f,
 E(B::Impact,S::Left,A::Burn,2.7f), // Main
 E(B::End,S::Caster,A::Guard,13.f), // Last shell
 E(B::End,S::Caster,A::Heal,6.f), // Funeral remedy
 E(B::Impact,S::Caster,A::Spell,1.4f), // Dirge cycle
 E(B::Impact,S::Caster,A::Bond,1.6f), // Flame star
 E(B::End,S::Caster,A::Ammo,19.f), // Pyre balm
 E(B::Impact,S::Caster,A::Pet,2.f)), // Last fire

// Ashspeaker / Smoke rings
Power("Ghostly orbit",
 "Ghostly orbit picks targets as you move. First hit heals 4% HP.",
 "ghostly orbit with a shadow inlay",
 F::Orbit,T::Shadow,6,2184.f,306.f,5.9f,15.f,0.33956f,
 E(B::Half,S::Nearby,A::Stun,0.7f), // Main
 E(B::Impact,S::Origin,A::Orbit,0.2f), // Rings fang
 E(B::Half,S::Caster,A::Heal,7.f), // Pyre nectar
 E(B::Impact,S::Caster,A::Cape,2.9f), // Smoke rhythm
 E(B::Impact,S::Caster,A::Ammo,19.f), // Funeral dusk
 E(B::Impact,S::Origin,A::Fork,0.15f), // Ghostly strike
 E(B::Impact,S::Caster,A::Mana,16.f)), // Rings mist

// Railweaver / Line voltage
Power("Pulse repeater",
 "Pulse repeater sweeps your aim with seven shots. First hit cuts Heal wait by 1.3s.",
 "pulse volley with a volt inlay",
 F::Volley,T::Volt,7,3364.f,228.f,2.9f,13.f,0.33417f,
 E(B::Impact,S::Caster,A::Shock,1.8f), // Main
 E(B::Half,S::Caster,A::Bond,2.f), // Pulse scope
 E(B::Impact,S::Origin,A::Burst,0.28f), // Voltage wave
 E(B::End,S::Caster,A::Spell,1.6f), // Rail clock
 E(B::End,S::Caster,A::Mana,13.f), // Line thunder
 E(B::Half,S::Nearby,A::Fork,0.15f), // Arc reserve
 E(B::Impact,S::Caster,A::Heal,7.f)), // Pulse bolt

// Railweaver / Railgun
Power("Magnetic lance",
 "Magnetic lance sweeps a line of piercing beams. First hit returns 6% ammo.",
 "magnetic gate with a volt inlay",
 F::Gate,T::Volt,5,2274.f,517.f,5.2f,14.f,0.39657f,
 E(B::Half,S::Left,A::Shock,1.9f), // Main
 E(B::End,S::Caster,A::Ammo,18.f), // Railgun course
 E(B::Half,S::Caster,A::Duet,1.9f), // Rail thunder
 E(B::End,S::Caster,A::Bond,1.9f), // Magnetic season
 E(B::Open,S::Caster,A::HealCD,1.9f), // Arc balm
 E(B::Impact,S::Aim,A::Orbit,0.21f), // Arc font
 E(B::End,S::Caster,A::Pet,2.f)), // Railgun word

// Railweaver / Jump shot
Power("Skipping slug",
 "Skipping slug bounces between targets. First hit returns 6% ammo.",
 "skipping ricochet with a steel inlay",
 F::Ricochet,T::Steel,5,2922.f,714.f,3.6f,12.f,0.45589f,
 E(B::End,S::Origin,A::Fork,0.2f), // Main
 E(B::Impact,S::Last,A::Lance,0.3f), // Shot lead
 E(B::Impact,S::Caster,A::Nova,2.f), // Rail belt
 E(B::Impact,S::Aim,A::Burst,0.25f), // Jump force
 E(B::Impact,S::Caster,A::Hero,2.f), // Arc blast
 E(B::End,S::Caster,A::Guard,12.f), // Skipping reserve
 E(B::Open,S::Caster,A::Duet,2.2f)), // Shot pulse

// Rimeguard / Glacial plate
Power("Permafrost wall",
 "Permafrost wall protects a circle around you. First hit heals 4% HP.",
 "permafrost ward with a frost inlay",
 F::Ward,T::Frost,4,1426.f,482.f,5.3f,18.f,0.36213f,
 E(B::Half,S::Origin,A::Freeze,2.8f), // Main
 E(B::Half,S::Caster,A::Cape,2.4f), // Permafrost guard
 E(B::End,S::Caster,A::Mana,11.f), // Plate frost
 E(B::Open,S::Nearby,A::Burst,0.29f), // Glacier engine
 E(B::Open,S::Caster,A::Hero,2.f), // Glacial halo
 E(B::End,S::Caster,A::Evade,1.f), // Blue hail
 E(B::Open,S::Caster,A::Pet,2.3f)), // Permafrost remedy

// Rimeguard / Snowdrift
Power("Blizzard trap",
 "Blizzard trap holds a group with four pulses. First hit sets a 9% shield floor.",
 "blizzard trap with a frost inlay",
 F::Trap,T::Frost,4,2236.f,382.f,5.7f,15.f,0.45538f,
 E(B::Impact,S::Origin,A::Freeze,2.8f), // Main
 E(B::Impact,S::Origin,A::Orbit,0.17f), // Snowdrift cut
 E(B::Impact,S::Caster,A::Pet,1.8f), // Glacier shield
 E(B::End,S::Caster,A::Spell,1.7f), // Blizzard spring
 E(B::Open,S::Caster,A::Ammo,15.f), // Blue snow
 E(B::Impact,S::Last,A::Lance,0.35f), // Ice guard
 E(B::Impact,S::Caster,A::Bond,2.1f)), // Snowdrift snow

// Rimeguard / Ice lance
Power("Serac fracture",
 "Serac fracture breaks ground in widening circles. First hit cuts path waits by 0.6s.",
 "serac shatter with a frost inlay",
 F::Shatter,T::Frost,4,2508.f,511.f,4.7f,16.f,0.50225f,
 E(B::Open,S::Nearby,A::Freeze,2.3f), // Main
 E(B::Impact,S::Origin,A::Fork,0.14f), // Lance rhythm
 E(B::End,S::Caster,A::Guard,15.f), // Glacier dome
 E(B::Half,S::Caster,A::Heal,6.f), // Ice season
 E(B::Impact,S::Caster,A::HealCD,1.9f), // Blue charm
 E(B::End,S::Caster,A::Ammo,19.f), // Serac cold
 E(B::Impact,S::Caster,A::Evade,1.3f)), // Lance cold

// Greensinger / Canopy
Power("Sapling shelter",
 "Sapling shelter protects a circle around you. First hit cuts Heal wait by 1.3s.",
 "sapling ward with a growth inlay",
 F::Ward,T::Growth,4,1282.f,518.f,5.3f,18.f,0.39842f,
 E(B::Half,S::Nearby,A::Burst,0.3f), // Main
 E(B::End,S::Caster,A::Bond,1.7f), // Sapling sight
 E(B::Open,S::Caster,A::Mana,13.f), // Emerald remedy
 E(B::End,S::Caster,A::Nova,1.9f), // Leaf will
 E(B::Impact,S::Nearby,A::Stun,0.7f), // Canopy heart
 E(B::Open,S::Caster,A::Evade,1.2f), // Grove salve
 E(B::Open,S::Caster,A::Duet,2.4f)), // Sapling nectar

// Greensinger / Ivy maze
Power("Tendril maze",
 "Tendril maze links a target to a neighbor. First hit cuts Heal wait by 1.3s.",
 "tendril tether with a growth inlay",
 F::Tether,T::Growth,5,2550.f,507.f,5.6f,17.f,0.38386f,
 E(B::End,S::Caster,A::Spell,1.6f), // Main
 E(B::Impact,S::Aim,A::Fork,0.14f), // Ivy rush
 E(B::Open,S::Caster,A::HealCD,1.9f), // Emerald salve
 E(B::End,S::Caster,A::Evade,1.2f), // Tendril cycle
 E(B::Open,S::Caster,A::Ammo,19.f), // Maze pool
 E(B::Impact,S::Last,A::Lance,0.32f), // Grove aid
 E(B::Open,S::Caster,A::Nova,2.6f)), // Ivy balm

// Greensinger / Seed keeper
Power("Acorn battery",
 "Acorn battery sets four mines across a lane. First hit cuts Heal wait by 1.3s.",
 "acorn mines with a steel inlay",
 F::Mines,T::Steel,4,2428.f,418.f,6.1f,17.f,0.50969f,
 E(B::Impact,S::Origin,A::Lance,0.34f), // Main
 E(B::Open,S::Caster,A::Heal,6.f), // Keeper plate
 E(B::End,S::Caster,A::HealCD,2.3f), // Grove pulse
 E(B::Impact,S::Caster,A::Bond,1.6f), // Seed span
 E(B::Impact,S::Aim,A::Burst,0.29f), // Emerald burst
 E(B::Impact,S::Last,A::Orbit,0.19f), // Acorn flare
 E(B::Impact,S::Caster,A::Spell,1.8f)), // Keeper wave

// Astronomer / Dark matter
Power("Singularity rim",
 "Singularity rim picks targets as you move. First hit cuts evade wait by 0.6s.",
 "singularity orbit with a gravity inlay",
 F::Orbit,T::Gravity,6,2304.f,312.f,5.9f,14.f,0.33523f,
 E(B::Impact,S::Nearby,A::Pull,1.9f), // Main
 E(B::End,S::Caster,A::Evade,1.2f), // Singularity pace
 E(B::Impact,S::Last,A::Stun,0.6f), // Matter halt
 E(B::Impact,S::Nearby,A::Burst,0.25f), // Suns spirit
 E(B::Impact,S::Caster,A::Spell,1.4f), // Dark grasp
 E(B::Half,S::Caster,A::Guard,13.f), // Twin chant
 E(B::Open,S::Caster,A::Heal,6.f)), // Singularity net

// Astronomer / Aphelion
Power("Comet passage",
 "Comet passage leaves a point you can return to. First hit cuts evade wait by 0.6s.",
 "comet recall with a gravity inlay",
 F::Recall,T::Gravity,4,2192.f,408.f,5.3f,15.f,0.48165f,
 E(B::End,S::Aim,A::Pull,2.f), // Main
 E(B::Impact,S::Aim,A::Orbit,0.18f), // Aphelion blade
 E(B::Half,S::Caster,A::Spell,1.4f), // Suns spell
 E(B::Half,S::Caster,A::Hero,2.1f), // Comet span
 E(B::Open,S::Caster,A::Bond,2.f), // Twin tonic
 E(B::Impact,S::Aim,A::Lance,0.31f), // Star hook
 E(B::End,S::Caster,A::Mana,14.f)), // Aphelion snare

// Astronomer / Starfall
Power("Meteor crater",
 "Meteor crater drops four blasts on a marked area. First hit restores 6 mana.",
 "meteor bombard with a fire inlay",
 F::Bombard,T::Fire,4,2834.f,421.f,4.3f,14.f,0.51596f,
 E(B::Half,S::Caster,A::Burn,2.2f), // Main
 E(B::Half,S::Caster,A::Ammo,19.f), // Twin eye
 E(B::Open,S::Caster,A::Spell,1.5f), // Cinder ritual
 E(B::Impact,S::Caster,A::Cape,2.6f), // Starfall dance
 E(B::Impact,S::Caster,A::HealCD,2.4f), // Suns blast
 E(B::Impact,S::Origin,A::Fork,0.16f), // Meteor ash
 E(B::End,S::Caster,A::Hero,2.7f)), // Twin ash

// Sharpshooter / Long barrel
Power("Rifled repeater",
 "Rifled repeater sweeps your aim with seven shots. First hit returns 6% ammo.",
 "rifled volley with a steel inlay",
 F::Volley,T::Steel,7,3148.f,240.f,2.9f,12.f,0.33588f,
 E(B::End,S::Aim,A::Lance,0.39f), // Main
 E(B::Open,S::Aim,A::Fork,0.17f), // Rifled cadence
 E(B::Half,S::Caster,A::Mana,11.f), // Barrel loader
 E(B::Half,S::Caster,A::Spell,1.4f), // Picture dance
 E(B::Impact,S::Nearby,A::Burst,0.24f), // Long gale
 E(B::Open,S::Caster,A::Cape,2.7f), // Sight pack
 E(B::Open,S::Caster,A::Bond,2.1f)), // Rifled blast

// Sharpshooter / Range card
Power("Parallax split",
 "Parallax split bounces between targets. First hit returns 6% ammo.",
 "parallax ricochet with a light inlay",
 F::Ricochet,T::Light,5,2778.f,720.f,3.6f,12.f,0.43996f,
 E(B::Half,S::Origin,A::Fork,0.16f), // Main
 E(B::Open,S::Nearby,A::Lance,0.37f), // Range burst
 E(B::End,S::Caster,A::Heal,7.f), // Sight rack
 E(B::End,S::Caster,A::Mana,12.f), // Parallax reign
 E(B::End,S::Caster,A::Cape,2.5f), // Card veil
 E(B::Open,S::Caster,A::Pet,1.6f), // Picture latch
 E(B::Half,S::Origin,A::Burst,0.34f)), // Range bubble

// Sharpshooter / Eagle eye
Power("Spotter drone",
 "Spotter drone calls a companion to hunt the pack. First hit cuts pet wait by 1.1s.",
 "spotter summon with a steel inlay",
 F::Summon,T::Steel,6,2550.f,366.f,6.7f,17.f,0.36043f,
 E(B::End,S::Nearby,A::Lance,0.39f), // Main
 E(B::Impact,S::Caster,A::Spell,1.4f), // Eye step
 E(B::Half,S::Caster,A::Ammo,18.f), // Picture slide
 E(B::Impact,S::Origin,A::Burst,0.26f), // Eagle will
 E(B::Open,S::Caster,A::Mana,13.f), // Sight roar
 E(B::Impact,S::Aim,A::Orbit,0.19f), // Spotter trail
 E(B::End,S::Caster,A::Guard,17.f)), // Eye crash

// Gunsmith / Proof house
Power("Anvil repeater",
 "Anvil repeater sets a gun near your aim. First hit returns 6% ammo.",
 "anvil turret with a steel inlay",
 F::Turret,T::Steel,8,2808.f,396.f,6.9f,18.f,0.28781f,
 E(B::Half,S::Caster,A::Nova,2.2f), // Main
 E(B::Half,S::Aim,A::Fork,0.17f), // Anvil flurry
 E(B::Impact,S::Origin,A::Burst,0.26f), // House wave
 E(B::Impact,S::Origin,A::Lance,0.36f), // Iron will
 E(B::Impact,S::Caster,A::Evade,1.2f), // Proof flare
 E(B::Impact,S::Caster,A::Duet,1.7f), // Round move
 E(B::Open,S::Caster,A::Heal,7.f)), // Anvil blast

// Gunsmith / Spare parts
Power("Rivet launcher",
 "Rivet launcher sweeps your aim with seven shots. First hit cuts Bond Art wait by 1.2s.",
 "rivet volley with a fire inlay",
 F::Volley,T::Fire,7,3220.f,240.f,2.9f,12.f,0.36918f,
 E(B::Half,S::Last,A::Burn,2.5f), // Main
 E(B::End,S::Caster,A::Pet,1.6f), // Spare line
 E(B::Impact,S::Last,A::Burst,0.28f), // Proof gale
 E(B::End,S::Caster,A::Evade,1.1f), // Rivet pulse
 E(B::End,S::Caster,A::Nova,2.1f), // Parts lock
 E(B::Impact,S::Aim,A::Lance,0.32f), // Round cinder
 E(B::End,S::Caster,A::HealCD,2.7f)), // Spare torch

// Gunsmith / Gun oil
Power("Greased slide",
 "Greased slide cuts a path through a crowd. First hit cuts cape wait by 1.5s.",
 "greased evade with a steel inlay",
 F::Evade,T::Steel,3,566.f,338.f,2.6f,13.f,0.59394f,
 E(B::Impact,S::Left,A::Lance,0.38f), // Main
 E(B::Impact,S::Aim,A::Orbit,0.17f), // Oil step
 E(B::Open,S::Origin,A::Burst,0.28f), // Round wave
 E(B::Open,S::Caster,A::HealCD,2.2f), // Gun watch
 E(B::Open,S::Caster,A::Mana,11.f), // Proof cache
 E(B::End,S::Caster,A::Guard,13.f), // Greased blast
 E(B::Open,S::Caster,A::Nova,2.5f)), // Oil path

// Musketeer / Volley drill
Power("Platoon volley",
 "Platoon volley sweeps your aim with seven shots. First hit cuts path waits by 0.6s.",
 "platoon volley with a fire inlay",
 F::Volley,T::Fire,7,3196.f,234.f,2.9f,13.f,0.35544f,
 E(B::Half,S::Origin,A::Burn,2.3f), // Main
 E(B::Half,S::Origin,A::Lance,0.3f), // Platoon shell
 E(B::End,S::Caster,A::Duet,1.9f), // Drill move
 E(B::Open,S::Caster,A::Mana,12.f), // Volley call
 E(B::Half,S::Caster,A::Nova,2.1f), // Volley flame
 E(B::Half,S::Caster,A::HealCD,2.2f), // Fire turn
 E(B::Half,S::Caster,A::Guard,14.f)), // Platoon coal

// Musketeer / Bayonet
Power("Socket thrust",
 "Socket thrust makes four cuts as you turn. First hit cuts path waits by 0.6s.",
 "socket blade with a steel inlay",
 F::Blade,T::Steel,4,490.f,357.f,2.9f,13.f,0.53491f,
 E(B::Open,S::Right,A::Lance,0.41f), // Main
 E(B::Open,S::Aim,A::Stun,0.7f), // Bayonet shell
 E(B::Impact,S::Caster,A::Duet,1.8f), // Bayonet stagger
 E(B::Half,S::Aim,A::Burst,0.25f), // Socket force
 E(B::Half,S::Caster,A::Bond,1.9f), // Fire blast
 E(B::Impact,S::Aim,A::Orbit,0.19f), // Rank turn
 E(B::Impact,S::Caster,A::Cape,3.1f)), // Bayonet burst

// Musketeer / Drum beat
Power("Drummer escort",
 "Drummer escort calls a companion to hunt the pack. First hit cuts path waits by 0.6s.",
 "drummer summon with a light inlay",
 F::Summon,T::Light,6,2838.f,408.f,6.7f,18.f,0.32845f,
 E(B::End,S::Caster,A::Bond,2.2f), // Main
 E(B::End,S::Caster,A::Mana,14.f), // Beat step
 E(B::Half,S::Caster,A::Heal,6.f), // Drummer shell
 E(B::Open,S::Caster,A::HealCD,2.1f), // Drum march
 E(B::Open,S::Caster,A::Duet,1.7f), // Fire stance
 E(B::Impact,S::Aim,A::Fork,0.17f), // Drummer bell
 E(B::Impact,S::Last,A::Lance,0.44f)), // Beat collar

// Outrider / Quick draw
Power("Revolver wheel",
 "Revolver wheel picks targets as you move. First hit cuts evade wait by 0.6s.",
 "revolver orbit with a steel inlay",
 F::Orbit,T::Steel,6,2376.f,282.f,5.9f,14.f,0.31241f,
 E(B::Half,S::Caster,A::Lance,0.4f), // Main
 E(B::Open,S::Caster,A::Guard,14.f), // Revolver coat
 E(B::End,S::Nearby,A::Stun,0.6f), // Draw halt
 E(B::Open,S::Caster,A::Spell,1.6f), // Door spark
 E(B::Half,S::Caster,A::Evade,1.f), // Quick heel
 E(B::Impact,S::Origin,A::Burst,0.23f), // Revolving roar
 E(B::Impact,S::Caster,A::Bond,2.f)), // Revolver blast

// Outrider / Dust trail
Power("Outlaw retreat",
 "Outlaw retreat leaves a point you can return to. First hit cuts evade wait by 0.6s.",
 "outlaw recall with a shadow inlay",
 F::Recall,T::Shadow,4,2144.f,396.f,5.3f,15.f,0.47608f,
 E(B::Half,S::Origin,A::Stun,0.7f), // Main
 E(B::Impact,S::Last,A::Orbit,0.21f), // Dust point
 E(B::End,S::Caster,A::Nova,1.8f), // Revolving haze
 E(B::Half,S::Caster,A::Pet,1.8f), // Outlaw march
 E(B::Open,S::Caster,A::Hero,2.1f), // Trail shield
 E(B::Impact,S::Last,A::Lance,0.36f), // Door lock
 E(B::End,S::Caster,A::Bond,2.f)), // Dust wing

// Outrider / Hot brass
Power("Cartridge hop",
 "Cartridge hop bounces between targets. First hit cuts evade wait by 0.6s.",
 "cartridge ricochet with a fire inlay",
 F::Ricochet,T::Fire,5,3018.f,702.f,3.6f,12.f,0.45698f,
 E(B::Impact,S::Origin,A::Burn,2.6f), // Main
 E(B::End,S::Caster,A::Hero,2.2f), // Brass scope
 E(B::End,S::Caster,A::Evade,1.2f), // Door stride
 E(B::Impact,S::Last,A::Burst,0.25f), // Hot spirit
 E(B::Open,S::Caster,A::HealCD,1.9f), // Revolving torch
 E(B::Impact,S::Nearby,A::Fork,0.16f), // Cartridge drum
 E(B::Open,S::Caster,A::Bond,2.f)), // Brass coal

// Bombardier / Shelling
Power("Siege barrage",
 "Siege barrage drops four blasts on a marked area. First hit sets a 9% shield floor.",
 "siege bombard with a fire inlay",
 F::Bombard,T::Fire,4,2810.f,451.f,4.3f,15.f,0.5173f,
 E(B::Half,S::Right,A::Burn,2.2f), // Main
 E(B::Half,S::Aim,A::Fork,0.17f), // Siege rush
 E(B::End,S::Caster,A::Evade,1.2f), // Air sun
 E(B::Impact,S::Aim,A::Burst,0.28f), // Cinder core
 E(B::End,S::Caster,A::Duet,2.2f), // Shelling stance
 E(B::Impact,S::Origin,A::Orbit,0.21f), // Strike coal
 E(B::Half,S::Caster,A::HealCD,2.2f)), // Siege torch

// Bombardier / Airburst
Power("Flak umbrella",
 "Flak umbrella sets a gun near your aim. First hit cuts cape wait by 1.5s.",
 "flak turret with a steel inlay",
 F::Turret,T::Steel,8,2568.f,348.f,6.9f,18.f,0.26402f,
 E(B::Open,S::Nearby,A::Lance,0.36f), // Main
 E(B::End,S::Caster,A::Guard,13.f), // Airburst guard
 E(B::Impact,S::Nearby,A::Burst,0.25f), // Strike pulse
 E(B::Half,S::Caster,A::Heal,6.f), // Flak breath
 E(B::Impact,S::Caster,A::HealCD,2.f), // Air bloom
 E(B::Half,S::Caster,A::Duet,2.1f), // Iron turn
 E(B::Impact,S::Caster,A::Bond,2.2f)), // Airburst path

// Bombardier / Shaped charge
Power("Shrapnel field",
 "Shrapnel field sets four mines across a lane. First hit cuts path waits by 0.6s.",
 "shrapnel mines with a fire inlay",
 F::Mines,T::Fire,4,2524.f,394.f,6.1f,15.f,0.5206f,
 E(B::Open,S::Caster,A::Burn,2.4f), // Main
 E(B::Half,S::Caster,A::Ammo,18.f), // Charge grip
 E(B::Impact,S::Caster,A::Pet,1.8f), // Strike cinder
 E(B::End,S::Caster,A::Spell,1.5f), // Shaped clock
 E(B::Half,S::Caster,A::Cape,2.7f), // Air form
 E(B::Impact,S::Nearby,A::Lance,0.29f), // Shrapnel ember
 E(B::Impact,S::Last,A::Burst,0.34f)), // Charge roar

// Scattergunner / Snake eyes
Power("Buckshot spray",
 "Buckshot spray sweeps your aim with seven shots. First hit restores 6 mana.",
 "buckshot volley with a steel inlay",
 F::Volley,T::Steel,7,3172.f,216.f,2.9f,13.f,0.33073f,
 E(B::Half,S::Pet,A::Lance,0.38f), // Main
 E(B::Open,S::Caster,A::Nova,2.f), // Buckshot burst
 E(B::End,S::Caster,A::Guard,13.f), // Eyes veil
 E(B::Open,S::Caster,A::Duet,1.8f), // Choke reserve
 E(B::Open,S::Nearby,A::Burst,0.25f), // Snake blast
 E(B::Open,S::Caster,A::HealCD,1.9f), // Full bolt
 E(B::End,S::Caster,A::Bond,2.1f)), // Buckshot pulse

// Scattergunner / Blunderbuss
Power("Scattershot hop",
 "Scattershot hop bounces between targets. First hit returns 6% ammo.",
 "scattershot ricochet with a fire inlay",
 F::Ricochet,T::Fire,5,2898.f,678.f,3.6f,14.f,0.46306f,
 E(B::Open,S::Caster,A::Ammo,20.f), // Main
 E(B::Impact,S::Last,A::Fork,0.15f), // Blunderbuss rush
 E(B::Open,S::Nearby,A::Burn,2.3f), // Choke dome
 E(B::Impact,S::Origin,A::Burst,0.24f), // Scattershot drive
 E(B::Open,S::Caster,A::Mana,13.f), // Full blaze
 E(B::Half,S::Caster,A::Evade,1.2f), // Cinder veil
 E(B::Half,S::Caster,A::Cape,3.2f)), // Blunderbuss torch

// Scattergunner / Brush guard
Power("Stock reversal",
 "Stock reversal turns three hits into counters. First hit sets a 9% shield floor.",
 "stock retaliate with a steel inlay",
 F::Retaliate,T::Steel,3,2264.f,384.f,4.5f,17.f,0.63564f,
 E(B::Impact,S::Last,A::Lance,0.4f), // Main
 E(B::Impact,S::Last,A::Orbit,0.21f), // Guard blade
 E(B::Impact,S::Origin,A::Repel,2.1f), // Choke shove
 E(B::End,S::Caster,A::Spell,1.5f), // Brush sweep
 E(B::Impact,S::Caster,A::Ammo,17.f), // Full veil
 E(B::Open,S::Caster,A::Heal,6.f), // Stock wake
 E(B::Half,S::Aim,A::Burst,0.34f)), // Guard blast

// Railgunner / Cap bank
Power("Cathode beam",
 "Cathode beam sweeps a line of piercing beams. First hit restores 6 mana.",
 "cathode gate with a volt inlay",
 F::Gate,T::Volt,5,2250.f,457.f,5.2f,14.f,0.39394f,
 E(B::Open,S::Left,A::Shock,1.9f), // Main
 E(B::Open,S::Caster,A::Bond,1.6f), // Cathode gait
 E(B::Impact,S::Origin,A::Return,0.27f), // Bank wire
 E(B::Impact,S::Nearby,A::Lance,0.34f), // Driver rhythm
 E(B::Impact,S::Origin,A::Freeze,2.2f), // Cap pool
 E(B::Open,S::Caster,A::Cape,2.8f), // Coil word
 E(B::Impact,S::Last,A::Burn,2.6f)), // Cathode chant

// Railgunner / Arc chamber
Power("Polarity sling",
 "Polarity sling breaks ground in widening circles. First hit returns 6% ammo.",
 "polarity shatter with a volt inlay",
 F::Shatter,T::Volt,4,2676.f,511.f,4.7f,15.f,0.4669f,
 E(B::Open,S::Pet,A::Shock,2.f), // Main
 E(B::Half,S::Origin,A::Fork,0.17f), // Arc fire
 E(B::Impact,S::Caster,A::Bond,1.8f), // Coil belt
 E(B::Impact,S::Caster,A::Pet,1.8f), // Polarity call
 E(B::Impact,S::Caster,A::Cape,2.9f), // Chamber arc
 E(B::Half,S::Caster,A::Duet,2.1f), // Driver move
 E(B::Open,S::Caster,A::Nova,2.4f)), // Arc spark

// Railgunner / Iron dust
Power("Ferrite cloud",
 "Ferrite cloud pulses five times where you aim. First hit returns 6% ammo.",
 "ferrite field with a steel inlay",
 F::Field,T::Steel,5,2356.f,475.f,5.2f,16.f,0.38005f,
 E(B::Impact,S::Caster,A::Ammo,20.f), // Main
 E(B::Impact,S::Aim,A::Lance,0.33f), // Dust guard
 E(B::Half,S::Caster,A::Hero,2.3f), // Driver shells
 E(B::Impact,S::Origin,A::Burst,0.25f), // Iron force
 E(B::End,S::Caster,A::Bond,1.7f), // Coil gale
 E(B::Impact,S::Nearby,A::Orbit,0.18f), // Ferrite pack
 E(B::End,S::Caster,A::Duet,2.4f)), // Dust blast

// Bowyer / War bow
Power("Yewwood volley",
 "Yewwood volley sweeps your aim with seven shots. First hit cuts Heal wait by 1.3s.",
 "yewwood volley with a growth inlay",
 F::Volley,T::Growth,7,3244.f,240.f,2.9f,11.f,0.32862f,
 E(B::Half,S::Aim,A::Fork,0.16f), // Main
 E(B::Half,S::Caster,A::Cape,2.9f), // Yewwood grip
 E(B::Open,S::Caster,A::Pet,1.5f), // Bow salve
 E(B::Impact,S::Nearby,A::Freeze,2.4f), // Leaf pulse
 E(B::Impact,S::Last,A::Burn,1.9f), // War cache
 E(B::Impact,S::Aim,A::Pull,1.7f), // Broadhead heart
 E(B::Impact,S::Origin,A::Orbit,0.2f)), // Yewwood nectar

// Bowyer / Bowstring
Power("Braided snare",
 "Braided snare links a target to a neighbor. First hit cuts path waits by 0.6s.",
 "braided tether with a growth inlay",
 F::Tether,T::Growth,5,2526.f,471.f,5.6f,16.f,0.38729f,
 E(B::Half,S::Caster,A::Spell,1.9f), // Main
 E(B::Impact,S::Caster,A::Nova,2.f), // Bowstring pace
 E(B::End,S::Caster,A::HealCD,2.4f), // Leaf aid
 E(B::Impact,S::Origin,A::Burst,0.29f), // Braided might
 E(B::End,S::Caster,A::Pet,1.6f), // Broadhead wall
 E(B::End,S::Caster,A::Duet,2.2f), // Root move
 E(B::Open,S::Caster,A::Bond,1.9f)), // Bowstring bloom

// Bowyer / Flight fletch
Power("Falcon escort",
 "Falcon escort calls a companion to hunt the pack. First hit cuts Heal wait by 1.3s.",
 "falcon summon with a steel inlay",
 F::Summon,T::Steel,6,2742.f,426.f,6.7f,16.f,0.32454f,
 E(B::Impact,S::Nearby,A::Repel,1.9f), // Main
 E(B::End,S::Aim,A::Lance,0.36f), // Fletch slug
 E(B::End,S::Caster,A::Heal,5.f), // Iron nest
 E(B::Half,S::Caster,A::Guard,12.f), // Flight reserve
 E(B::Open,S::Caster,A::Ammo,19.f), // Broadhead remedy
 E(B::Half,S::Caster,A::Nova,1.9f), // Falcon voice
 E(B::Impact,S::Last,A::Burst,0.29f)), // Fletch burst

// Saboteur / Quiet steps
Power("Footfall mines",
 "Footfall mines sets four mines across a lane. First hit cuts path waits by 0.6s.",
 "footfall mines with a shadow inlay",
 F::Mines,T::Shadow,4,2308.f,394.f,6.1f,15.f,0.54093f,
 E(B::End,S::Pet,A::Stun,0.7f), // Main
 E(B::Open,S::Caster,A::Hero,2.1f), // Footfall guard
 E(B::Open,S::Caster,A::HealCD,1.9f), // Step fog
 E(B::Half,S::Caster,A::Heal,6.f), // Fuse reign
 E(B::Impact,S::Caster,A::Cape,2.7f), // Quiet flash
 E(B::Impact,S::Nearby,A::Fork,0.17f), // Silent oath
 E(B::Open,S::Caster,A::Bond,2.f)), // Footfall flare

// Saboteur / Sabotage
Power("Detonator wake",
 "Detonator wake holds a group with four pulses. First hit sets a 9% shield floor.",
 "detonator trap with a fire inlay",
 F::Trap,T::Fire,4,2428.f,400.f,5.7f,17.f,0.46753f,
 E(B::Half,S::Aim,A::Burn,2.5f), // Main
 E(B::Impact,S::Origin,A::Lance,0.33f), // Sabotage caliber
 E(B::Half,S::Caster,A::Hero,2.4f), // Fuse salute
 E(B::Impact,S::Last,A::Burst,0.29f), // Detonator core
 E(B::Impact,S::Caster,A::Mana,11.f), // Silent flame
 E(B::End,S::Caster,A::Ammo,17.f), // Cinder call
 E(B::Half,S::Caster,A::Pet,2.1f)), // Sabotage coal

// Saboteur / Egress
Power("Escape hatch",
 "Escape hatch leaves a point you can return to. First hit cuts cape wait by 1.5s.",
 "escape recall with a shadow inlay",
 F::Recall,T::Shadow,4,2024.f,444.f,5.3f,16.f,0.4577f,
 E(B::Half,S::Right,A::Stun,0.7f), // Main
 E(B::Impact,S::Origin,A::Orbit,0.18f), // Silent fang
 E(B::End,S::Caster,A::Hero,2.f), // Night sign
 E(B::Open,S::Caster,A::Nova,2.f), // Egress pulse
 E(B::Open,S::Caster,A::Ammo,17.f), // Fuse mist
 E(B::End,S::Caster,A::HealCD,2.2f), // Escape skid
 E(B::Open,S::Caster,A::Duet,2.f)), // Silent dusk

// Dragoon / Wing spear
Power("Lancer flight",
 "Lancer flight cuts a path through a crowd. First hit cuts cape wait by 1.5s.",
 "lancer evade with a light inlay",
 F::Evade,T::Light,3,582.f,356.f,2.6f,12.f,0.5988f,
 E(B::Impact,S::Origin,A::Fork,0.18f), // Main
 E(B::Half,S::Origin,A::Orbit,0.21f), // Lancer swing
 E(B::End,S::Caster,A::Pet,1.8f), // Spear hem
 E(B::Half,S::Caster,A::Duet,2.f), // Lance sweep
 E(B::End,S::Caster,A::Hero,1.9f), // Wing mirror
 E(B::End,S::Caster,A::Bond,1.8f), // Sky sash
 E(B::Impact,S::Origin,A::Freeze,2.9f)), // Lancer dome

// Dragoon / Pike line
Power("Pikeman guard",
 "Pikeman guard makes four cuts as you turn. First hit cuts cape wait by 1.5s.",
 "pikeman blade with a steel inlay",
 F::Blade,T::Steel,4,490.f,339.f,2.9f,12.f,0.59139f,
 E(B::Open,S::Aim,A::Lance,0.42f), // Main
 E(B::End,S::Caster,A::Cape,2.9f), // Pike trail
 E(B::Impact,S::Nearby,A::Stun,0.6f), // Sky fold
 E(B::Impact,S::Aim,A::Burst,0.25f), // Pikeman charge
 E(B::Open,S::Caster,A::Pet,1.9f), // Line cover
 E(B::Half,S::Caster,A::Ammo,18.f), // Lance fold
 E(B::End,S::Caster,A::Nova,2.2f)), // Pike roar

// Dragoon / Cloud step
Power("Sunward leap",
 "Sunward leap leaves a point you can return to. First hit cuts cape wait by 1.5s.",
 "sunward recall with a light inlay",
 F::Recall,T::Light,4,2264.f,420.f,5.3f,16.f,0.49672f,
 E(B::Impact,S::Caster,A::Cape,3.2f), // Main
 E(B::Impact,S::Nearby,A::Lance,0.29f), // Step shell
 E(B::Half,S::Caster,A::HealCD,2.4f), // Lance hem
 E(B::Half,S::Caster,A::Bond,1.8f), // Cloud reign
 E(B::Impact,S::Nearby,A::Freeze,2.4f), // Sky halo
 E(B::Impact,S::Aim,A::Fork,0.18f), // Sunward hem
 E(B::Open,S::Caster,A::Mana,14.f)), // Step guard

// Swordmaster / First cut
Power("Scabbard flash",
 "Scabbard flash makes four cuts as you turn. First hit cuts evade wait by 0.6s.",
 "scabbard blade with a steel inlay",
 F::Blade,T::Steel,4,490.f,321.f,2.9f,13.f,0.55075f,
 E(B::Half,S::Caster,A::Stun,0.6f), // Main
 E(B::Impact,S::Origin,A::Orbit,0.18f), // Scabbard edge
 E(B::Half,S::Origin,A::Burst,0.23f), // Cut roar
 E(B::End,S::Nearby,A::Lance,0.37f), // Cuts might
 E(B::Open,S::Caster,A::Duet,1.9f), // First turn
 E(B::Impact,S::Aim,A::Fork,0.15f), // Seven halt
 E(B::Half,S::Caster,A::HealCD,2.3f)), // Scabbard balm

// Swordmaster / True parry
Power("Rapier counter",
 "Rapier counter turns three hits into counters. First hit cuts path waits by 0.6s.",
 "rapier retaliate with a light inlay",
 F::Retaliate,T::Light,3,2456.f,342.f,4.5f,16.f,0.57194f,
 E(B::Half,S::Last,A::Burst,0.32f), // Main
 E(B::Open,S::Caster,A::Ammo,16.f), // True padding
 E(B::End,S::Caster,A::Duet,1.7f), // Seven path
 E(B::Impact,S::Caster,A::Bond,1.8f), // Rapier march
 E(B::Impact,S::Nearby,A::Repel,2.1f), // Parry gale
 E(B::Impact,S::Aim,A::Lance,0.29f), // Cuts stance
 E(B::Half,S::Caster,A::Cape,3.f)), // True veil

// Swordmaster / Sword storm
Power("Claymore sweep",
 "Claymore sweep picks targets as you move. First hit cuts path waits by 0.6s.",
 "claymore orbit with a steel inlay",
 F::Orbit,T::Steel,6,2208.f,288.f,5.9f,15.f,0.33395f,
 E(B::End,S::Pet,A::Lance,0.42f), // Main
 E(B::End,S::Origin,A::Stun,0.5f), // Storm course
 E(B::Half,S::Caster,A::Duet,1.9f), // Cuts turn
 E(B::Impact,S::Caster,A::Hero,1.9f), // Sword clock
 E(B::End,S::Caster,A::Mana,13.f), // Seven mind
 E(B::End,S::Caster,A::Ammo,18.f), // Claymore halt
 E(B::Half,S::Aim,A::Burst,0.27f)), // Storm roar

// Reaver / War axe
Power("Execution arc",
 "Execution arc makes four cuts as you turn. First hit heals 4% HP.",
 "execution blade with a shadow inlay",
 F::Blade,T::Shadow,4,557.f,303.f,2.9f,13.f,0.53967f,
 E(B::Open,S::Left,A::Stun,0.7f), // Main
 E(B::Open,S::Caster,A::Mana,12.f), // Execution gait
 E(B::Open,S::Caster,A::Bond,2.f), // Axe eclipse
 E(B::Half,S::Caster,A::Spell,1.7f), // Keel dance
 E(B::Open,S::Caster,A::Hero,2.2f), // War nectar
 E(B::Half,S::Origin,A::Orbit,0.2f), // Crimson fog
 E(B::End,S::Caster,A::Pet,2.1f)), // Execution slam

// Reaver / Plunder
Power("Boarding sweep",
 "Boarding sweep cuts a path through a crowd. First hit heals 4% HP.",
 "boarding evade with a water inlay",
 F::Evade,T::Water,3,598.f,362.f,2.6f,13.f,0.60752f,
 E(B::Open,S::Caster,A::Return,0.32f), // Main
 E(B::Impact,S::Last,A::Lance,0.37f), // Plunder burst
 E(B::Impact,S::Nearby,A::Stun,0.7f), // Keel torrent
 E(B::Open,S::Nearby,A::Burst,0.28f), // Boarding might
 E(B::Impact,S::Last,A::Burn,2.2f), // Crimson cycle
 E(B::Open,S::Origin,A::Fork,0.16f), // Brine feed
 E(B::Half,S::Caster,A::Pet,1.9f)), // Plunder path

// Reaver / Severance
Power("Keel fracture",
 "Keel fracture breaks ground in widening circles. First hit heals 4% HP.",
 "keel shatter with a shadow inlay",
 F::Shatter,T::Shadow,4,2484.f,529.f,4.7f,16.f,0.52363f,
 E(B::Open,S::Caster,A::Stun,0.7f), // Main
 E(B::Open,S::Caster,A::Guard,13.f), // Crimson gauge
 E(B::Open,S::Caster,A::Heal,5.f), // Night tonic
 E(B::Open,S::Caster,A::HealCD,2.2f), // Severance rhythm
 E(B::Open,S::Caster,A::Duet,2.f), // Keel path
 E(B::Impact,S::Caster,A::Hero,2.f), // Keel shade
 E(B::Impact,S::Last,A::Pull,1.9f)), // Crimson dust

// Shieldbearer / Tower shield
Power("Pavise stand",
 "Pavise stand protects a circle around you. First hit cuts Heal wait by 1.3s.",
 "pavise ward with a steel inlay",
 F::Ward,T::Steel,4,1402.f,488.f,5.3f,17.f,0.39676f,
 E(B::Open,S::Origin,A::Lance,0.37f), // Main
 E(B::Open,S::Caster,A::Nova,2.1f), // Pavise eye
 E(B::End,S::Nearby,A::Burst,0.24f), // Shield shock
 E(B::End,S::Caster,A::Hero,2.3f), // Rush will
 E(B::Half,S::Caster,A::Mana,13.f), // Tower herb
 E(B::Half,S::Caster,A::Pet,1.6f), // Shield mail
 E(B::End,S::Caster,A::Duet,2.f)), // Pavise nectar

// Shieldbearer / Ram plate
Power("Battering dash",
 "Battering dash cuts a path through a crowd. First hit cuts Heal wait by 1.3s.",
 "battering evade with a steel inlay",
 F::Evade,T::Steel,3,542.f,392.f,2.6f,12.f,0.60267f,
 E(B::Half,S::Caster,A::Cape,3.1f), // Main
 E(B::Open,S::Nearby,A::Orbit,0.17f), // Ram thrust
 E(B::Half,S::Caster,A::HealCD,2.2f), // Shield kit
 E(B::Half,S::Origin,A::Lance,0.31f), // Battering reserve
 E(B::Impact,S::Last,A::Shock,1.6f), // Plate oath
 E(B::Impact,S::Aim,A::Stun,0.6f), // Rush cloak
 E(B::Half,S::Nearby,A::Burst,0.34f)), // Ram crash

// Shieldbearer / Vow steel
Power("Oath reversal",
 "Oath reversal turns three hits into counters. First hit cuts Heal wait by 1.3s.",
 "oath retaliate with a light inlay",
 F::Retaliate,T::Light,3,2456.f,348.f,4.5f,17.f,0.58169f,
 E(B::End,S::Last,A::Burst,0.31f), // Main
 E(B::Open,S::Caster,A::Pet,1.5f), // Steel guard
 E(B::Half,S::Caster,A::Bond,1.7f), // Rush clinic
 E(B::Half,S::Caster,A::Spell,1.5f), // Vow spring
 E(B::End,S::Caster,A::Ammo,16.f), // Shield shell
 E(B::Impact,S::Aim,A::Fork,0.15f), // Oath shove
 E(B::End,S::Caster,A::Evade,1.2f)), // Steel bubble

// Pitfighter / Uppercut
Power("Prizefighter jab",
 "Prizefighter jab makes four cuts as you turn. First hit cuts Heal wait by 1.3s.",
 "prizefighter blade with a fire inlay",
 F::Blade,T::Fire,4,490.f,321.f,2.9f,14.f,0.53678f,
 E(B::Open,S::Right,A::Burn,2.6f), // Main
 E(B::End,S::Last,A::Orbit,0.18f), // Prizefighter fist
 E(B::Open,S::Origin,A::Stun,0.6f), // Title ash
 E(B::Impact,S::Origin,A::Burst,0.24f), // Cinder drive
 E(B::Open,S::Caster,A::HealCD,2.f), // Uppercut remedy
 E(B::Half,S::Caster,A::Hero,2.1f), // Bout ash
 E(B::End,S::Caster,A::Duet,2.f)), // Prizefighter halt

// Pitfighter / Footwork
Power("Boxer shuffle",
 "Boxer shuffle cuts a path through a crowd. First hit heals 4% HP.",
 "boxer evade with a shadow inlay",
 F::Evade,T::Shadow,3,606.f,368.f,2.6f,14.f,0.59771f,
 E(B::End,S::Last,A::Stun,0.6f), // Main
 E(B::End,S::Nearby,A::Lance,0.31f), // Footwork carbine
 E(B::Impact,S::Origin,A::Return,0.31f), // Bout relief
 E(B::Impact,S::Origin,A::Repel,1.7f), // Boxer pulse
 E(B::Impact,S::Aim,A::Burn,2.f), // Title remedy
 E(B::Impact,S::Aim,A::Shock,1.7f), // Night mist
 E(B::Impact,S::Aim,A::Fork,0.21f)), // Footwork veil

// Pitfighter / Rope line
Power("Ringside wall",
 "Ringside wall sweeps a line of piercing beams. First hit heals 4% HP.",
 "ringside gate with a steel inlay",
 F::Gate,T::Steel,5,2322.f,469.f,5.2f,14.f,0.4019f,
 E(B::Impact,S::Last,A::Orbit,0.21f), // Main
 E(B::Impact,S::Last,A::Fork,0.15f), // Line rhythm
 E(B::Impact,S::Origin,A::Lance,0.3f), // Bout tonic
 E(B::Impact,S::Origin,A::Shock,1.9f), // Rope rhythm
 E(B::Impact,S::Aim,A::Burst,0.26f), // Title roar
 E(B::Impact,S::Origin,A::Burn,2.2f), // Ringside mind
 E(B::Impact,S::Aim,A::Return,0.34f)), // Line blast

// Executioner / Great blade
Power("Headsman blade",
 "Headsman blade makes four cuts as you turn. First hit sets a 9% shield floor.",
 "headsman blade with a gravity inlay",
 F::Blade,T::Gravity,4,525.f,303.f,2.9f,13.f,0.53634f,
 E(B::End,S::Last,A::Pull,1.6f), // Main
 E(B::Half,S::Aim,A::Stun,0.6f), // Headsman plate
 E(B::Half,S::Caster,A::Duet,1.9f), // Blade bell
 E(B::Open,S::Caster,A::Cape,2.9f), // Verdict spark
 E(B::Half,S::Caster,A::Nova,2.1f), // Great helm
 E(B::End,S::Caster,A::Ammo,18.f), // Last remedy
 E(B::End,S::Caster,A::Bond,1.9f)), // Headsman net

// Executioner / Gallows
Power("Gallows tether",
 "Gallows tether links a target to a neighbor. First hit sets a 9% shield floor.",
 "gallows tether with a shadow inlay",
 F::Tether,T::Shadow,5,2358.f,465.f,5.6f,17.f,0.39352f,
 E(B::Open,S::Nearby,A::Stun,0.6f), // Main
 E(B::Impact,S::Last,A::Fork,0.17f), // Last flurry
 E(B::Half,S::Caster,A::Pet,1.9f), // Night dust
 E(B::End,S::Caster,A::Hero,2.1f), // Gallows rhythm
 E(B::Half,S::Caster,A::Ammo,15.f), // Verdict aid
 E(B::Impact,S::Origin,A::Orbit,0.2f), // Dark daze
 E(B::Open,S::Caster,A::Duet,2.2f)), // Last rune

// Executioner / Sentence
Power("Verdict hammer",
 "Verdict hammer drops four blasts on a marked area. First hit sets a 9% shield floor.",
 "verdict bombard with a steel inlay",
 F::Bombard,T::Steel,4,2882.f,397.f,4.3f,15.f,0.49587f,
 E(B::Impact,S::Nearby,A::Lance,0.42f), // Main
 E(B::Open,S::Caster,A::Evade,1.1f), // Last aim
 E(B::Open,S::Caster,A::HealCD,1.9f), // Iron mail
 E(B::Impact,S::Nearby,A::Burst,0.26f), // Sentence engine
 E(B::Half,S::Caster,A::Mana,13.f), // Verdict wave
 E(B::End,S::Caster,A::Spell,1.6f), // Verdict flash
 E(B::Open,S::Caster,A::Pet,1.9f)), // Last wave

// Whipmaster / Crack whip
Power("Rawhide strike",
 "Rawhide strike makes four cuts as you turn. First hit heals 4% HP.",
 "rawhide blade with a volt inlay",
 F::Blade,T::Volt,4,509.f,309.f,2.9f,14.f,0.58786f,
 E(B::Open,S::Right,A::Shock,2.f), // Main
 E(B::Half,S::Origin,A::Stun,0.6f), // Rawhide sprint
 E(B::Half,S::Caster,A::Pet,1.8f), // Whip path
 E(B::Open,S::Caster,A::Ammo,17.f), // Whip dance
 E(B::End,S::Caster,A::HealCD,2.3f), // Crack belt
 E(B::Open,S::Nearby,A::Orbit,0.18f), // Reel thunder
 E(B::Half,S::Caster,A::Mana,13.f)), // Rawhide wire

// Whipmaster / Long lash
Power("Lariat tangle",
 "Lariat tangle links a target to a neighbor. First hit cuts evade wait by 0.6s.",
 "lariat tether with a gravity inlay",
 F::Tether,T::Gravity,5,2454.f,501.f,5.6f,15.f,0.38905f,
 E(B::Half,S::Left,A::Pull,1.9f), // Main
 E(B::Impact,S::Origin,A::Fork,0.16f), // Long fire
 E(B::Half,S::Caster,A::Bond,2.f), // Reel net
 E(B::End,S::Caster,A::Cape,2.3f), // Lariat reserve
 E(B::Half,S::Caster,A::Nova,2.2f), // Lash heel
 E(B::Half,S::Caster,A::Hero,1.9f), // Reel hook
 E(B::Impact,S::Origin,A::Stun,0.7f)), // Long ritual

// Whipmaster / Return knot
Power("Slipknot pull",
 "Slipknot pull leaves a point you can return to. First hit cuts cape wait by 1.5s.",
 "slipknot recall with a gravity inlay",
 F::Recall,T::Gravity,4,2168.f,450.f,5.3f,16.f,0.44891f,
 E(B::Open,S::Aim,A::Pull,1.8f), // Main
 E(B::End,S::Nearby,A::Lance,0.33f), // Knot caliber
 E(B::Open,S::Caster,A::Pet,1.9f), // Knot snare
 E(B::Impact,S::Aim,A::Burst,0.25f), // Return core
 E(B::Half,S::Caster,A::Duet,1.8f), // Reel cape
 E(B::Impact,S::Aim,A::Return,0.27f), // Slipknot grasp
 E(B::End,S::Caster,A::Ammo,22.f)), // Knot cape

// Pikewarden / Pike wall
Power("Bramble palisade",
 "Bramble palisade sweeps a line of piercing beams. First hit sets a 9% shield floor.",
 "bramble gate with a growth inlay",
 F::Gate,T::Growth,5,2346.f,481.f,5.2f,14.f,0.416f,
 E(B::Impact,S::Last,A::Repel,2.1f), // Main
 E(B::Impact,S::Aim,A::Freeze,1.9f), // Bramble eye
 E(B::Impact,S::Nearby,A::Burn,2.4f), // Wall helm
 E(B::Impact,S::Origin,A::Stun,0.6f), // Wall reign
 E(B::Impact,S::Last,A::Shock,1.9f), // Pike sap
 E(B::Open,S::Aim,A::Fork,0.18f), // Wall route
 E(B::Impact,S::Last,A::Burst,0.29f)), // Bramble relief

// Pikewarden / Braced haft
Power("Halberd counter",
 "Halberd counter turns three hits into counters. First hit cuts cape wait by 1.5s.",
 "halberd retaliate with a steel inlay",
 F::Retaliate,T::Steel,3,2240.f,336.f,4.5f,17.f,0.63325f,
 E(B::Impact,S::Caster,A::Evade,1.4f), // Main
 E(B::End,S::Origin,A::Orbit,0.19f), // Braced fist
 E(B::Impact,S::Aim,A::Repel,1.8f), // Wall wave
 E(B::Impact,S::Origin,A::Burst,0.3f), // Halberd core
 E(B::Impact,S::Origin,A::Lance,0.33f), // Haft bloom
 E(B::Open,S::Caster,A::Duet,2.f), // Halberd wave
 E(B::Half,S::Caster,A::Hero,2.6f)), // Braced blast

// Pikewarden / Field stakes
Power("Stake garden",
 "Stake garden holds a group with four pulses. First hit sets a 9% shield floor.",
 "stake trap with a growth inlay",
 F::Trap,T::Growth,4,2308.f,412.f,5.7f,17.f,0.45722f,
 E(B::End,S::Aim,A::Fork,0.18f), // Main
 E(B::Open,S::Origin,A::Lance,0.3f), // Stakes shot
 E(B::Impact,S::Nearby,A::Repel,1.8f), // Stake wake
 E(B::Open,S::Caster,A::Spell,1.6f), // Field call
 E(B::Half,S::Caster,A::Heal,6.f), // Wall shield
 E(B::End,S::Caster,A::Evade,1.f), // Stake kick
 E(B::Half,S::Caster,A::Nova,2.5f)), // Stakes sap

// Hammerhand / Hammerhead
Power("Maul downpour",
 "Maul downpour drops four blasts on a marked area. First hit cuts path waits by 0.6s.",
 "maul bombard with a water inlay",
 F::Bombard,T::Water,4,2858.f,403.f,4.3f,14.f,0.47487f,
 E(B::Half,S::Caster,A::Return,0.33f), // Main
 E(B::Impact,S::Nearby,A::Fork,0.16f), // Maul cadence
 E(B::End,S::Caster,A::Mana,14.f), // Iron flood
 E(B::Open,S::Caster,A::Heal,6.f), // Brine reserve
 E(B::Open,S::Caster,A::Duet,2.1f), // Hammerhead art
 E(B::Half,S::Caster,A::Cape,2.4f), // Tide flare
 E(B::Impact,S::Last,A::Burst,0.32f)), // Maul blast

// Hammerhand / Shaking ground
Power("Tremor splitter",
 "Tremor splitter breaks ground in widening circles. First hit restores 6 mana.",
 "tremor shatter with a water inlay",
 F::Shatter,T::Water,4,2460.f,523.f,4.7f,16.f,0.47347f,
 E(B::Impact,S::Nearby,A::Return,0.32f), // Main
 E(B::End,S::Caster,A::Evade,1.1f), // Shaking gait
 E(B::Half,S::Caster,A::Nova,1.9f), // Iron nova
 E(B::Half,S::Caster,A::Hero,1.9f), // Tremor clock
 E(B::Half,S::Caster,A::Pet,1.9f), // Ground oath
 E(B::Impact,S::Aim,A::Lance,0.35f), // Tide mist
 E(B::Open,S::Caster,A::Cape,3.2f)), // Shaking shower

// Hammerhand / Block and turn
Power("Mallet return",
 "Mallet return turns three hits into counters. First hit cuts pet wait by 1.1s.",
 "mallet retaliate with a water inlay",
 F::Retaliate,T::Water,3,2336.f,360.f,4.5f,16.f,0.58501f,
 E(B::Half,S::Nearby,A::Fork,0.17f), // Main
 E(B::Impact,S::Origin,A::Orbit,0.21f), // Turn fist
 E(B::Impact,S::Aim,A::Return,0.3f), // Iron splash
 E(B::Half,S::Origin,A::Burst,0.27f), // Block charge
 E(B::End,S::Origin,A::Repel,2.f), // Turn shove
 E(B::End,S::Caster,A::Nova,1.8f), // Mallet flash
 E(B::End,S::Caster,A::Cape,2.8f)), // Block wall

// Bladesinger / Harmonic edge
Power("Tuning blades",
 "Tuning blades picks targets as you move. First hit restores 6 mana.",
 "tuning orbit with a light inlay",
 F::Orbit,T::Light,6,2352.f,276.f,5.9f,14.f,0.34737f,
 E(B::Open,S::Origin,A::Stun,0.7f), // Main
 E(B::Half,S::Caster,A::Mana,14.f), // Tuning flight
 E(B::Impact,S::Caster,A::HealCD,2.3f), // Edge bell
 E(B::End,S::Caster,A::Bond,2.f), // Steel clock
 E(B::Open,S::Caster,A::Ammo,19.f), // Harmonic chalice
 E(B::End,S::Origin,A::Orbit,0.18f), // Singing daze
 E(B::End,S::Caster,A::Hero,2.8f)), // Tuning shell

// Bladesinger / Two step
Power("Ballroom lunge",
 "Ballroom lunge makes four cuts as you turn. First hit restores 6 mana.",
 "ballroom blade with a light inlay",
 F::Blade,T::Light,4,557.f,309.f,2.9f,12.f,0.55676f,
 E(B::Impact,S::Caster,A::Stun,0.7f), // Main
 E(B::End,S::Caster,A::Mana,13.f), // Two guard
 E(B::Half,S::Caster,A::Cape,2.7f), // Singing mirror
 E(B::Impact,S::Last,A::Burst,0.26f), // Ballroom spirit
 E(B::Impact,S::Nearby,A::Lance,0.36f), // Step font
 E(B::Impact,S::Nearby,A::Freeze,2.4f), // Steel leap
 E(B::Impact,S::Last,A::Fork,0.19f)), // Two tonic

// Bladesinger / Fanfare
Power("Crescendo blast",
 "Crescendo blast sends seven blasts spiraling out. First hit restores 6 mana.",
 "crescendo spiral with a light inlay",
 F::Spiral,T::Light,7,2604.f,509.f,5.4f,17.f,0.31213f,
 E(B::Open,S::Origin,A::Repel,2.4f), // Main
 E(B::End,S::Aim,A::Fork,0.17f), // Singing fire
 E(B::End,S::Caster,A::Guard,14.f), // Solar veil
 E(B::End,S::Caster,A::Heal,6.f), // Fanfare span
 E(B::Impact,S::Caster,A::Cape,2.7f), // Steel rampart
 E(B::End,S::Caster,A::HealCD,2.1f), // Crescendo halo
 E(B::Half,S::Caster,A::Pet,1.8f)), // Singing chant

// Nightblade / Shade knife
Power("Phantom knives",
 "Phantom knives sweeps your aim with seven shots. First hit returns 6% ammo.",
 "phantom volley with a shadow inlay",
 F::Volley,T::Shadow,7,3364.f,276.f,2.9f,13.f,0.33047f,
 E(B::Impact,S::Pet,A::Stun,0.6f), // Main
 E(B::Impact,S::Aim,A::Repel,1.9f), // Phantom gauge
 E(B::Half,S::Caster,A::Pet,1.9f), // Knife voice
 E(B::End,S::Aim,A::Burst,0.25f), // Call drive
 E(B::Impact,S::Aim,A::Burn,2.3f), // Shade dusk
 E(B::End,S::Origin,A::Fork,0.18f), // Curtain voice
 E(B::Impact,S::Origin,A::Freeze,3.f)), // Phantom haze

// Nightblade / Silencer
Power("Muffled ambush",
 "Muffled ambush holds a group with four pulses. First hit cuts pet wait by 1.1s.",
 "muffled trap with a shadow inlay",
 F::Trap,T::Shadow,4,2236.f,412.f,5.7f,15.f,0.42292f,
 E(B::End,S::Left,A::Stun,0.6f), // Main
 E(B::Impact,S::Caster,A::HealCD,2.f), // Silencer shell
 E(B::Open,S::Caster,A::Pet,1.9f), // Call bell
 E(B::Open,S::Caster,A::Duet,2.1f), // Muffled spark
 E(B::End,S::Caster,A::Bond,1.9f), // Curtain dusk
 E(B::Half,S::Origin,A::Orbit,0.2f), // Night cry
 E(B::Open,S::Caster,A::Cape,3.4f)), // Silencer dusk

// Nightblade / Night wings
Power("Raven pursuit",
 "Raven pursuit calls a companion to hunt the pack. First hit cuts pet wait by 1.1s.",
 "raven summon with a shadow inlay",
 F::Summon,T::Shadow,6,2670.f,372.f,6.7f,17.f,0.33218f,
 E(B::Half,S::Pet,A::Stun,0.7f), // Main
 E(B::Half,S::Aim,A::Lance,0.31f), // Wing slug
 E(B::End,S::Caster,A::HealCD,2.1f), // Call signal
 E(B::Half,S::Caster,A::Cape,2.4f), // Night span
 E(B::Impact,S::Last,A::Burn,1.9f), // Curtain shade
 E(B::Impact,S::Last,A::Return,0.29f), // Raven collar
 E(B::Open,S::Caster,A::Nova,2.4f)), // Wing eclipse

// Tactician / Cross lanes
Power("Flanking fire",
 "Flanking fire sets a gun near your aim. First hit cuts pet wait by 1.1s.",
 "flanking turret with a steel inlay",
 F::Turret,T::Steel,8,2568.f,366.f,6.9f,18.f,0.26187f,
 E(B::Half,S::Nearby,A::Lance,0.41f), // Main
 E(B::Impact,S::Aim,A::Fork,0.16f), // Flanking volley
 E(B::Half,S::Caster,A::Pet,1.7f), // Lanes pack
 E(B::End,S::Aim,A::Burst,0.23f), // Move force
 E(B::End,S::Caster,A::Heal,6.f), // Cross remedy
 E(B::Open,S::Caster,A::Guard,14.f), // Pincer wing
 E(B::Impact,S::Caster,A::Cape,3.5f)), // Flanking pulse

// Tactician / Sandbags
Power("Defender screen",
 "Defender screen protects a circle around you. First hit cuts pet wait by 1.1s.",
 "defender ward with a steel inlay",
 F::Ward,T::Steel,4,1234.f,482.f,5.3f,16.f,0.37946f,
 E(B::End,S::Origin,A::Lance,0.33f), // Main
 E(B::Impact,S::Nearby,A::Return,0.27f), // Sandbags gauge
 E(B::Open,S::Caster,A::Cape,2.9f), // Move hunt
 E(B::Impact,S::Aim,A::Freeze,2.2f), // Defender march
 E(B::Half,S::Last,A::Burst,0.28f), // Pincer pulse
 E(B::Impact,S::Last,A::Orbit,0.17f), // Iron pack
 E(B::Impact,S::Nearby,A::Repel,2.2f)), // Sandbags gale

// Tactician / Signal flag
Power("Standard volley",
 "Standard volley sweeps a line of piercing beams. First hit cuts pet wait by 1.1s.",
 "standard gate with a light inlay",
 F::Gate,T::Light,5,2538.f,481.f,5.2f,15.f,0.41653f,
 E(B::Open,S::Caster,A::Mana,14.f), // Main
 E(B::Impact,S::Last,A::Freeze,2.2f), // Flag rush
 E(B::Impact,S::Aim,A::Stun,0.6f), // Move call
 E(B::Impact,S::Aim,A::Pull,1.5f), // Signal cycle
 E(B::Impact,S::Aim,A::Lance,0.37f), // Pincer halo
 E(B::Impact,S::Nearby,A::Shock,1.5f), // Standard hunt
 E(B::Impact,S::Nearby,A::Burst,0.3f)), // Flag shield

// Valkyrie / Flight line
Power("Wingtip volley",
 "Wingtip volley sweeps your aim with seven shots. First hit cuts cape wait by 1.5s.",
 "wingtip volley with a volt inlay",
 F::Volley,T::Volt,7,3316.f,258.f,2.9f,11.f,0.33302f,
 E(B::Impact,S::Origin,A::Shock,1.7f), // Main
 E(B::End,S::Nearby,A::Lance,0.36f), // Wingtip slug
 E(B::Impact,S::Origin,A::Pull,1.4f), // Line wing
 E(B::Impact,S::Nearby,A::Return,0.3f), // Charge reign
 E(B::Impact,S::Origin,A::Burn,2.2f), // Flight volt
 E(B::Half,S::Last,A::Fork,0.17f), // Winged fold
 E(B::Impact,S::Aim,A::Stun,0.7f)), // Wingtip bolt

// Valkyrie / Bright shield
Power("Aegis mantle",
 "Aegis mantle protects a circle around you. First hit cuts cape wait by 1.5s.",
 "aegis ward with a light inlay",
 F::Ward,T::Light,4,1498.f,488.f,5.3f,17.f,0.40375f,
 E(B::Impact,S::Origin,A::Repel,2.f), // Main
 E(B::Impact,S::Origin,A::Lance,0.31f), // Bright eye
 E(B::Impact,S::Aim,A::Burn,1.9f), // Winged hem
 E(B::End,S::Origin,A::Burst,0.27f), // Aegis might
 E(B::Impact,S::Origin,A::Return,0.3f), // Shield halo
 E(B::Impact,S::Last,A::Fork,0.16f), // Charge balm
 E(B::Impact,S::Origin,A::Freeze,2.7f)), // Bright halo

// Valkyrie / Lightning dive
Power("Skyrider leap",
 "Skyrider leap cuts a path through a crowd. First hit cuts cape wait by 1.5s.",
 "skyrider evade with a volt inlay",
 F::Evade,T::Volt,3,606.f,368.f,2.6f,13.f,0.63093f,
 E(B::Impact,S::Nearby,A::Shock,2.f), // Main
 E(B::End,S::Last,A::Orbit,0.17f), // Dive swing
 E(B::Impact,S::Last,A::Repel,1.8f), // Charge cape
 E(B::Impact,S::Aim,A::Freeze,2.5f), // Lightning spring
 E(B::Impact,S::Aim,A::Pull,1.8f), // Winged lever
 E(B::Impact,S::Aim,A::Return,0.3f), // Skyrider bolt
 E(B::Half,S::Last,A::Burn,2.5f)), // Dive thunder

// Harrier / Rapid advance
Power("Runner barrage",
 "Runner barrage sweeps your aim with seven shots. First hit heals 4% HP.",
 "runner volley with a growth inlay",
 F::Volley,T::Growth,7,3388.f,258.f,2.9f,12.f,0.32526f,
 E(B::Impact,S::Nearby,A::Fork,0.18f), // Main
 E(B::Impact,S::Origin,A::Repel,1.9f), // Runner tempo
 E(B::Impact,S::Nearby,A::Shock,1.8f), // Advance spring
 E(B::Half,S::Last,A::Burst,0.29f), // Breach charge
 E(B::Impact,S::Last,A::Orbit,0.19f), // Rapid nectar
 E(B::Open,S::Origin,A::Lance,0.34f), // Rolling feed
 E(B::Impact,S::Last,A::Pull,2.f)), // Runner remedy

// Harrier / Cover hop
Power("Vaulting step",
 "Vaulting step cuts a path through a crowd. First hit heals 4% HP.",
 "vaulting evade with a growth inlay",
 F::Evade,T::Growth,3,558.f,356.f,2.6f,13.f,0.62521f,
 E(B::Impact,S::Nearby,A::Orbit,0.24f), // Main
 E(B::Impact,S::Nearby,A::Pull,1.5f), // Cover edge
 E(B::Impact,S::Nearby,A::Repel,2.2f), // Rolling bolt
 E(B::Impact,S::Origin,A::Shock,1.5f), // Vaulting cycle
 E(B::Impact,S::Last,A::Return,0.27f), // Hop fang
 E(B::Impact,S::Origin,A::Burn,2.2f), // Breach hem
 E(B::End,S::Nearby,A::Stun,0.8f)), // Cover sap

// Harrier / Hook shot
Power("Barbed tether",
 "Barbed tether links a target to a neighbor. First hit restores 6 mana.",
 "barbed tether with a steel inlay",
 F::Tether,T::Steel,5,2550.f,465.f,5.6f,17.f,0.37062f,
 E(B::Open,S::Pet,A::Lance,0.36f), // Main
 E(B::Half,S::Caster,A::Cape,2.9f), // Shot flight
 E(B::Impact,S::Origin,A::Freeze,2.2f), // Breach lever
 E(B::End,S::Caster,A::Bond,1.6f), // Hook watch
 E(B::Impact,S::Last,A::Burst,0.25f), // Rolling spark
 E(B::Impact,S::Aim,A::Stun,0.6f), // Barbed blast
 E(B::Impact,S::Last,A::Repel,2.3f)), // Shot wave

// Warden / Gate watch
Power("Sentinel post",
 "Sentinel post sets a gun near your aim. First hit cuts path waits by 0.6s.",
 "sentinel turret with a light inlay",
 F::Turret,T::Light,8,2712.f,360.f,6.9f,16.f,0.28685f,
 E(B::Open,S::Caster,A::Nova,2.2f), // Main
 E(B::End,S::Caster,A::Bond,2.f), // Sentinel hide
 E(B::Open,S::Caster,A::Cape,2.7f), // Watch shield
 E(B::Impact,S::Aim,A::Burst,0.25f), // Barrier core
 E(B::End,S::Caster,A::Duet,1.9f), // Gate blast
 E(B::Impact,S::Last,A::Repel,1.9f), // Force gale
 E(B::Open,S::Caster,A::Evade,1.4f)), // Sentinel flare

// Warden / Shield drill
Power("Watchtower ward",
 "Watchtower ward protects a circle around you. First hit heals 4% HP.",
 "watchtower ward with a light inlay",
 F::Ward,T::Light,4,1498.f,482.f,5.3f,16.f,0.38346f,
 E(B::Impact,S::Origin,A::Orbit,0.21f), // Main
 E(B::Impact,S::Last,A::Freeze,2.4f), // Shield trail
 E(B::Impact,S::Aim,A::Return,0.31f), // Force dome
 E(B::Impact,S::Aim,A::Stun,0.6f), // Watchtower pulse
 E(B::Impact,S::Nearby,A::Shock,1.9f), // Drill cover
 E(B::Impact,S::Nearby,A::Lance,0.36f), // Barrier bloom
 E(B::Impact,S::Nearby,A::Burn,2.3f)), // Shield tonic

// Warden / Response
Power("Deflection ring",
 "Deflection ring turns three hits into counters. First hit sets a 9% shield floor.",
 "deflection retaliate with a light inlay",
 F::Retaliate,T::Light,3,2384.f,390.f,4.5f,15.f,0.63649f,
 E(B::Half,S::Nearby,A::Orbit,0.2f), // Main
 E(B::Half,S::Caster,A::HealCD,1.9f), // Force step
 E(B::Impact,S::Aim,A::Freeze,2.5f), // Solar mirror
 E(B::End,S::Caster,A::Pet,1.8f), // Response reserve
 E(B::Half,S::Caster,A::Duet,1.7f), // Barrier tonic
 E(B::Impact,S::Last,A::Fork,0.17f), // Deflection blast
 E(B::Half,S::Caster,A::Nova,2.5f)), // Force wall

// Falconer / High flight
Power("Peregrine rush",
 "Peregrine rush calls a companion to hunt the pack. First hit cuts Bond Art wait by 1.2s.",
 "peregrine summon with a steel inlay",
 F::Summon,T::Steel,6,2622.f,420.f,6.7f,17.f,0.34922f,
 E(B::Open,S::Caster,A::Bond,2.f), // Main
 E(B::Half,S::Origin,A::Lance,0.37f), // Peregrine caliber
 E(B::Half,S::Nearby,A::Burst,0.24f), // Flight roar
 E(B::End,S::Caster,A::Cape,2.8f), // Return reserve
 E(B::End,S::Caster,A::Nova,2.2f), // High collar
 E(B::Impact,S::Nearby,A::Stun,0.6f), // Hunter verse
 E(B::Impact,S::Origin,A::Shock,1.8f)), // Peregrine pact

// Falconer / Hood and jess
Power("Jess restraint",
 "Jess restraint links a target to a neighbor. First hit cuts pet wait by 1.1s.",
 "jess tether with a light inlay",
 F::Tether,T::Light,5,2550.f,471.f,5.6f,17.f,0.37208f,
 E(B::Impact,S::Nearby,A::Burst,0.31f), // Main
 E(B::End,S::Origin,A::Fork,0.18f), // Hood rhythm
 E(B::Open,S::Caster,A::Hero,2.3f), // Jess bond
 E(B::Open,S::Caster,A::Cape,2.9f), // Jess clock
 E(B::Impact,S::Nearby,A::Repel,1.8f), // Hood den
 E(B::Impact,S::Origin,A::Burn,2.2f), // Hunter friend
 E(B::Impact,S::Origin,A::Return,0.33f)), // Hood halo

// Falconer / Aerial turn
Power("Pinion recall",
 "Pinion recall leaves a point you can return to. First hit cuts pet wait by 1.1s.",
 "pinion recall with a steel inlay",
 F::Recall,T::Steel,4,2096.f,396.f,5.3f,15.f,0.46715f,
 E(B::End,S::Caster,A::Duet,2.3f), // Main
 E(B::Half,S::Last,A::Orbit,0.21f), // Turn point
 E(B::End,S::Caster,A::Pet,1.7f), // Return pack
 E(B::Impact,S::Last,A::Burst,0.26f), // Aerial engine
 E(B::Open,S::Origin,A::Lance,0.35f), // Hunter roar
 E(B::Impact,S::Last,A::Stun,0.6f), // Pinion oath
 E(B::Impact,S::Aim,A::Repel,2.4f)), // Turn burst

// Kennelmaster / First scent
Power("Tracker hounds",
 "Tracker hounds calls a companion to hunt the pack. First hit cuts Bond Art wait by 1.2s.",
 "tracker summon with a growth inlay",
 F::Summon,T::Growth,6,2766.f,390.f,6.7f,18.f,0.36818f,
 E(B::Half,S::Caster,A::Duet,2.f), // Main
 E(B::Impact,S::Nearby,A::Fork,0.16f), // Tracker rhythm
 E(B::Open,S::Caster,A::Cape,2.8f), // Scent heart
 E(B::Half,S::Caster,A::Mana,13.f), // Sprint season
 E(B::Impact,S::Aim,A::Freeze,1.9f), // First relief
 E(B::Impact,S::Aim,A::Stun,0.5f), // Pack bell
 E(B::Impact,S::Last,A::Pull,1.7f)), // Tracker heart

// Kennelmaster / Bite and hold
Power("Canine clutch",
 "Canine clutch holds a group with four pulses. First hit cuts Bond Art wait by 1.2s.",
 "canine trap with a growth inlay",
 F::Trap,T::Growth,4,2140.f,382.f,5.7f,15.f,0.44987f,
 E(B::Impact,S::Caster,A::Duet,2.1f), // Main
 E(B::End,S::Caster,A::Heal,5.f), // Bite padding
 E(B::Half,S::Caster,A::Bond,1.9f), // Hold friend
 E(B::Open,S::Caster,A::Nova,2.1f), // Canine sweep
 E(B::End,S::Caster,A::Mana,11.f), // Hold call
 E(B::Impact,S::Aim,A::Orbit,0.2f), // Pack chorus
 E(B::End,S::Caster,A::Hero,2.3f)), // Bite remedy

// Kennelmaster / Running pack
Power("Kennel charge",
 "Kennel charge cuts a path through a crowd. First hit cuts Bond Art wait by 1.2s.",
 "kennel evade with a growth inlay",
 F::Evade,T::Growth,3,574.f,380.f,2.6f,13.f,0.58091f,
 E(B::Open,S::Aim,A::Repel,2.2f), // Main
 E(B::Half,S::Nearby,A::Lance,0.35f), // Pack rounds
 E(B::Impact,S::Last,A::Stun,0.7f), // Sprint pact
 E(B::Half,S::Origin,A::Burst,0.29f), // Running charge
 E(B::Impact,S::Nearby,A::Return,0.3f), // Pack bloom
 E(B::Impact,S::Nearby,A::Freeze,2.4f), // Kennel signal
 E(B::End,S::Last,A::Burn,2.8f)), // Pack tonic

// Reefcaller / Foam trail
Power("Dolphin escort",
 "Dolphin escort calls a companion to hunt the pack. First hit cuts Bond Art wait by 1.2s.",
 "dolphin summon with a water inlay",
 F::Summon,T::Water,6,2742.f,384.f,6.7f,16.f,0.32451f,
 E(B::End,S::Nearby,A::Return,0.34f), // Main
 E(B::Impact,S::Origin,A::Fork,0.15f), // Dolphin tempo
 E(B::End,S::Caster,A::Duet,1.8f), // Trail reply
 E(B::Impact,S::Origin,A::Freeze,2.f), // Brine spark
 E(B::Impact,S::Origin,A::Orbit,0.19f), // Foam shower
 E(B::Impact,S::Origin,A::Pull,1.6f), // Pair pact
 E(B::Impact,S::Nearby,A::Shock,2.1f)), // Dolphin flood

// Reefcaller / Surf song
Power("Seashell duet",
 "Seashell duet pulses five times where you aim. First hit heals 4% HP.",
 "seashell field with a water inlay",
 F::Field,T::Water,5,2476.f,493.f,5.2f,16.f,0.37449f,
 E(B::Impact,S::Origin,A::Return,0.29f), // Main
 E(B::End,S::Caster,A::Pet,1.8f), // Surf shell
 E(B::Open,S::Caster,A::Duet,1.8f), // Dolphin instinct
 E(B::Impact,S::Nearby,A::Burst,0.29f), // Seashell charge
 E(B::Half,S::Caster,A::Cape,2.8f), // Song mist
 E(B::Impact,S::Last,A::Lance,0.34f), // Pair trust
 E(B::Half,S::Caster,A::Evade,1.4f)), // Surf flood

// Reefcaller / Bubble guard
Power("Pearl shelter",
 "Pearl shelter protects a circle around you. First hit cuts Bond Art wait by 1.2s.",
 "pearl ward with a water inlay",
 F::Ward,T::Water,4,1378.f,518.f,5.3f,16.f,0.39368f,
 E(B::Half,S::Right,A::Return,0.31f), // Main
 E(B::Impact,S::Last,A::Stun,0.7f), // Guard sight
 E(B::Impact,S::Origin,A::Burn,2.4f), // Pair bell
 E(B::Impact,S::Nearby,A::Orbit,0.2f), // Bubble reign
 E(B::Impact,S::Last,A::Pull,1.8f), // Dolphin surge
 E(B::Impact,S::Nearby,A::Freeze,2.1f), // Pearl harmony
 E(B::Impact,S::Aim,A::Repel,2.2f)), // Guard shower

// Nestwarden / Brood guard
Power("Hatchling host",
 "Hatchling host calls a companion to hunt the pack. First hit cuts Bond Art wait by 1.2s.",
 "hatchling summon with a light inlay",
 F::Summon,T::Light,6,2694.f,396.f,6.7f,18.f,0.34551f,
 E(B::Impact,S::Caster,A::HealCD,2.3f), // Main
 E(B::Open,S::Origin,A::Lance,0.34f), // Hatchling shell
 E(B::Impact,S::Origin,A::Repel,1.8f), // Guard chorus
 E(B::Impact,S::Last,A::Stun,0.6f), // Solar watch
 E(B::Impact,S::Last,A::Freeze,2.4f), // Brood bubble
 E(B::Impact,S::Last,A::Fork,0.17f), // Light nest
 E(B::Impact,S::Nearby,A::Orbit,0.22f)), // Hatchling mirror

// Nestwarden / Soft bedding
Power("Downy shelter",
 "Downy shelter protects a circle around you. First hit cuts Bond Art wait by 1.2s.",
 "downy ward with a growth inlay",
 F::Ward,T::Growth,4,1474.f,488.f,5.3f,16.f,0.38546f,
 E(B::Half,S::Caster,A::Bond,2.2f), // Main
 E(B::Impact,S::Last,A::Repel,2.f), // Soft flight
 E(B::Impact,S::Last,A::Return,0.32f), // Brood chant
 E(B::Impact,S::Aim,A::Shock,1.6f), // Downy clock
 E(B::Impact,S::Origin,A::Pull,1.5f), // Bedding tonic
 E(B::Impact,S::Last,A::Burn,2.3f), // Light hunt
 E(B::Half,S::Nearby,A::Fork,0.18f)), // Soft relief

// Nestwarden / Nest alarm
Power("Heron lookout",
 "Heron lookout sets a gun near your aim. First hit cuts Bond Art wait by 1.2s.",
 "heron turret with a light inlay",
 F::Turret,T::Light,8,2664.f,396.f,6.9f,18.f,0.26144f,
 E(B::Impact,S::Caster,A::Nova,2.2f), // Main
 E(B::Open,S::Caster,A::Bond,1.9f), // Alarm padding
 E(B::End,S::Caster,A::Evade,1.2f), // Light song
 E(B::Half,S::Origin,A::Burst,0.28f), // Nest will
 E(B::Open,S::Caster,A::Hero,1.9f), // Brood mirror
 E(B::Impact,S::Aim,A::Orbit,0.17f), // Heron friend
 E(B::Half,S::Caster,A::Cape,3.2f)), // Alarm bubble

// Swarmwright / Apiary
Power("Honeycomb hive",
 "Honeycomb hive sets a gun near your aim. First hit cuts pet wait by 1.1s.",
 "honeycomb turret with a volt inlay",
 F::Turret,T::Volt,8,2544.f,372.f,6.9f,17.f,0.27495f,
 E(B::Open,S::Caster,A::Duet,2.2f), // Main
 E(B::Impact,S::Nearby,A::Shock,1.5f), // Honeycomb line
 E(B::Half,S::Caster,A::Bond,1.7f), // Hive answer
 E(B::Open,S::Nearby,A::Burst,0.28f), // Arc might
 E(B::Open,S::Caster,A::HealCD,2.4f), // Apiary storm
 E(B::Half,S::Caster,A::Evade,1.1f), // Signal hunt
 E(B::Open,S::Caster,A::Mana,15.f)), // Honeycomb flash

// Swarmwright / Swarm mind
Power("Worker escort",
 "Worker escort calls a companion to hunt the pack. First hit cuts pet wait by 1.1s.",
 "worker summon with a volt inlay",
 F::Summon,T::Volt,6,2718.f,426.f,6.7f,17.f,0.36968f,
 E(B::End,S::Origin,A::Shock,1.7f), // Main
 E(B::Impact,S::Last,A::Orbit,0.2f), // Swarm step
 E(B::Impact,S::Nearby,A::Burn,2.4f), // Hive arc
 E(B::Impact,S::Origin,A::Return,0.32f), // Worker season
 E(B::Impact,S::Aim,A::Repel,2.f), // Mind friend
 E(B::Open,S::Nearby,A::Lance,0.33f), // Signal harmony
 E(B::Impact,S::Aim,A::Pull,1.7f)), // Swarm nest

// Swarmwright / Hornet sting
Power("Wasp cyclone",
 "Wasp cyclone sends seven blasts spiraling out. First hit cuts pet wait by 1.1s.",
 "wasp spiral with a volt inlay",
 F::Spiral,T::Volt,7,2580.f,509.f,5.4f,16.f,0.32306f,
 E(B::End,S::Caster,A::Pet,2.f), // Main
 E(B::Half,S::Nearby,A::Fork,0.18f), // Sting surge
 E(B::Impact,S::Last,A::Shock,1.7f), // Signal answer
 E(B::Half,S::Caster,A::Duet,2.1f), // Hornet clock
 E(B::End,S::Caster,A::Bond,2.f), // Hive wing
 E(B::Impact,S::Origin,A::Orbit,0.17f), // Wasp instinct
 E(B::End,S::Caster,A::Evade,1.3f)), // Sting thunder

// Beastbinder / Leashcraft
Power("Moonlit chains",
 "Moonlit chains links a target to a neighbor. First hit cuts Bond Art wait by 1.2s.",
 "moonlit tether with a shadow inlay",
 F::Tether,T::Shadow,5,2526.f,519.f,5.6f,16.f,0.35865f,
 E(B::End,S::Aim,A::Stun,0.8f), // Main
 E(B::Impact,S::Aim,A::Freeze,2.f), // Moonlit aim
 E(B::Impact,S::Origin,A::Repel,1.9f), // Moon veil
 E(B::Open,S::Origin,A::Burst,0.24f), // Night core
 E(B::Impact,S::Aim,A::Return,0.29f), // Leashcraft pair
 E(B::Half,S::Origin,A::Fork,0.15f), // Leash bond
 E(B::Impact,S::Nearby,A::Lance,0.43f)), // Moonlit book

// Beastbinder / Spirit bond
Power("Guardian shade",
 "Guardian shade calls a companion to hunt the pack. First hit cuts Bond Art wait by 1.2s.",
 "guardian summon with a shadow inlay",
 F::Summon,T::Shadow,6,2550.f,390.f,6.7f,16.f,0.33838f,
 E(B::Open,S::Right,A::Stun,0.7f), // Main
 E(B::End,S::Last,A::Lance,0.37f), // Spirit shot
 E(B::Impact,S::Aim,A::Shock,1.9f), // Moon pair
 E(B::Impact,S::Origin,A::Burn,2.3f), // Guardian dance
 E(B::Impact,S::Nearby,A::Freeze,2.3f), // Bond dust
 E(B::Open,S::Nearby,A::Return,0.31f), // Leash dance
 E(B::Open,S::Origin,A::Fork,0.2f)), // Spirit haze

// Beastbinder / Shared shadow
Power("Familiar mirror",
 "Familiar mirror leaves a point you can return to. First hit cuts Bond Art wait by 1.2s.",
 "familiar recall with a shadow inlay",
 F::Recall,T::Shadow,4,2072.f,432.f,5.3f,17.f,0.44736f,
 E(B::Open,S::Pet,A::Stun,0.7f), // Main
 E(B::Open,S::Origin,A::Orbit,0.17f), // Shadow cut
 E(B::Half,S::Caster,A::Nova,2.1f), // Leash oath
 E(B::Impact,S::Last,A::Fork,0.14f), // Shared rhythm
 E(B::Impact,S::Origin,A::Pull,1.4f), // Moon lever
 E(B::Open,S::Caster,A::HealCD,2.4f), // Familiar chorus
 E(B::Impact,S::Nearby,A::Repel,2.5f)), // Shadow dusk

// Sailmaker / Spinnaker
Power("Spinnaker gust",
 "Spinnaker gust cuts a path through a crowd. First hit cuts evade wait by 0.6s.",
 "spinnaker evade with a water inlay",
 F::Evade,T::Water,3,590.f,386.f,2.6f,13.f,0.58499f,
 E(B::Open,S::Right,A::Return,0.34f), // Main
 E(B::End,S::Aim,A::Orbit,0.21f), // Spinnaker thrust
 E(B::Half,S::Nearby,A::Burn,2.2f), // Sail shower
 E(B::Impact,S::Aim,A::Repel,1.8f), // Wave call
 E(B::End,S::Origin,A::Stun,0.5f), // Full hem
 E(B::End,S::Origin,A::Lance,0.34f), // Brine splash
 E(B::End,S::Last,A::Shock,2.f)), // Spinnaker heel

// Sailmaker / Rigging
Power("Rigging lattice",
 "Rigging lattice links a target to a neighbor. First hit cuts cape wait by 1.5s.",
 "rigging tether with a water inlay",
 F::Tether,T::Water,5,2478.f,471.f,5.6f,17.f,0.39258f,
 E(B::Open,S::Nearby,A::Return,0.32f), // Main
 E(B::Impact,S::Last,A::Burn,2.1f), // Full focus
 E(B::Impact,S::Last,A::Stun,0.6f), // Brine mist
 E(B::Impact,S::Origin,A::Lance,0.35f), // Rigging rhythm
 E(B::Impact,S::Nearby,A::Pull,1.7f), // Sail nova
 E(B::End,S::Aim,A::Fork,0.15f), // Wave charm
 E(B::Impact,S::Last,A::Freeze,2.6f)), // Full word

// Sailmaker / Fair winds
Power("Aftwind pulse",
 "Aftwind pulse sends seven blasts spiraling out. First hit cuts cape wait by 1.5s.",
 "aftwind spiral with a water inlay",
 F::Spiral,T::Water,7,2580.f,491.f,5.4f,17.f,0.28936f,
 E(B::Open,S::Pet,A::Return,0.36f), // Main
 E(B::Half,S::Caster,A::Evade,1.f), // Winds step
 E(B::Open,S::Caster,A::Cape,2.3f), // Sail mist
 E(B::Half,S::Origin,A::Burst,0.24f), // Fair charge
 E(B::Open,S::Caster,A::Nova,1.9f), // Full cloak
 E(B::Open,S::Caster,A::Duet,2.f), // Aftwind style
 E(B::Open,S::Caster,A::Heal,8.f)), // Winds spark

// Stormwing / Silver lining
Power("Cloudbank ring",
 "Cloudbank ring picks targets as you move. First hit cuts cape wait by 1.5s.",
 "cloudbank orbit with a volt inlay",
 F::Orbit,T::Volt,6,2232.f,330.f,5.9f,16.f,0.34844f,
 E(B::Open,S::Caster,A::Shock,1.7f), // Main
 E(B::Half,S::Caster,A::Cape,2.5f), // Cloudbank plate
 E(B::Impact,S::Nearby,A::Stun,0.7f), // Lining volt
 E(B::Open,S::Caster,A::Mana,13.f), // Silver span
 E(B::Half,S::Caster,A::Ammo,19.f), // Silver bloom
 E(B::Open,S::Caster,A::Hero,2.f), // Cloak mantle
 E(B::Open,S::Caster,A::Nova,2.5f)), // Cloudbank bloom

// Stormwing / Live hem
Power("Stitched wire",
 "Stitched wire sweeps a line of piercing beams. First hit cuts cape wait by 1.5s.",
 "stitched gate with a volt inlay",
 F::Gate,T::Volt,5,2466.f,517.f,5.2f,14.f,0.37674f,
 E(B::Half,S::Aim,A::Shock,2.f), // Main
 E(B::Half,S::Aim,A::Fork,0.16f), // Live fire
 E(B::Impact,S::Origin,A::Pull,1.8f), // Cloak hem
 E(B::Impact,S::Origin,A::Repel,2.f), // Stitched cycle
 E(B::Impact,S::Last,A::Lance,0.37f), // Hem pact
 E(B::Impact,S::Nearby,A::Freeze,1.9f), // Hem skid
 E(B::Impact,S::Aim,A::Burn,2.5f)), // Live spark

// Stormwing / Thunder cape
Power("Wingsail return",
 "Wingsail return leaves a point you can return to. First hit cuts cape wait by 1.5s.",
 "wingsail recall with a volt inlay",
 F::Recall,T::Volt,4,2024.f,456.f,5.3f,16.f,0.44634f,
 E(B::Open,S::Nearby,A::Orbit,0.23f), // Main
 E(B::Impact,S::Last,A::Shock,1.7f), // Cape fang
 E(B::Impact,S::Last,A::Repel,2.f), // Wingsail harmony
 E(B::Impact,S::Nearby,A::Burst,0.27f), // Thunder drive
 E(B::Impact,S::Nearby,A::Burn,2.2f), // Cloak helm
 E(B::End,S::Origin,A::Lance,0.35f), // Wingsail thread
 E(B::Impact,S::Last,A::Pull,1.8f)), // Cape thunder

// Firetail / Sun train
Power("Firetail swoop",
 "Firetail swoop calls a companion to hunt the pack. First hit cuts cape wait by 1.5s.",
 "firetail summon with a fire inlay",
 F::Summon,T::Fire,6,2622.f,372.f,6.7f,17.f,0.36111f,
 E(B::End,S::Origin,A::Burn,2.5f), // Main
 E(B::Impact,S::Last,A::Shock,1.9f), // Firetail step
 E(B::Half,S::Last,A::Burst,0.24f), // Train oath
 E(B::Impact,S::Nearby,A::Pull,1.5f), // Sun dance
 E(B::Impact,S::Aim,A::Return,0.28f), // Sun instinct
 E(B::End,S::Last,A::Fork,0.16f), // Trailing sprint
 E(B::Impact,S::Last,A::Repel,2.1f)), // Firetail blaze

// Firetail / Heat screen
Power("Veiled furnace",
 "Veiled furnace protects a circle around you. First hit cuts cape wait by 1.5s.",
 "veiled ward with a fire inlay",
 F::Ward,T::Fire,4,1426.f,500.f,5.3f,16.f,0.38068f,
 E(B::Half,S::Left,A::Burn,2.2f), // Main
 E(B::Impact,S::Origin,A::Fork,0.16f), // Heat grip
 E(B::Impact,S::Aim,A::Pull,1.8f), // Trailing heel
 E(B::Open,S::Nearby,A::Lance,0.36f), // Veiled breath
 E(B::Open,S::Aim,A::Burst,0.29f), // Screen fire
 E(B::End,S::Origin,A::Shock,1.8f), // Sun hem
 E(B::End,S::Last,A::Repel,2.1f)), // Heat coal

// Firetail / Flame runner
Power("Phoenix stride",
 "Phoenix stride leaves a point you can return to. First hit cuts cape wait by 1.5s.",
 "phoenix recall with a fire inlay",
 F::Recall,T::Fire,4,2240.f,420.f,5.3f,15.f,0.4508f,
 E(B::Open,S::Aim,A::Burn,2.3f), // Main
 E(B::End,S::Last,A::Lance,0.31f), // Runner bore
 E(B::Impact,S::Aim,A::Freeze,2.4f), // Sun fold
 E(B::Open,S::Nearby,A::Burst,0.29f), // Flame spirit
 E(B::Impact,S::Aim,A::Shock,1.9f), // Trailing ash
 E(B::Half,S::Aim,A::Orbit,0.21f), // Phoenix vault
 E(B::Impact,S::Last,A::Return,0.3f)), // Runner ember

// Veilkeeper / Cloak fold
Power("Velour passage",
 "Velour passage leaves a point you can return to. First hit sets a 9% shield floor.",
 "velour recall with a shadow inlay",
 F::Recall,T::Shadow,4,2264.f,420.f,5.3f,17.f,0.44356f,
 E(B::End,S::Caster,A::Stun,0.6f), // Main
 E(B::Open,S::Nearby,A::Lance,0.35f), // Velour carbine
 E(B::Impact,S::Origin,A::Shock,1.5f), // Fold daze
 E(B::End,S::Last,A::Burst,0.3f), // Veil drive
 E(B::Impact,S::Last,A::Burn,1.9f), // Cloak sash
 E(B::Impact,S::Nearby,A::Pull,1.5f), // Vanishing shade
 E(B::Impact,S::Nearby,A::Return,0.33f)), // Velour pace

// Veilkeeper / Inner veil
Power("Satin eclipse",
 "Satin eclipse picks targets as you move. First hit cuts cape wait by 1.5s.",
 "satin orbit with a shadow inlay",
 F::Orbit,T::Shadow,6,2400.f,324.f,5.9f,14.f,0.34099f,
 E(B::Impact,S::Left,A::Stun,0.7f), // Main
 E(B::End,S::Caster,A::Cape,2.4f), // Inner guard
 E(B::End,S::Caster,A::Duet,1.7f), // Vanishing strike
 E(B::Open,S::Caster,A::Bond,1.6f), // Satin watch
 E(B::Half,S::Caster,A::Pet,1.9f), // Veil dust
 E(B::Impact,S::Nearby,A::Orbit,0.21f), // Night cloak
 E(B::Open,S::Caster,A::HealCD,2.2f)), // Inner shade

// Veilkeeper / Blind side
Power("Masking mist",
 "Masking mist pulses five times where you aim. First hit cuts cape wait by 1.5s.",
 "masking field with a shadow inlay",
 F::Field,T::Shadow,5,2500.f,469.f,5.2f,15.f,0.37801f,
 E(B::End,S::Nearby,A::Stun,0.8f), // Main
 E(B::Half,S::Caster,A::Ammo,17.f), // Side grip
 E(B::Open,S::Caster,A::Cape,2.9f), // Veil daze
 E(B::Open,S::Caster,A::Nova,2.f), // Blind clock
 E(B::Open,S::Caster,A::Hero,1.9f), // Vanishing fold
 E(B::Impact,S::Origin,A::Fork,0.15f), // Masking dusk
 E(B::Impact,S::Aim,A::Repel,2.2f)), // Side remedy

// Sunweaver / Gilded trim
Power("Golden refuge",
 "Golden refuge protects a circle around you. First hit cuts evade wait by 0.6s.",
 "golden ward with a light inlay",
 F::Ward,T::Light,4,1234.f,506.f,5.3f,18.f,0.38733f,
 E(B::Impact,S::Aim,A::Burst,0.33f), // Main
 E(B::Impact,S::Aim,A::Fork,0.17f), // Golden step
 E(B::Open,S::Origin,A::Burn,2.2f), // Trim fold
 E(B::Impact,S::Nearby,A::Pull,1.5f), // Trim spring
 E(B::Impact,S::Last,A::Shock,1.9f), // Gilded mirror
 E(B::Half,S::Nearby,A::Orbit,0.21f), // Thread bloom
 E(B::Half,S::Aim,A::Stun,0.8f)), // Golden halo

// Sunweaver / Sun stitch
Power("Solar lattice",
 "Solar lattice sweeps a line of piercing beams. First hit cuts cape wait by 1.5s.",
 "solar gate with a light inlay",
 F::Gate,T::Light,5,2394.f,517.f,5.2f,15.f,0.41545f,
 E(B::Impact,S::Origin,A::Burst,0.29f), // Main
 E(B::Open,S::Origin,A::Fork,0.14f), // Sun flurry
 E(B::Impact,S::Aim,A::Shock,1.8f), // Thread hem
 E(B::Impact,S::Nearby,A::Repel,2.f), // Solar drive
 E(B::Impact,S::Last,A::Return,0.27f), // Stitch dome
 E(B::Open,S::Aim,A::Lance,0.31f), // Thread fount
 E(B::End,S::Last,A::Stun,0.7f)), // Sun guard

// Sunweaver / Sunburst
Power("Radiant spindle",
 "Radiant spindle sends seven blasts spiraling out. First hit cuts cape wait by 1.5s.",
 "radiant spiral with a light inlay",
 F::Spiral,T::Light,7,2484.f,479.f,5.4f,17.f,0.32785f,
 E(B::End,S::Caster,A::Cape,3.1f), // Main
 E(B::Open,S::Caster,A::Guard,13.f), // Thread line
 E(B::End,S::Caster,A::Nova,1.8f), // Day mantle
 E(B::Open,S::Caster,A::HealCD,2.3f), // Sunburst season
 E(B::Half,S::Caster,A::Bond,1.6f), // Sunburst wall
 E(B::End,S::Last,A::Orbit,0.21f), // Radiant wing
 E(B::Impact,S::Last,A::Repel,2.5f)), // Thread bubble

// Tailwind / Wind rider
Power("Gliding charge",
 "Gliding charge cuts a path through a crowd. First hit cuts evade wait by 0.6s.",
 "gliding evade with a gravity inlay",
 F::Evade,T::Gravity,3,590.f,338.f,2.6f,14.f,0.57907f,
 E(B::Impact,S::Origin,A::Pull,2.f), // Main
 E(B::Open,S::Origin,A::Lance,0.35f), // Gliding carbine
 E(B::Half,S::Aim,A::Shock,1.8f), // Rider lure
 E(B::End,S::Origin,A::Burst,0.27f), // Lift might
 E(B::Half,S::Aim,A::Stun,0.7f), // Wind bell
 E(B::Open,S::Nearby,A::Fork,0.16f), // Lift bolt
 E(B::Half,S::Aim,A::Return,0.31f)), // Gliding path

// Tailwind / Slipstream
Power("Slipstream coil",
 "Slipstream coil picks targets as you move. First hit cuts cape wait by 1.5s.",
 "slipstream orbit with a gravity inlay",
 F::Orbit,T::Gravity,6,2376.f,336.f,5.9f,15.f,0.34181f,
 E(B::Impact,S::Left,A::Pull,1.7f), // Main
 E(B::Open,S::Caster,A::Cape,2.4f), // Lift plate
 E(B::End,S::Aim,A::Stun,0.5f), // Turn hook
 E(B::End,S::Caster,A::Pet,1.9f), // Slipstream season
 E(B::Impact,S::Last,A::Return,0.28f), // Star mantle
 E(B::Half,S::Aim,A::Fork,0.15f), // Star snare
 E(B::Impact,S::Nearby,A::Repel,2.2f)), // Lift remedy

// Tailwind / Air pocket
Power("Updraft snare",
 "Updraft snare holds a group with four pulses. First hit cuts cape wait by 1.5s.",
 "updraft trap with a gravity inlay",
 F::Trap,T::Gravity,4,2380.f,430.f,5.7f,17.f,0.44726f,
 E(B::End,S::Nearby,A::Pull,1.7f), // Main
 E(B::End,S::Nearby,A::Orbit,0.18f), // Pocket blade
 E(B::End,S::Caster,A::Cape,2.8f), // Pocket lure
 E(B::End,S::Caster,A::HealCD,2.4f), // Air dance
 E(B::Impact,S::Last,A::Stun,0.6f), // Lift sash
 E(B::Impact,S::Aim,A::Return,0.3f), // Updraft loop
 E(B::End,S::Caster,A::Nova,2.3f)), // Pocket shield

// Apothecary / Tincture
Power("Herbal shower",
 "Herbal shower pulses five times where you aim. First hit heals 4% HP.",
 "herbal field with a growth inlay",
 F::Field,T::Growth,5,2428.f,499.f,5.2f,17.f,0.36081f,
 E(B::End,S::Nearby,A::Fork,0.19f), // Main
 E(B::End,S::Caster,A::Cape,2.7f), // Herbal coat
 E(B::Half,S::Caster,A::Nova,2.2f), // Healing tonic
 E(B::Impact,S::Nearby,A::Stun,0.6f), // Leaf season
 E(B::Impact,S::Origin,A::Pull,1.6f), // Tincture wall
 E(B::Open,S::Caster,A::HealCD,1.9f), // Mist pulse
 E(B::Impact,S::Origin,A::Shock,2.3f)), // Herbal wall

// Apothecary / Salve
Power("Salve mantle",
 "Salve mantle protects a circle around you. First hit heals 4% HP.",
 "salve ward with a growth inlay",
 F::Ward,T::Growth,4,1306.f,500.f,5.3f,16.f,0.38974f,
 E(B::Impact,S::Aim,A::Orbit,0.2f), // Main
 E(B::Impact,S::Nearby,A::Fork,0.16f), // Healing sprint
 E(B::Half,S::Last,A::Shock,1.6f), // Leaf heart
 E(B::Half,S::Last,A::Stun,0.6f), // Salve sweep
 E(B::Half,S::Nearby,A::Freeze,2.3f), // Mist store
 E(B::Half,S::Nearby,A::Lance,0.34f), // Root bloom
 E(B::End,S::Nearby,A::Repel,2.5f)), // Healing guard

// Apothecary / Thorn tonic
Power("Thorn capsule",
 "Thorn capsule sets four mines across a lane. First hit heals 4% HP.",
 "thorn mines with a growth inlay",
 F::Mines,T::Growth,4,2428.f,418.f,6.1f,16.f,0.51765f,
 E(B::Open,S::Nearby,A::Fork,0.2f), // Main
 E(B::End,S::Caster,A::Heal,6.f), // Healing rush
 E(B::End,S::Caster,A::Hero,2.2f), // Leaf relief
 E(B::End,S::Last,A::Burst,0.23f), // Tonic will
 E(B::Open,S::Caster,A::Cape,2.4f), // Mist helm
 E(B::Impact,S::Origin,A::Orbit,0.17f), // Thorn flare
 E(B::Half,S::Caster,A::Evade,1.3f)), // Healing ray

// Chaplain / First rite
Power("Chapel refuge",
 "Chapel refuge protects a circle around you. First hit cuts Heal wait by 1.3s.",
 "chapel ward with a light inlay",
 F::Ward,T::Light,4,1306.f,488.f,5.3f,16.f,0.40148f,
 E(B::Impact,S::Last,A::Burst,0.27f), // Main
 E(B::Impact,S::Origin,A::Shock,1.7f), // Chapel guard
 E(B::End,S::Last,A::Freeze,1.9f), // Rite helm
 E(B::Half,S::Last,A::Burn,2.2f), // Ground spark
 E(B::End,S::Origin,A::Pull,1.5f), // First heart
 E(B::Open,S::Aim,A::Lance,0.33f), // Sacred cover
 E(B::End,S::Nearby,A::Fork,0.18f)), // Chapel shell

// Chaplain / Radiance
Power("Hallowed beam",
 "Hallowed beam sweeps a line of piercing beams. First hit sets a 9% shield floor.",
 "hallowed gate with a light inlay",
 F::Gate,T::Light,5,2346.f,463.f,5.2f,15.f,0.38941f,
 E(B::Open,S::Aim,A::Orbit,0.2f), // Main
 E(B::Impact,S::Nearby,A::Pull,1.6f), // Radiance pace
 E(B::Impact,S::Nearby,A::Return,0.31f), // Ground fort
 E(B::Impact,S::Aim,A::Repel,1.7f), // Hallowed season
 E(B::End,S::Origin,A::Burst,0.28f), // Sacred blast
 E(B::Half,S::Last,A::Fork,0.14f), // Solar wall
 E(B::Open,S::Nearby,A::Burn,2.2f)), // Radiance veil

// Chaplain / Oath song
Power("Blessing field",
 "Blessing field pulses five times where you aim. First hit sets a 9% shield floor.",
 "blessing field with a light inlay",
 F::Field,T::Light,5,2380.f,481.f,5.2f,16.f,0.36048f,
 E(B::Impact,S::Caster,A::Guard,15.f), // Main
 E(B::End,S::Caster,A::Hero,2.f), // Song focus
 E(B::Impact,S::Nearby,A::Burn,1.9f), // Ground plate
 E(B::End,S::Last,A::Burst,0.28f), // Oath will
 E(B::Impact,S::Nearby,A::Repel,1.8f), // Sacred guard
 E(B::Impact,S::Aim,A::Orbit,0.21f), // Blessing sap
 E(B::Impact,S::Aim,A::Fork,0.18f)), // Song bubble

// Alchemist / Volatile brew
Power("Reagent cloud",
 "Reagent cloud pulses five times where you aim. First hit restores 6 mana.",
 "reagent field with a fire inlay",
 F::Field,T::Fire,5,2380.f,469.f,5.2f,17.f,0.38477f,
 E(B::End,S::Right,A::Burn,2.5f), // Main
 E(B::Impact,S::Nearby,A::Shock,1.8f), // Reagent plate
 E(B::Impact,S::Nearby,A::Pull,1.4f), // Brew blaze
 E(B::Impact,S::Origin,A::Stun,0.5f), // Point span
 E(B::Impact,S::Origin,A::Lance,0.35f), // Volatile chalice
 E(B::Impact,S::Nearby,A::Return,0.29f), // Boiling balm
 E(B::Impact,S::Origin,A::Orbit,0.24f)), // Reagent nectar

// Alchemist / Catalysis
Power("Solvent splash",
 "Solvent splash bounces between targets. First hit restores 6 mana.",
 "solvent ricochet with a water inlay",
 F::Ricochet,T::Water,5,2922.f,690.f,3.6f,13.f,0.46461f,
 E(B::Impact,S::Aim,A::Return,0.33f), // Main
 E(B::Half,S::Last,A::Lance,0.33f), // Catalysis shell
 E(B::Half,S::Caster,A::Duet,1.8f), // Point flood
 E(B::End,S::Caster,A::Pet,1.6f), // Solvent pulse
 E(B::End,S::Caster,A::Bond,1.8f), // Boiling soul
 E(B::Open,S::Caster,A::Evade,1.f), // Brine surge
 E(B::End,S::Caster,A::HealCD,2.5f)), // Catalysis stock

// Alchemist / Flask trap
Power("Retort cluster",
 "Retort cluster sets four mines across a lane. First hit restores 6 mana.",
 "retort mines with a fire inlay",
 F::Mines,T::Fire,4,2380.f,424.f,6.1f,16.f,0.51326f,
 E(B::Open,S::Nearby,A::Burn,2.3f), // Main
 E(B::Impact,S::Aim,A::Fork,0.17f), // Trap rush
 E(B::End,S::Caster,A::Mana,12.f), // Point soul
 E(B::End,S::Aim,A::Burst,0.28f), // Flask might
 E(B::End,S::Caster,A::Duet,1.9f), // Boiling spark
 E(B::Impact,S::Aim,A::Orbit,0.17f), // Retort roar
 E(B::Half,S::Caster,A::HealCD,2.4f)), // Trap blaze

// Oracle / Forecast
Power("Foretold lance",
 "Foretold lance sweeps a line of piercing beams. First hit restores 6 mana.",
 "foretold gate with a light inlay",
 F::Gate,T::Light,5,2442.f,511.f,5.2f,14.f,0.42024f,
 E(B::Half,S::Caster,A::Hero,2.2f), // Main
 E(B::End,S::Last,A::Fork,0.15f), // Foretold volley
 E(B::Impact,S::Nearby,A::Stun,0.6f), // Seeing shout
 E(B::Half,S::Last,A::Burst,0.27f), // Solar charge
 E(B::Impact,S::Last,A::Pull,1.8f), // Forecast wall
 E(B::End,S::Last,A::Freeze,2.1f), // Star fount
 E(B::Open,S::Aim,A::Return,0.33f)), // Foretold veil

// Oracle / Hour hand
Power("Prophet rewind",
 "Prophet rewind leaves a point you can return to. First hit heals 4% HP.",
 "prophet recall with a gravity inlay",
 F::Recall,T::Gravity,4,2072.f,420.f,5.3f,16.f,0.4977f,
 E(B::Open,S::Origin,A::Pull,1.8f), // Main
 E(B::End,S::Aim,A::Orbit,0.17f), // Hour fang
 E(B::Impact,S::Nearby,A::Shock,1.8f), // Seeing anchor
 E(B::Impact,S::Origin,A::Burn,2.f), // Prophet dance
 E(B::Half,S::Nearby,A::Freeze,2.5f), // Hand snow
 E(B::Half,S::Aim,A::Lance,0.3f), // Star flare
 E(B::Impact,S::Origin,A::Stun,0.8f)), // Hour heel

// Oracle / Star chart
Power("Constellation",
 "Constellation drops four blasts on a marked area. First hit cuts path waits by 0.6s.",
 "constellation bombard with a light inlay",
 F::Bombard,T::Light,4,2882.f,391.f,4.3f,15.f,0.4645f,
 E(B::Open,S::Caster,A::Hero,2.1f), // Main
 E(B::End,S::Caster,A::Cape,2.4f), // Chart grip
 E(B::Open,S::Caster,A::Bond,1.8f), // Star signal
 E(B::Open,S::Caster,A::Mana,12.f), // Star march
 E(B::End,S::Caster,A::Pet,1.7f), // Seeing shell
 E(B::Impact,S::Aim,A::Orbit,0.18f), // Constellation ray
 E(B::Impact,S::Last,A::Freeze,2.9f)), // Chart shield

// Runesmith / Steel rune
Power("Etched cutters",
 "Etched cutters makes four cuts as you turn. First hit cuts path waits by 0.6s.",
 "etched blade with a frost inlay",
 F::Blade,T::Frost,4,490.f,357.f,2.9f,14.f,0.5841f,
 E(B::Impact,S::Aim,A::Freeze,2.6f), // Main
 E(B::End,S::Aim,A::Stun,0.6f), // Etched course
 E(B::Impact,S::Origin,A::Shock,1.9f), // Rune sleet
 E(B::Impact,S::Origin,A::Pull,1.6f), // Seal sweep
 E(B::Impact,S::Nearby,A::Burn,1.9f), // Steel pause
 E(B::Half,S::Last,A::Orbit,0.21f), // Twin hail
 E(B::Impact,S::Origin,A::Repel,2.3f)), // Etched salve

// Runesmith / Ice tablet
Power("Tablet shatter",
 "Tablet shatter breaks ground in widening circles. First hit heals 4% HP.",
 "tablet shatter with a frost inlay",
 F::Shatter,T::Frost,4,2652.f,517.f,4.7f,14.f,0.48902f,
 E(B::Open,S::Aim,A::Freeze,2.7f), // Main
 E(B::Impact,S::Nearby,A::Fork,0.16f), // Ice tempo
 E(B::End,S::Caster,A::Duet,1.7f), // Twin stance
 E(B::End,S::Caster,A::Heal,6.f), // Tablet breath
 E(B::Open,S::Caster,A::Pet,1.7f), // Tablet word
 E(B::End,S::Caster,A::Nova,2.f), // Seal cold
 E(B::End,S::Caster,A::HealCD,2.8f)), // Ice snow

// Runesmith / Deep seal
Power("Sigil barrier",
 "Sigil barrier protects a circle around you. First hit cuts path waits by 0.6s.",
 "sigil ward with a frost inlay",
 F::Ward,T::Frost,4,1474.f,482.f,5.3f,16.f,0.36194f,
 E(B::Half,S::Aim,A::Freeze,2.5f), // Main
 E(B::End,S::Origin,A::Orbit,0.21f), // Seal hide
 E(B::End,S::Last,A::Stun,0.6f), // Seal turn
 E(B::Open,S::Origin,A::Burst,0.23f), // Deep engine
 E(B::Open,S::Nearby,A::Return,0.29f), // Twin bloom
 E(B::End,S::Aim,A::Lance,0.34f), // Sigil chill
 E(B::End,S::Origin,A::Repel,2.1f)), // Seal chill

// Dreamcaller / Night bloom
Power("Dreaming pool",
 "Dreaming pool pulses five times where you aim. First hit cuts Heal wait by 1.3s.",
 "dreaming field with a shadow inlay",
 F::Field,T::Shadow,5,2500.f,481.f,5.2f,17.f,0.37079f,
 E(B::Half,S::Last,A::Stun,0.6f), // Main
 E(B::Impact,S::Last,A::Pull,1.8f), // Dreaming pace
 E(B::Impact,S::Aim,A::Burst,0.24f), // Bloom word
 E(B::Impact,S::Last,A::Fork,0.16f), // Night reserve
 E(B::Impact,S::Last,A::Shock,1.7f), // Night balm
 E(B::Impact,S::Nearby,A::Lance,0.3f), // Sleepwalker fog
 E(B::Impact,S::Origin,A::Burn,2.3f)), // Dreaming fog

// Dreamcaller / Sleep dust
Power("Slumber spiral",
 "Slumber spiral sends seven blasts spiraling out. First hit restores 6 mana.",
 "slumber spiral with a shadow inlay",
 F::Spiral,T::Shadow,7,2676.f,485.f,5.4f,17.f,0.3272f,
 E(B::Half,S::Left,A::Stun,0.6f), // Main
 E(B::Open,S::Caster,A::Bond,1.9f), // Sleep gauge
 E(B::Open,S::Caster,A::Pet,1.7f), // Sleepwalker haze
 E(B::Half,S::Nearby,A::Burst,0.24f), // Slumber drive
 E(B::Impact,S::Nearby,A::Freeze,2.4f), // Dust frost
 E(B::Half,S::Aim,A::Fork,0.16f), // Night eclipse
 E(B::Half,S::Caster,A::Guard,14.f)), // Sleep chalice

// Dreamcaller / Night terror
Power("Nightmare trap",
 "Nightmare trap holds a group with four pulses. First hit cuts Heal wait by 1.3s.",
 "nightmare trap with a shadow inlay",
 F::Trap,T::Shadow,4,2188.f,394.f,5.7f,15.f,0.4465f,
 E(B::Open,S::Aim,A::Stun,0.7f), // Main
 E(B::Open,S::Origin,A::Orbit,0.2f), // Terror edge
 E(B::Open,S::Caster,A::HealCD,2.f), // Night dusk
 E(B::Impact,S::Origin,A::Pull,1.6f), // Night call
 E(B::Half,S::Caster,A::Cape,2.3f), // Sleepwalker rune
 E(B::End,S::Nearby,A::Lance,0.32f), // Nightmare mist
 E(B::Open,S::Caster,A::Mana,16.f)), // Terror shield

// Cartographer / Star compass
Power("Compass rewind",
 "Compass rewind leaves a point you can return to. First hit restores 6 mana.",
 "compass recall with a gravity inlay",
 F::Recall,T::Gravity,4,2072.f,438.f,5.3f,17.f,0.44943f,
 E(B::Impact,S::Pet,A::Pull,1.6f), // Main
 E(B::Open,S::Aim,A::Lance,0.32f), // Compass burst
 E(B::Impact,S::Last,A::Freeze,2.5f), // Compass pair
 E(B::Impact,S::Nearby,A::Stun,0.6f), // Star spring
 E(B::Impact,S::Origin,A::Return,0.29f), // Star step
 E(B::Impact,S::Origin,A::Fork,0.14f), // Map net
 E(B::Impact,S::Origin,A::Repel,2.f)), // Compass loop

// Cartographer / Meridian
Power("Meridian gate",
 "Meridian gate sweeps a line of piercing beams. First hit restores 6 mana.",
 "meridian gate with a gravity inlay",
 F::Gate,T::Gravity,5,2442.f,505.f,5.2f,16.f,0.39297f,
 E(B::Open,S::Nearby,A::Pull,1.6f), // Main
 E(B::Open,S::Aim,A::Freeze,2.4f), // Star sight
 E(B::Half,S::Nearby,A::Stun,0.7f), // Star verse
 E(B::Open,S::Nearby,A::Burst,0.24f), // Meridian force
 E(B::End,S::Last,A::Repel,1.9f), // Map kick
 E(B::Open,S::Origin,A::Shock,1.9f), // Orbit line
 E(B::End,S::Aim,A::Fork,0.21f)), // Star lure

// Cartographer / Survey line
Power("Survey tether",
 "Survey tether links a target to a neighbor. First hit cuts path waits by 0.6s.",
 "survey tether with a gravity inlay",
 F::Tether,T::Gravity,5,2574.f,483.f,5.6f,15.f,0.38446f,
 E(B::Half,S::Origin,A::Pull,1.9f), // Main
 E(B::End,S::Nearby,A::Fork,0.16f), // Star rush
 E(B::Impact,S::Origin,A::Shock,1.5f), // Star duet
 E(B::Impact,S::Nearby,A::Freeze,2.3f), // Line watch
 E(B::Impact,S::Last,A::Orbit,0.19f), // Map stock
 E(B::Impact,S::Aim,A::Burn,2.1f), // Survey snare
 E(B::Impact,S::Aim,A::Lance,0.42f)), // Star grasp

// Machinist / Assembly line
Power("Lathe cannon",
 "Lathe cannon sets a gun near your aim. First hit cuts evade wait by 0.6s.",
 "lathe turret with a steel inlay",
 F::Turret,T::Steel,8,2544.f,396.f,6.9f,17.f,0.2651f,
 E(B::Open,S::Caster,A::Lance,0.39f), // Main
 E(B::Open,S::Caster,A::Spell,1.6f), // Lathe plate
 E(B::Half,S::Caster,A::Mana,13.f), // Line nova
 E(B::Impact,S::Nearby,A::Pull,1.6f), // Gun rhythm
 E(B::End,S::Caster,A::HealCD,2.1f), // Assembly move
 E(B::End,S::Caster,A::Cape,2.5f), // Walking bloom
 E(B::End,S::Origin,A::Burst,0.27f)), // Lathe blast

// Machinist / Auto loader
Power("Loader escort",
 "Loader escort calls a companion to hunt the pack. First hit cuts path waits by 0.6s.",
 "loader summon with a steel inlay",
 F::Summon,T::Steel,6,2646.f,390.f,6.7f,17.f,0.34606f,
 E(B::End,S::Left,A::Lance,0.35f), // Main
 E(B::End,S::Last,A::Stun,0.6f), // Auto burst
 E(B::Impact,S::Aim,A::Burn,1.9f), // Walking move
 E(B::Half,S::Nearby,A::Fork,0.18f), // Loader spark
 E(B::Half,S::Last,A::Repel,2.f), // Loader collar
 E(B::End,S::Aim,A::Burst,0.27f), // Gun blast
 E(B::Open,S::Origin,A::Return,0.35f)), // Auto wave

// Machinist / Bearing race
Power("Bearing storm",
 "Bearing storm sends seven blasts spiraling out. First hit cuts path waits by 0.6s.",
 "bearing spiral with a steel inlay",
 F::Spiral,T::Steel,7,2556.f,461.f,5.4f,17.f,0.30262f,
 E(B::Impact,S::Caster,A::Lance,0.36f), // Main
 E(B::Impact,S::Origin,A::Stun,0.7f), // Walking gait
 E(B::Impact,S::Origin,A::Freeze,2.2f), // Iron art
 E(B::End,S::Last,A::Burst,0.25f), // Race spirit
 E(B::Half,S::Caster,A::Nova,2.f), // Gun relief
 E(B::End,S::Origin,A::Orbit,0.2f), // Bearing charm
 E(B::Impact,S::Nearby,A::Repel,2.2f)), // Walking wave

// Bombsmith / Spark bombs
Power("Cluster mines",
 "Cluster mines sets four mines across a lane. First hit sets a 9% shield floor.",
 "cluster mines with a volt inlay",
 F::Mines,T::Volt,4,2380.f,370.f,6.1f,16.f,0.52064f,
 E(B::Open,S::Aim,A::Shock,1.7f), // Main
 E(B::End,S::Origin,A::Fork,0.16f), // Cluster rhythm
 E(B::Half,S::Caster,A::Bond,1.9f), // Bombs star
 E(B::Half,S::Nearby,A::Burst,0.29f), // Arc engine
 E(B::Open,S::Caster,A::Ammo,19.f), // Spark blast
 E(B::Half,S::Caster,A::Hero,2.3f), // Fuse storm
 E(B::Half,S::Caster,A::Duet,2.f)), // Cluster storm

// Bombsmith / Blast shield
Power("Blast reversal",
 "Blast reversal turns three hits into counters. First hit sets a 9% shield floor.",
 "blast retaliate with a volt inlay",
 F::Retaliate,T::Volt,3,2456.f,336.f,4.5f,16.f,0.58694f,
 E(B::Impact,S::Right,A::Shock,2.f), // Main
 E(B::Impact,S::Aim,A::Orbit,0.19f), // Shield edge
 E(B::Open,S::Caster,A::Nova,2.1f), // Fuse spark
 E(B::End,S::Caster,A::Bond,1.6f), // Blast dance
 E(B::End,S::Caster,A::Hero,1.9f), // Cluster flash
 E(B::Impact,S::Nearby,A::Lance,0.33f), // Arc thunder
 E(B::Open,S::Caster,A::Evade,1.5f)), // Shield fort

// Bombsmith / Shaped arc
Power("Fusebox burst",
 "Fusebox burst breaks ground in widening circles. First hit restores 6 mana.",
 "fusebox shatter with a volt inlay",
 F::Shatter,T::Volt,4,2604.f,487.f,4.7f,14.f,0.50871f,
 E(B::Open,S::Caster,A::Spell,1.6f), // Main
 E(B::Impact,S::Nearby,A::Shock,1.8f), // Arc scope
 E(B::Half,S::Caster,A::HealCD,2.3f), // Fuse wire
 E(B::Half,S::Caster,A::Cape,2.8f), // Shaped rhythm
 E(B::Impact,S::Aim,A::Stun,0.7f), // Cluster book
 E(B::Open,S::Caster,A::Bond,2.f), // Fusebox star
 E(B::End,S::Caster,A::Pet,2.2f)), // Arc ritual

// Automaton / Dual relay
Power("Switchboard arc",
 "Switchboard arc sets a gun near your aim. First hit cuts path waits by 0.6s.",
 "switchboard turret with a volt inlay",
 F::Turret,T::Volt,8,2544.f,384.f,6.9f,16.f,0.27239f,
 E(B::Impact,S::Aim,A::Shock,1.8f), // Main
 E(B::End,S::Caster,A::Spell,1.4f), // Switchboard shell
 E(B::Impact,S::Last,A::Pull,1.6f), // Relay latch
 E(B::Impact,S::Origin,A::Freeze,2.f), // Arc clock
 E(B::Half,S::Caster,A::HealCD,2.f), // Dual star
 E(B::Open,S::Aim,A::Fork,0.17f), // Overclock spark
 E(B::Impact,S::Last,A::Stun,0.8f)), // Switchboard storm

// Automaton / Drive core
Power("Flywheel spin",
 "Flywheel spin picks targets as you move. First hit heals 4% HP.",
 "flywheel orbit with a volt inlay",
 F::Orbit,T::Volt,6,2160.f,330.f,5.9f,15.f,0.31857f,
 E(B::Impact,S::Left,A::Shock,2.f), // Main
 E(B::End,S::Nearby,A::Orbit,0.18f), // Drive point
 E(B::Open,S::Aim,A::Stun,0.6f), // Overclock rack
 E(B::Open,S::Aim,A::Burst,0.28f), // Flywheel core
 E(B::Open,S::Caster,A::Pet,1.7f), // Core volt
 E(B::Impact,S::Last,A::Lance,0.33f), // Arc daze
 E(B::End,S::Caster,A::Nova,2.4f)), // Drive bolt

// Automaton / Arc knuckle
Power("Solenoid punch",
 "Solenoid punch makes four cuts as you turn. First hit restores 6 mana.",
 "solenoid blade with a volt inlay",
 F::Blade,T::Volt,4,501.f,309.f,2.9f,14.f,0.52925f,
 E(B::Half,S::Pet,A::Shock,2.2f), // Main
 E(B::End,S::Origin,A::Stun,0.6f), // Knuckle sprint
 E(B::Impact,S::Aim,A::Lance,0.37f), // Arc rack
 E(B::Impact,S::Last,A::Return,0.3f), // Arc rhythm
 E(B::Impact,S::Aim,A::Burn,2.1f), // Overclock flash
 E(B::Impact,S::Nearby,A::Pull,1.8f), // Solenoid stagger
 E(B::Impact,S::Last,A::Repel,2.2f)), // Knuckle flash

// Clockmaker / Counterweight
Power("Pendulum recoil",
 "Pendulum recoil leaves a point you can return to. First hit cuts cape wait by 1.5s.",
 "pendulum recall with a frost inlay",
 F::Recall,T::Frost,4,2288.f,438.f,5.3f,16.f,0.49564f,
 E(B::End,S::Last,A::Freeze,2.5f), // Main
 E(B::Open,S::Aim,A::Orbit,0.18f), // Pendulum step
 E(B::Impact,S::Aim,A::Burn,2.3f), // Rewind instinct
 E(B::Impact,S::Aim,A::Pull,1.4f), // Ice watch
 E(B::Half,S::Aim,A::Stun,0.6f), // Counterweight ice
 E(B::Half,S::Aim,A::Fork,0.16f), // Spring slide
 E(B::End,S::Aim,A::Shock,1.8f)), // Pendulum snow

// Clockmaker / Pocket watch
Power("Watchmaker gear",
 "Watchmaker gear picks targets as you move. First hit heals 4% HP.",
 "watchmaker orbit with a frost inlay",
 F::Orbit,T::Frost,6,2184.f,288.f,5.9f,14.f,0.34389f,
 E(B::Half,S::Nearby,A::Freeze,2.5f), // Main
 E(B::End,S::Last,A::Stun,0.6f), // Pocket shell
 E(B::End,S::Caster,A::HealCD,1.9f), // Rewind signal
 E(B::Half,S::Caster,A::Bond,1.8f), // Watchmaker spark
 E(B::Impact,S::Aim,A::Lance,0.31f), // Watch spark
 E(B::Impact,S::Aim,A::Fork,0.15f), // Spring snow
 E(B::Impact,S::Origin,A::Burn,2.8f)), // Pocket hail

// Clockmaker / Alarm spring
Power("Chiming snare",
 "Chiming snare holds a group with four pulses. First hit returns 6% ammo.",
 "chiming trap with a frost inlay",
 F::Trap,T::Frost,4,2164.f,424.f,5.7f,16.f,0.41731f,
 E(B::End,S::Nearby,A::Freeze,2.8f), // Main
 E(B::Half,S::Nearby,A::Lance,0.3f), // Spring bore
 E(B::End,S::Caster,A::Duet,2.2f), // Ice reply
 E(B::End,S::Nearby,A::Burst,0.28f), // Alarm will
 E(B::Half,S::Caster,A::HealCD,2.1f), // Rewind cold
 E(B::Impact,S::Origin,A::Fork,0.16f), // Chiming echo
 E(B::Open,S::Caster,A::Evade,1.5f)), // Spring sleet

// Shipwright / Shipyard
Power("Shipyard turret",
 "Shipyard turret sets a gun near your aim. First hit cuts Bond Art wait by 1.2s.",
 "shipyard turret with a water inlay",
 F::Turret,T::Water,8,2568.f,354.f,6.9f,16.f,0.25978f,
 E(B::Open,S::Aim,A::Return,0.36f), // Main
 E(B::Impact,S::Origin,A::Stun,0.6f), // Shipyard sights
 E(B::Impact,S::Origin,A::Pull,1.7f), // Port oath
 E(B::Impact,S::Last,A::Freeze,2.f), // Wave season
 E(B::Impact,S::Nearby,A::Orbit,0.2f), // Moving splash
 E(B::Impact,S::Nearby,A::Lance,0.33f), // Brine pair
 E(B::Impact,S::Aim,A::Burn,2.2f)), // Shipyard mist

// Shipwright / Pilot cutter
Power("Cutter escort",
 "Cutter escort calls a companion to hunt the pack. First hit cuts evade wait by 0.6s.",
 "cutter summon with a water inlay",
 F::Summon,T::Water,6,2790.f,396.f,6.7f,16.f,0.33378f,
 E(B::Half,S::Origin,A::Return,0.34f), // Main
 E(B::Half,S::Nearby,A::Lance,0.34f), // Pilot lead
 E(B::Half,S::Aim,A::Burst,0.29f), // Moving trust
 E(B::Open,S::Origin,A::Repel,1.9f), // Cutter core
 E(B::Open,S::Nearby,A::Pull,1.5f), // Cutter shower
 E(B::Half,S::Aim,A::Fork,0.15f), // Port heart
 E(B::Open,S::Origin,A::Orbit,0.25f)), // Pilot surf

// Shipwright / Anchor watch
Power("Anchor rupture",
 "Anchor rupture breaks ground in widening circles. First hit cuts Bond Art wait by 1.2s.",
 "anchor shatter with a water inlay",
 F::Shatter,T::Water,4,2556.f,529.f,4.7f,15.f,0.47802f,
 E(B::Half,S::Nearby,A::Return,0.29f), // Main
 E(B::End,S::Caster,A::Bond,2.f), // Moving rush
 E(B::Impact,S::Nearby,A::Pull,1.5f), // Brine trust
 E(B::Impact,S::Origin,A::Shock,1.8f), // Watch spring
 E(B::End,S::Caster,A::Cape,2.8f), // Port book
 E(B::Impact,S::Aim,A::Orbit,0.22f), // Anchor mist
 E(B::Impact,S::Last,A::Stun,0.7f)), // Moving shower
