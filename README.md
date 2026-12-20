# CombatLearning

A survivor-style prototype on [Engine2D](https://github.com/JSarasua/Sarasua2D-Engine) where
you learn skills by doing. Pick a starting weapon, survive waves of mobs, and the game watches
how you fight, and you learn from it. Whatever you use gets stronger.

| habit | teaches | goes on |
|---|---|---|
| moving | Sprint | `Shift` |
| attacking again quickly | Two-Hit, then Three-Hit Combo | left click (clicking or holding walks the chain) |
| holding left click | Heavy Attack (charge, release) | right click |
| attacking while moving | Whirlwind | `Q` |
| being surrounded | Shockwave | `E` |
| taking damage | Second Wind | `R` |

Combo steps are colored (gold, then red), and every hit shows its damage.

Everything is drawn with shapes for now. No art yet.

| | |
|---|---|
| move | `WASD` |
| aim | mouse |
| attack | left click (click or hold) |
| switch weapon | mouse wheel |
| movement ability | `Shift` |
| learned abilities | right click, `Q`, `E`, `R` |
| habits panel | `Tab` |
| pause | `P` |
| quit | `Escape` |

## How learning works

The pieces, each one class in `Code/Game/`:

| | |
|---|---|
| `Input/PlayerCommandReader` | Turns keyboard and mouse into one `PlayerCommand` per tick. Gameplay never reads input directly, so the same run can be driven by `Input/AutoPilot`, or later by a replay or a network peer. |
| `Simulation/FixedTimestep` | Gameplay runs at a fixed 60 ticks per second, whatever the frame rate. |
| `Learning/ActionRecorder` | Counts what the player does (seconds moving, rapid clicks, seconds holding attack, weapon swaps). Each count has a habit score that halves every 90 seconds, so it reflects what you do now. |
| `Learning/SkillDefinition` | The table of learnable skills and the habit that teaches each. **The thresholds are placeholders to tune.** |
| `Learning/SkillLearning` | Once a second, rolls for each skill: no chance below half its threshold, rising to certain at the threshold. |
| `Learning/SkillBook`, `Learning/WeaponMastery`, `Learning/SkillLevel` | Use counts, and the shared curve that turns use into level and level into power. |
| `Abilities/AbilityLoadout` | The six slots. Shift only takes movement abilities; LMB always belongs to the weapon. |
| `Player/PrimaryAttackController` | Click, buffered click, hold-to-repeat, combo chains, and heavy charge once learned. |

Press `Tab` in a run to see the live habit scores, each skill's threshold, and its current
chance. That panel is the tuning tool.

## Checking a build without playing

```powershell
build\msvc-debug\bin\CombatLearning.exe --autoplay bow --frames 10800 --shot out.png
```

The AutoPilot plays three minutes of game time (one tick per frame), clicking for 40 seconds
then holding for 40, swapping weapons when it has them, and prints how the run went:

```
[CombatLearning] running at 180.0s, wave 7, 338 kills, 68 HP | weapons: Bow Lv 4, ... | learned: Sprint Lv 1, ...
```

Any run given `--frames` opens a hidden window, so it never pops up over your work; the
screenshot still comes out. Add `--habits` to start with the habits panel open.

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
