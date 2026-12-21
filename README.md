# CombatLearning

A survivor-style prototype on [Engine2D](https://github.com/JSarasua/Sarasua2D-Engine) where
you learn skills by doing. Pick a mode and a starting weapon, and the game watches how you
play, and you learn from it. Whatever you use gets stronger.

Two modes, chosen on the menu (click, or `M` to switch):

- **Survival**: hold out for 20 minutes against endless waves in open, wooded country.
- **Expedition**: get from A to B down a winding forest route, in six areas split by gates.
  Travel is quiet: small idle packs that notice you as you pass, and the odd straggler.
  Then swarms: a third of the way through each area, on the last stretch to B, and when you
  start picking a gate's lock (hold `F`). That lock is loud, and the gate stays barred until
  the swarm is beaten. A cracked wall beside each gate is the quiet way through, if your
  Strength is high enough. Side rooms behind locked doors hold weapon upgrades. The status line
  shows the swarm's waves; the quiet between is the time to check your build (`Tab`).

You keep the weapon you start with for the whole run. Skills that use a weapon belong to that
weapon: holding attack with the greatsword teaches the greatsword's heavy attack, not the bow's.

Upgrades for your weapon drop from Brutes (the first one a run kills always drops one) and wait
in Expedition side rooms. An upgrade changes your basic attack; walk over one to take it. You
carry one at a time: to swap, stand on the new one and press `F`, and the old one is left on the
ground in case you change your mind.

| weapon | upgrades |
|---|---|
| Greatsword | Lance: a long straight stab through everything in its line. Whirling Greatsword: hold attack to spin for up to 3 seconds, moving slowly |
| Shortsword | Twin Daggers: much faster, lighter cuts. Hooked Blade: cuts slow what they hit |
| Bow | Ricochet Bow: arrows bounce to the next enemy. Blast Bow: arrows explode where they land |
| Staff | Storm Staff: three bolts in a fan. Frost Staff: bolts slow everything in the burst |

| habit | teaches |
|---|---|
| chaining attacks standing still, per weapon | that weapon's standing combo (Cleave, Flurry, Volley, Arcane Barrage) |
| chaining attacks while moving, per weapon | that weapon's moving combo (Rushing Strikes, Dancing Blade, Quickdraw, Nova Step) |
| holding left click, per weapon | that weapon's heavy attack on right click, which fires the moment it is charged: Leap Slam (leap to where you aim, stun), Blade Rush (dash through enemies), Ricochet Arrow (bounces between enemies), Meteor (falls where you aim) |
| moving | Dash (`Shift`) |
| taking damage | Roll (`Shift`, can't be hit mid-roll), and later Second Wind (`E`); with the Staff, Arcane Shield (`E`) |
| attacking right after a dash or roll | Dash Strike / Roll Strike: the next attack changes |
| attacking while moving | Whirlwind (`R`): hold to spin; bow and staff spray shots in a spiral |
| heavy attacks | Shockwave (`Q`): a wave that rolls forward through everything in its path |
| being surrounded with the Staff | Orbiting Wards (`E`): orbs circle you and strike what they touch |
| letting enemies within arm's length with the Staff | Frost Nova (`Q`): a blast that slows |
| using an ability the same way over and over | a trait for that ability: More Wards, Swift Wards, Reflecting Shield, Wide Shockwave |
| working locks | Lockpicking: locks open faster |
| straining at cracked walls; leveled by heavy attacks and broken walls | Strength: break walls that need that much Strength |

Melee attacks are swung: the blade sweeps across its arc, alternating direction, hitting
each enemy as the edge reaches it and leaving a fading trail. Each combo hit has its own
cone, speed and color. Combos never end in a spin: reaching all round you is the job of
abilities, not of left click. A combo starts with
two hits and unlocks one more each time it levels up. Follow-ups stack on top of whatever the
attack already is, so a roll into the last hit of a combo is both. Every hit shows its damage.

Each button has a job. Left click is the steady attack, right click the special one, `Q`
reaches, `E` protects, `R` is the big one, and `Shift` moves. An ability press is worth three
to five left-click hits, and every left-click hit that lands brings every ability 0.15 s
closer to ready.

Small bars under the player, one per key in that key's color, fill as each ability comes
back and light up when it is ready, so you can keep your eyes on the fight.

The menu also offers a **Rotation** combat style for testing a different approach, modelled
on how MMO classes play: you start with a fixed kit instead of learning it. Landed basic
attacks build up to 5 Momentum (the gold bar over your health, and pips under the player;
both pulse when it is full). Power Strike (right click)
is a builder to use on cooldown and gives 2 Momentum. Finisher (`Q`) spends all of it, and
each point adds damage, so wait for 5. Each landed attack has a chance to open an
Opportunity, which lets you use Opportunity (`E`): a huge blow that also readies Power
Strike. Battle Fury (`R`) is the big cooldown: 10 seconds of harder, faster hits and double
Momentum. As in an MMO, abilities share a 1 second global cooldown, so they come one at a
time; dash and roll are not on it. Press `C` on the menu to switch styles.

Some abilities have a cast time: press once, and it fires when the bar over your head fills.
While casting you move slowly and can't use anything else, and a dash or roll cancels it.
Meteor (the staff's) is the first, with a 2 second cast.

Enemies get more numerous and tougher as a run goes on, and more so with every extra player.

The simulation is deterministic: the same seed and inputs give the same world, bit for bit,
on the desktop and in the browser, which lockstep multiplayer depends on.
`CombatLearning --determinism` prints world fingerprints for every mode, style and weapon;
run it on two builds and compare the output. Keep random rolls in separate statements, never
two in one expression, and use `DeterministicMath` rather than `std::sin` and friends in
anything that affects the game.

Every finished run makes an anonymous play report (choices, outcome, skills learned and
used, weapons held, who did the damage) for balancing. The desktop build saves them in a
`PlayData` folder; the browser build sends them to the play-data server in
`Server/PlayData` once it is set up, and players can turn that off in the Esc menu.

Everything is drawn with shapes for now. No art yet.

| | |
|---|---|
| move | `WASD` |
| aim | mouse |
| attack | left click (click or hold) |
| movement ability | `Shift` |
| learned abilities | right click, `Q`, `E`, `R` |
| pick a lock / break a wall (hold), swap to an upgrade you stand on | `F` |
| skills screen (swap abilities, browse every skill) | `Tab` |
| pause | `P` |
| close a menu, or open the options menu (resume, leave run, quit) | `Escape` |

### Playing with someone

On the title screen, press `T` (or Start on a controller) to add a teammate: a second player
on a controller, or a bot. The teammate takes the weapon after yours and gets their own
learning, cooldown bars and tag over their head; the camera follows the middle of the party,
which cannot spread further apart than the screen holds. Enemies chase whoever is nearest.
When someone goes down, stand next to them for 3 seconds to bring them back with 40% health;
the run ends when everyone is down.

| controller | |
|---|---|
| move / aim | left stick / right stick (aim follows movement when the right stick rests) |
| attack / heavy attack | right trigger / left trigger |
| `Q` `E` `R` | `X` `Y` `B` |
| movement ability | `A` |
| pick a lock / break a wall | right bumper |

### Playing online

On the title screen, **Host online** opens a room and shows its four-letter code; friends
choose **Join online** and type it. In the lobby everyone picks a weapon and the host picks
the mode and style, then presses Start. Up to four players.

The games stay in step by sending only inputs (see `Server/Relay`): a key press reaches the
game about 100 ms later, the same on every machine. If someone's connection stalls,
everyone waits for them; if someone leaves, the run ends for everyone. There is no pause
online, and the skills screen does not stop the run. If the games ever drift apart, a red
warning says so.

## How learning works

The pieces, each one class in `Code/Game/`:

| | |
|---|---|
| `Input/PlayerCommandReader` | Turns keyboard and mouse into one `PlayerCommand` per tick. Gameplay never reads input directly, so the same run can be driven by `Input/AutoPilot`, or later by a replay or a network peer. |
| `Simulation/FixedTimestep` | Gameplay runs at a fixed 60 ticks per second, whatever the frame rate. |
| `Learning/ActionRecorder` | Counts what the player does, per weapon where a weapon was used. Each count has a habit score that halves every 90 seconds, so it reflects what you do now. |
| `Learning/SkillDefinition` | The table of every skill: what it does (cone, damage, speed, cooldown, combo steps) and the habit that teaches it. **Every number is a placeholder to tune.** Adding a skill is adding an entry. |
| `Learning/SkillLearning` | Once a second, rolls for each skill: no chance below half its threshold, rising to certain at the threshold. |
| `Learning/SkillBook`, `Learning/WeaponMastery`, `Learning/SkillLevel` | Use counts, and the shared curve that turns use into level and level into power. |
| `Abilities/AbilityLoadout`, `Abilities/WeaponLoadouts` | The six slots, one set per weapon. Shift only takes movement abilities and is shared; LMB always belongs to the weapon. |
| `Abilities/SlottedAbilityController` | Right click, Q, E, R and Shift: press or charge-and-release, cooldowns, dash and roll movement. |
| `Abilities/FollowUpWindow` | The moment after a dash or roll when the next attack becomes a follow-up strike. |
| `Run/RunMode`, `Run/SurvivalMode`, `Run/ExpeditionMode` | What differs between modes: the land, where and when enemies come, what counts as winning. `Run/ExpeditionMap` builds the route. |
| `World/WorldMap`, `World/Obstacle` | Trees, rocks, ponds and walls. They block movement, and all but water block shots. |
| `World/NavigationField` | A flow field toward the player, rebuilt four times a second, so mobs walk round obstacles. |
| `World/WorldInteractions` | Holding `F` at a locked door or cracked wall. |
| `Player/PrimaryAttackController` | Click, buffered click, hold-to-repeat, and combo chains: moving or standing when a chain starts picks the combo. |

Press `Tab` in a run (it pauses) to swap abilities onto buttons and to see every skill in
the game, one tab per weapon plus General. Each row is the skill's name, kind, a few words on
what it does (`m_summary` in the skill table) and your level or how close you are to learning
it; hover a row for the full numbers, combo hits and the habit that teaches it. The screen
scales with the window. That screen is the tuning tool.

`--size 1920x1080` opens the window at another size, for checking how screens scale.

## Checking a build without playing

```powershell
build\msvc-debug\bin\CombatLearning.exe --autoplay bow --frames 10800 --shot out.png
```

The AutoPilot plays three minutes of game time (one tick per frame), clicking for 40 seconds
then holding for 40, standing still now and then, dashing every few seconds, and prints how the run went:

```
[CombatLearning] running at 180.0s, wave 7, 338 kills, 68 HP | weapon: Bow Lv 4 | ... | learned: Sprint Lv 1, ...
```

Any run given `--frames` opens a hidden window, so it never pops up over your work; the
screenshot still comes out. Add `--skills` to show the skills screen over the run, and
`--expedition` to play the A to B mode, where the AutoPilot follows the route and picks every
lock it reaches. Add `--bot-teammate` for a second AutoPilot alongside it, and `--upgrade <name>` (for example `--upgrade WhirlingGreatsword`) to start with a weapon upgrade.

## Building

Expects the engine checked out beside it:

```
2DGames/
  Sarasua2D-Engine/
  Sarasua2D-CombatLearning/
```

For Rider, double-click `Generate.cmd` and open `build\vs2022\CombatLearning.sln`. Run it again
after adding or removing a source file.

From a developer shell:

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64
cmake --preset msvc-debug
cmake --build --preset msvc-debug
build\msvc-debug\bin\GameTests.exe
```

## Playing in a browser

The `web` preset builds the same game for the browser with Emscripten (WebGL 2), into
`build/web/bin/` as `index.html`, `index.js` and `index.wasm`. The page around the canvas is
`Web/Shell.html`.

Emscripten is installed at `C:\Dev\emsdk`. From a developer shell:

```powershell
& C:\Dev\emsdk\emsdk_env.ps1
cmake --preset web
cmake --build --preset web
python -m http.server 8765 --directory build\web\bin
```

Then open http://127.0.0.1:8765. The page must come from a server; opening the file directly
does not load the `.wasm`.

`.github/workflows/web.yml` builds the same thing on every push to `main` and publishes it to
GitHub Pages. It needs an `ENGINE_REPO_TOKEN` secret that can read the engine repository, and
Pages turned on with GitHub Actions as the source.
