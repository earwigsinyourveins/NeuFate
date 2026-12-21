# Round 13: accurate god mode, autoswitch, grenades, Skull switch/crushers, touch plate

Changed file: `Game/src/fate.c` (only). Built on the NeuFate6 master + round 12.
MinGW build: zero warnings. Every item below was taken from Fate-RE C or from
the original machine code in FATE.EXE, not from observed behavior.

## God mode (F8)
Fate-RE's C has no F8 handler, but the demo's README says "TO TOGGLE GOD-MODE
ON AND OFF, HIT THE F8 key", and the check is the first thing `update_gameplay`
does (the F8 slot `key_state+0x42` *is* `inventory_override_request`; found by
scanning FATE.EXE for 0x6797e -> code at 0x1413e). The recovered
`gameplay_update.c` shows it is NOT invulnerability. It is an **inventory
override**:
- F8 flips `inventory_override`; message TEXT.DAT #18 "GOD MODE ON" or #19 "GOD MODE OFF";
- turning on saves health, items 1..7 (enabled, stock, alternate stock), the three
  key icons, grenades and the status flag;
- every update while on: health = 1000, items 1..3 enabled with 250 stock and 250
  alternate stock, all three keys, 50 grenades, status flag = 1;
- turning off restores everything saved and calls `refresh_inventory()`.
Damage is not blocked (health is simply refilled each update). The port's old
"drop every negative status change" version is removed.

## Weapon autoswitch (`player_weapon_tail.c`, `collect_input.c`, `refresh_inventory`)
Root cause: the master had two unconnected variables. Pickups wrote
`f_selected_inventory_slot`, but nothing read it; number keys wrote
`f_wpn_requested_weapon`. In the original they are one variable (`selection`),
and `buttons = selection << 13` is the requested weapon every frame. Now unified, so
- picking up a weapon auto-equips it (pickup code now takes effect);
- `refresh_inventory()` (highest enabled weapon with primary or alternate ammo, else
  fists) runs whenever you press an attack with the current weapon at **both**
  stocks == 0, which is the out-of-ammo autoswitch;
- slot 1 with empty primary stock uses its alternate action (decided at input time);
- fists act once per press (key consumed), guns repeat while held, secondary is
  one action per press.

## Grenades (G)
Disassembled `spawn_counted_player_effect` (0x109f9) from FATE.EXE and found its
caller (`game_loop`: `weapon_action == 3`).
- holding G adds 16 to `weapon_charge` (starts 0x100) each frame; on release with
  charge > 0x100, throw speed = min(charge >> 8, 4), so holding longer throws farther;
- throw needs `effect_count > 0` (the HUD's top-left number; pickups are tiles 577 +20,
  588 +1 and one more +5), decrements it, spawns **template 36** (tile 0x23e, an
  impact tile) at player x/y, z+4000, steps it with `movesprite(dx = sin(ang+212)<<8,
  dy = sin(ang-300)<<8, 0, 1024, 1024)`, sets `xvel = speed*(sin(ang+512)>>3)`,
  `yvel = speed*(sin(ang)>>3)`, `zvel = -1000`, adds the player's velocity << 3
  and lists it as a moving sprite;
- it detonates on first contact through the blast code from round 11: nearby
  tag-100/101 sprites (corpses, debris, barrels) are launched and run their
  sequences (blood), actors in range die, and the player takes -400 if close.
Not ported: the player sprite's velocity is the movement vector >> 12 (its zvel is
only ever zeroed), which is what I use.

## Skull shoot switch and crushers (`dispatch_hit_event.c`, `trigger_tagged_crushers.c`)
Chain verified on START.MAP: switch sprite 13 (tile 858, lotag 0x0E04, hitag 151)
-> sectors 160 and 177 (crusher tag 108) and sector 224 (pillar door, tag 6).
Crusher hits now run `trigger_tagged_crushers` exactly. The original reaches the
bank entry from the bank header, so its "mode" and "latch" are really the entry's
`automatic` and `reopen` fields. Crushers tagged 105..109 start `automatic = 1,
reopen = 1` (`init_crush_bank.c`) and cycle forever. A hit with `reopen == 1`
clears it and returns, the crusher finishes its stroke and then stays parked open;
the next hit activates it and sets `reopen = 1` again (cycling resumes). The
master reversed the animation without touching `reopen`, so nothing stopped.

## Touch plate near the turret (START board script)
`start_hook.c` tests whether sector 150's sprite list is non-empty. In DOS the player
is a sprite in that list; the port's player isn't a world sprite, so only barrels
counted. The occupancy test now also counts the player standing in sector 150.

## Not done / assumptions
- weapon fire-mode key (input bit 12, `status_flag == 1`), `weapon_motion_disabled`;
- DOS keyboard typematic repeat (holding Ctrl with fists re-fires in DOS);
  the port fires once per press;
- boards (drag/rotating/swing sectors) are next.
