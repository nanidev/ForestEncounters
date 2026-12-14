# Forest Encounters

A script-and-config DayZ mod that makes the forest feel alive. Alarm calls and rustles can warn before birds lift off from the treeline; owls call at night, wolves howl in the distance, songbirds sing at dawn, crows gather over fresh kills, and twigs snap underfoot.

Everything is built on the game's own sounds and particles so it sits alongside vanilla forest audio, and nearly every feature can be tuned or switched off in a server-side `Config.json`.

- **Author:** nanidev
- **Mod version:** 0.3.0
- **Game version:** DayZ 1.30 or newer
- **Type:** server + client mod (scripts, config and a particle effect, no custom sounds)
- **Licence:** MIT (see [LICENSE](LICENSE))
- **Steam Workshop:** [Forest Encounters](https://steamcommunity.com/sharedfiles/filedetails/?id=3849437802)
- **Support:** [ko-fi.com/nanidev](https://ko-fi.com/nanidev)

---

## Features

| Effect | What it does |
|---|---|
| **Bird flocks and pre-flush warnings** | A flock near a moving player may be preceded by alarm caws and occasional rustles. If the player moves away, the warning settles without a flock. Walking, running and sneaking are heard differently; standing still does not trigger ambient flocks. |
| **Gunfire flocks** | Shots fired in the woods send flocks up a short distance away. A short alarm cue can precede the first flock; gunfights play a few flocks in a row and stop once the shooting stops. |
| **Location cooldown** | After a gunfight starts at a spot, new gunfights there are paused until the shooter moves on, so one camp cannot keep the birds up forever. |
| **Owls** | Night-time hoots from a nearby tree, with a cooldown per player. |
| **Wolf howls** | Rare night howls from a pack several hundred metres away. |
| **Dawn chorus** | Short bursts of quiet songbird calls from the trees between 05:00 and 06:59. |
| **Carrion crows** | Crows gather over fresh animal and player deaths, in the woods or on open ground (`CarrionRequireForest`). Zombie deaths are off by default (`CarrionOnZombies`). Player kills keep them around longer. Crows lift off when a player comes close, then settle again. |
| **Stick snaps** | A twig snaps under a walking or running player in the woods, using the game's own branch sounds. Sneaking is silent. Each player has a short cooldown and the server caps the total per minute. |
| **Weather and time** | Dawn and dusk are busier, nights and rain are quieter, and fog adds a little extra chance. |

Predators (wolves and bears) nearby suppress ambient flocks so the woods do not sound busy when something dangerous is close.

## What's new in 0.3.0

- Ambient flocks may now begin with alarm calls and occasional rustles; if the player leaves the area, the warning settles without flushing birds.
- Gunfire can trigger one short alarm cue before the first flock of a gunfight.
- Servers now generate `ConfigGuide.txt` beside `Config.json`, describing every setting without adding invalid comments to the JSON file.

---

## Play on the server

Forest Encounters runs on a public server together with Vanilla+ Modular Fortifications and Last Will To Live.

- **Server name:** Chernarus Survival | Forest Encounters | Vanilla+ Fortifications
- ***Address:*** 62.171.136.13:2302
- **Password:** none
- **Slots:** 100

Subscribe to all mods on the Steam Workshop so your game downloads them automatically. The server uses the Workshop versions, so keep them up to date:

- [Forest Encounters](https://steamcommunity.com/sharedfiles/filedetails/?id=3849437802)
- [Vanilla+ Modular Fortifications](https://steamcommunity.com/sharedfiles/filedetails/?id=3848585442)
- [Last Will To Live](https://steamcommunity.com/sharedfiles/filedetails/?id=3852373328)

To join, search the DayZ server browser for the server name.

---

## For server owners

### Installation

1. Build the mod yourself (see [Building](#building)) or use the packed `@ForestEncounters` folder. It must contain `mod.cpp`, `Addons\ForestEncounters.pbo`, its signature file and `Keys\ForestEncounters.bikey`.
2. Copy the folder into your server directory.
3. Add it to your launch parameters, for example `-mod=@ForestEncounters`. Clients need the same mod.
4. Copy `keys\ForestEncounters.bikey` into your server's `keys` folder. If you repack the mod, sign the PBO with your own key and ship your own `.bikey` instead. Private keys (`.biprivatekey`) are never included.

Restart the server. On first start it creates these files:

```
<server profile>\ForestEncounters\Config.json
<server profile>\ForestEncounters\ConfigGuide.txt
```

### Config.json

The file is created with defaults. Invalid values are corrected on load. The server sends its config to every client, so clients never use a local file. `ConfigGuide.txt` is generated beside it and describes every setting; keep `Config.json` valid JSON and do not add comments to it.

**Presets.** `Preset` is `custom` by default, which uses the values in the file. `quiet` (low frequency, shorter gunfights), `atmospheric` (more birds at dawn and dusk, fewer at night and in rain) and `chaotic` (high frequency, long gunfights, higher server load) override the keys they set while the server runs. Your own values stay on disk.

**Main toggles**

| Option | Default | Meaning |
|---|---|---|
| `EnableBirdFlocks` | `true` | Movement and gunfire flocks. |
| `EnableStickSnaps` | `true` | Twig snaps while walking or running in the woods. |
| `EnableOwls` | `true` | Night owl hoots. |
| `EnableWolfHowls` | `true` | Rare night wolf howls. |
| `EnableDawnChorus` | `true` | Songbird calls at dawn. |
| `EnableCarrion` | `true` | Crows at fresh kills. |
| `CarrionOnZombies` | `false` | Also draw crows to fresh zombie deaths. |
| `EnableCarrionScatter` | `true` | Carrion crows lift off when players approach. |
| `EnableCarrionCircleSpacing` | `false` | A new kill near a live crow circle extends that circle instead of starting another. |
| `EnablePreFlushWarnings` | `true` | Ambient flocks can play warning cues before flushing. |
| `EnableGunfirePreAlarm` | `true` | A warning cue can precede the first gunfire flock. |
| `EnableTreeDetector` | `true` | Only counts spots with enough surrounding trees as woods. Off treats every spot as woods. |
| `EnableLocationCooldown` | `true` | Pauses gunfights at a spot after one has started there. |
| `PlayerHints` | `false` | Short on-screen message to the player who caused a flock. |

**Stick snaps**

| Option | Default | Meaning |
|---|---|---|
| `StickSnapWalkChancePerScan` / `StickSnapRunChancePerScan` | 0.02 / 0.06 | Chance per scan while walking or running. |
| `StickSnapWalkModifier` | 0.5 | Scales the walking chance, so walking snaps are rarer than running ones. |
| `StickSnapCooldownSeconds` | 2.0 | Minimum time between snaps for each player. |
| `StickSnapMaxPerMinute` | 60 | Server-wide cap on snaps per minute. |

**Forest detection**

| Option | Default | Meaning |
|---|---|---|
| `ForestCheckRadius` | 25.0 | Radius in metres used to count trees around a spot. |
| `MinTreesForForest` | 12 | Trees needed within the radius for a spot to count as woods. |
| `MinForestSectors` | 6 | How many of the 8 compass directions must have trees (1 to 8). Keeps forest edges out. |

**Carrion circles**

| Option | Default | Meaning |
|---|---|---|
| `CarrionFlockHeight` | 14.0 | Height of carrion flocks above the carcass, in metres. |
| `CarrionFlockHeightJitter` | 3.0 | Random variation around the height, so neighbouring carcasses don't share one layer of birds. |
| `CarrionCircleFull` / `CarrionCircleSparse` / `CarrionCircleThin` | `true` | Circle styles the server picks from. At least one stays on. |
| `CarrionCircleSpacingMeters` | 60.0 | Distance used when `EnableCarrionCircleSpacing` is on (10 to 300). |

**Performance.** The main costs are the forest lookups and the per-player scan. `ScanIntervalSeconds`, `ForestCacheSeconds`, `MaxEventsPerMinute`, `GunfireChecksPerMinute`, `CarrionChecksPerMinute` and `CarrionMaxSites` control how much work the server does. The defaults are tuned for a busy server.

Every option, its unit and its description is listed in the generated `ConfigGuide.txt` beside the server config.

### Compatibility

- Runs alongside other mods. It only adds sounds, particles and scripts, and does not change vanilla item or structure data.
- Weather and time of day come from the game, so the effects follow the server clock.

---

## Known limitations

- Please report bugs with your server `script_*.log` and, if you can, the `ForestEncounters\Debug.log` file (turn on `DebugLogging`).
- Trigger checks run on the server, and the sounds are sent to nearby clients. Sound distance and loudness depend on the game's audio engine, so the effects can sound different on different setups.
- Forest detection is a tree-density check around the player. Edges of woods and small copses may trigger differently than dense forest.

---

## Building

Requirements: Windows, [DayZ Tools](https://store.steampowered.com/app/830640/DayZ_Tools/) installed from Steam and the `P:` drive mounted from DayZ Tools.

1. Create a signing key once with `DSCreateKey.exe` (from DayZ Tools) and store it outside the repo as `%USERPROFILE%\.dayz-keys\ForestEncounters.biprivatekey`. Copy the matching `ForestEncounters.bikey` into the same folder.
2. Run the build:

```powershell
.\build.ps1
# or, with DayZ Tools somewhere else
.\build.ps1 -DayZTools "D:\Steam\steamapps\common\DayZ Tools"
```

The packed mod is written to `build\@ForestEncounters` (ignored by git). If you sign with your own key, use your own `.bikey` in the server `keys` folder.

## Repository layout

```
config.cpp        CfgPatches, sound sets and particle references
mod.cpp           Launcher metadata
scripts/          Enforce Script (3_Game, 4_World, 5_Mission)
data/             Particle and animation data for the flocks and crows
keys/             Public signing key (.bikey) shipped with the mod
build.ps1         Packs and signs the mod with DayZ Tools
```

## Support the mod

Forest Encounters is free and open source. If you enjoy it and want to say thanks, you can buy me a coffee on Ko-fi: **[ko-fi.com/nanidev](https://ko-fi.com/nanidev)**. It is never required, and every bug report and kind word helps just as much.

## Credits

Built on vanilla DayZ assets and scripts by Bohemia Interactive. DayZ is a trademark of Bohemia Interactive a.s.; this mod is not affiliated with or endorsed by them.
