# Platinum Weapons

**v0.8.2 - Final NG++ 0.6.23 Build.** The last version of Platinum Weapons made to work with
NG++, built and checked against NG++ 0.6.23.

Platinum versions of Going Commando's weapons, for OpenRAC.

Vendor included with thanks to Glawks!

- **Platinum weapons:** 16 weapons can be made Platinum. Platinum stays with the weapon through
  every version and every NG++ tier as the front prefix and never changes its version,
  ammo or damage. The weapon and everything it fires are drawn in the platinum of the game's
  Platinum Bolts, in place of NG++'s tier colour, and each Platinum weapon has an effect of its own.
- **Platinum Weapons Vendor:** on Todano, in the room with the Platinum Bolt near the Armor
  Magnetizer trader, you will find the Platinum Weapons Vendor! Each of the standard Megacorp weapons
  including the Black Sheepinator can be made Platinum!
- **Weapon mods cost Raritanium:** Slim Cognito's weapon mods at the Ship Shack cost 30 Raritanium
  for each Platinum Bolt of the game's normal price, so your Platinum Bolts can go to the Platinum weapons!
- **Raritanium x3:** Raritanium values when mining on Tabora and Grelbin are tripled to help you pay
  for the expensive Raritanium weapon mods!
- **Mining Vehicle:** 30% slower, with four times the health and 95% damage resistance to encourage
  mining Raritanium for your weapon mods!

  Platinum Weapon Effects (All toggleable)

  Heavy Lancer - First shot and every fourth shot knocks back an enemy by a small amount
  Mini-Nuke - DOT AOE of 5% of base damage per second for 4 seconds
  Multi-Star - Move while firing!
  HK22 Gun - Intelligent targeting, detection range buff, and small AOE increase
  Vaporizer - Tripled range and raw 20% damage buff before modifications (Compatible with NG++ damage additions)
  Megaturret Glove - Megaturrets fire 3x faster with 3x projectile velocity,
  and if they get a kill they reset to full ammo!
  Blitz Cannon - Getting a kill increases fire rate by 20% for 20 seconds, stacking up to a maximum of 400%!
  Kills have a small chance of returning ammo for the Platinum Blitz Cannon, and dealing damage to bosses
  at close range procs the stacking fire rate increase!
  Tesla Barrier - Damage both taken and dealt by the Tesla Barrier adds up in a damage pool that then gets 
  divided and released to all surrounding enemies when the shield breaks!
  Kilonoid - Kilonoids deal increased damage by 2% of current base per hit on the same enemy, up to double!
  Meteor Gun - Full accuracy and 4x range - this might not sound like much, but it's a MASSIVE improvement!
  Heavy Bouncer - Bombs explode randomly less often, seeking range is increased, bombs don't blow each other up, 
  and when bombs would normally run out of time and explode they now fling into the air and directly towards 
  the nearest enemy at high speed like Seeker missiles! (It's a lot of fun to use.)
  Megarocket Cannon - AOE more than doubled, which can apply the Acid Mod!
  Plasma Storm - At the end of a Plasma Storm projectile's flight, its arcs fire once more at any enemy in range
  Tetrabomb Gun - Double mine flight speed (This weapon is stupid busted strong, but the projectiles were pretty slow)
  Tankbot Glove - Doubled active time and Tankbots no longer self-destruct against the user's will when touching an enemy!
  Black Sheepinator - Enemies that take damage from the Platinum Black Sheepinator's sheep 
  will take 30% extra damage from all sources for 15 seconds!

## Settings

- **Platinum Bolt Slim Refund:** as a save is loaded, the Platinum Bolts it spent on Slim
  Cognito's weapon mods are given back (the mods stay).

- **Raritanium x3** and **Tanky Raritanium Mining Ship.**

- For each of the 16 Platinum weapons, **Toggle Platinum Effects Off** and **Toggle Platinum
  Visuals Off**. They only change a weapon you have made Platinum, and they can be toggled
  back on safely at any time!

With NG++, put Platinum Weapons **below** NG++ in the Mods tab, so its look and names go over
NG++'s.

The standing Platinum Weapons Vendor follows glawks' vendor work in Transmog (MIT).
`assets/platinum_letters.glb` holds his PLATINUM lettering artwork, built by `tools/make_letters.py`
with no game data.

By Slim Cognito. For Ratchet & Clank: Going Commando in OpenRAC (mod interface 1.29), on every disc
it supports: NTSC-U v1.01, NTSC-U v2.00 (Greatest Hits) and PAL.

## Building

```sh
python3 tools/fetch_sdk.py          # the OpenRAC mod SDK sdk.lock pins, into .sdk/
cmake -S . -B build -G Ninja
cmake --build build
python3 .sdk/openrac-mod-sdk-*/tools/package_mod.py build/package/platinum_weapons -o dist
```

`lib/windows-x86_64/` holds a Windows build made without the C runtime
(`clang --target=x86_64-pc-windows-msvc -ffreestanding -DOPENRAC_FREESTANDING`,
`lld-link /dll /noentry /nodefaultlib /Brepro` with an import library for `ucrtbase.dll`'s
`fopen`/`fread`/`fwrite`/`fclose`), so the folder can be added to the
launcher as it is.

## Releasing

`.github/workflows/build.yml` is the OpenRAC mod SDK's template workflow (as in
openrac-mods). Every push and pull request checks and packages the mod; a tag
`v<version>` (the manifest's version) publishes the archives and `SHA256SUMS`
on that release, which the launcher installs from when a player pastes the
repository's address.
