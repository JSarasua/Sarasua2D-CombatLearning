# Play-data server

The browser build of CombatLearning can send one anonymous report per finished run: the
mode, combat style and weapon picked, how the run ended, which skills were learned and when,
how much each was used, and who did the damage. Nothing in a report identifies the player.
Reports are for balancing: finding the abilities nobody uses, the weapons that die early,
and the skills that are learned too late to matter.

This folder is a [Cloudflare Worker](https://developers.cloudflare.com/workers/) that
stores the reports in a [D1](https://developers.cloudflare.com/d1/) database. Both fit in
Cloudflare's free plan at this scale: D1's free plan allows 100,000 rows written per day,
and each run writes one row.

## One-time setup

You need a free Cloudflare account and Node.js.

```
cd Server/PlayData
npx wrangler login
npx wrangler d1 create combatlearning-playdata
```

Copy the `database_id` it prints into `wrangler.toml`, then:

```
npx wrangler d1 execute combatlearning-playdata --remote --file=schema.sql
npx wrangler secret put ADMIN_KEY
npx wrangler deploy
```

`ADMIN_KEY` is any long random string; it is the password for reading the summary.
`deploy` prints the Worker's address, like `https://combatlearning-playdata.<you>.workers.dev`.

Finally, tell the browser build where to send reports. Add a repository variable named
`PLAY_DATA_URL` on GitHub (Settings, Secrets and variables, Actions, Variables) set to that
address followed by `/runs`. The web workflow passes it to the build.

## Reading the data

```
curl -H "Authorization: Bearer <ADMIN_KEY>" https://combatlearning-playdata.<you>.workers.dev/summary
```

returns runs and outcomes per version, mode, style and weapon, and for each skill how many
runs learned it, how often it was used and how early it was learned. For anything else,
query the database directly:

```
npx wrangler d1 execute combatlearning-playdata --remote --command "SELECT outcome, COUNT(*) FROM runs GROUP BY outcome"
```

The desktop build saves the same reports as files in a `PlayData` folder instead.
