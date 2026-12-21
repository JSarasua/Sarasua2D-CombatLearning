# Multiplayer relay

Online play is lockstep: each game sends only its own player's commands, and every game runs
the same ticks with everyone's commands, so the worlds stay identical without sending them.
This relay is the meeting point. It is a [Cloudflare Worker](https://developers.cloudflare.com/workers/)
with one [Durable Object](https://developers.cloudflare.com/durable-objects/) per room code,
holding up to four WebSockets and passing each message to the others in the room. It knows
nothing about the game, so it does not need updating when the game changes.

The game finds it through the `RELAY_URL` CMake setting (see the top-level `CMakeLists.txt`),
or `--relay <ws url>` on the command line.

## Messages

Plain text, words split by spaces:

| from | message | meaning |
|---|---|---|
| relay | `welcome <seat> <code> <seats>` | you joined; seat 0 is the host |
| relay | `joined <seat>` / `left <seat>` | someone came or went |
| relay | `full` | the room is full or already playing |
| host | `settings <mode> <style>` | what the run will be |
| anyone | `pick <seat> <weapon>` | a player's weapon |
| host | `start <seed> <mode> <style> <seat:weapon,...>` | go; the room takes no one new |
| anyone | `in <seat> <first tick> <command>...` | commands for consecutive ticks |
| anyone | `fp <seat> <tick> <fingerprint>` | a world fingerprint, to catch drift |
| anyone | `bye` | leaving, so the others hear `left` at once |

## Deploying

Uses the same Cloudflare account and `npx wrangler login` as `Server/PlayData`.

```
cd Server/Relay
npx wrangler deploy
```

## Testing locally

```
cd Server/Relay
npx wrangler dev --port 8787
```

then, from the repository root, two scripted games, the second given the room code the first
prints:

```
build\msvc-debug\bin\CombatLearning.exe --autoplay greatsword --host --relay ws://127.0.0.1:8787 --frames 4000
build\msvc-debug\bin\CombatLearning.exe --autoplay bow --join <code> --relay ws://127.0.0.1:8787 --frames 4000
```

Both print `[online] tick <n> fingerprint <x>` every second of game time; matching lines mean
the two games are in step.

## Cost

Cloudflare bills incoming WebSocket messages at 20 to one request. A game sends about 30
messages a second per player, so a two-player hour is roughly 11,000 requests, which the free
plan's daily allowance covers for several hours of play a day.
