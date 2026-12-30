# Kit Bag checks

See [Kit Bag in the operator guide](../Fieldbook.md#kit-bag) for controls and an example.

The gear bag stores stable catalog references to a gun, an armor plate and lining, a melee weapon, the weapon's Prismforge pair and its Gunsmith design. Each profile has eight combinations. Gun stars use the existing Armory flag. Armor stars use one bit per catalog entry. Melee stars are deduplicated during save repair.

Recalling a fit reads current ownership and upgrades. Before committing, it checks the selected entry again, all equipment requirements, the Gunsmith budget and the live combat restrictions. Parts are first fitted to a copy of the Gunsmith data. A failed fit leaves equipped gear and the Gunsmith draft untouched. No saved kit contains a currency counter, an item roll, a mastery rank or a skill allocation.

## Automated checks

- **Flux.Gunsmith.KitBag** covers saving all eight combinations, serializing to memory, restoring upgrades, sharing favorites across menus, refusing unavailable items, repairing invalid slots and unpinning without losing gear.
- **FluxKitBag** runs on the editor's disposable trial profile. It drives the actual controller, keyboard and pointer handlers in a loan range, then compares the original profile bytes with the restored profile. The trial exercises paging through 512 weapons, armor lining selection, all three star categories, a canceled replacement, a rejected switch after armor disappears, a successful recall and health, ammo and timer preservation.

Use the editor harness with `-FluxTrial -FluxKitBag -UseFixedTimeStep -FPS=60`. The completion marker is `KitBag complete PASS`. Add `-FluxShots -RenderOffscreen` for five menu views and a sixth view in the firing lane. The final recall switches the physical sight from iron to reflex on the same Kestrel. The trial checks both mesh counts, disabled collision and shadow, removal of the old sight and the six rounds remaining in the magazine.
