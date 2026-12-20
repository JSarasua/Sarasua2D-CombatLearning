// The play-data server. The game POSTs one JSON report per finished run to /runs; this
// checks it is a report and stores it. GET /summary, with the ADMIN_KEY secret as a bearer
// token, returns totals to balance from: runs and outcomes per weapon and style, and how
// often each skill is learned and used.

const MAX_REPORT_BYTES = 32 * 1024;
const REQUIRED_TEXT_FIELDS = ["gameVersion", "platform", "mode", "combatStyle", "startingWeapon", "outcome"];

export default {
    async fetch(request, env) {
        const url = new URL(request.url);
        const cors = corsHeaders(request, env);

        if (request.method === "OPTIONS") return new Response(null, { status: 204, headers: cors });
        if (url.pathname === "/runs" && request.method === "POST") return storeRun(request, env, cors);
        if (url.pathname === "/summary" && request.method === "GET") return summarize(request, env);
        return new Response("Not found", { status: 404, headers: cors });
    },
};

function corsHeaders(request, env) {
    const origin = request.headers.get("Origin") || "";
    const isAllowed = origin === env.ALLOWED_ORIGIN || origin.startsWith("http://127.0.0.1") ||
        origin.startsWith("http://localhost");
    return {
        "Access-Control-Allow-Origin": isAllowed ? origin : env.ALLOWED_ORIGIN,
        "Access-Control-Allow-Methods": "POST, OPTIONS",
        "Access-Control-Allow-Headers": "Content-Type",
        "Vary": "Origin",
    };
}

async function storeRun(request, env, cors) {
    const text = await request.text();
    if (text.length > MAX_REPORT_BYTES) return new Response("Too large", { status: 413, headers: cors });

    let report;
    try {
        report = JSON.parse(text);
    } catch {
        return new Response("Not JSON", { status: 400, headers: cors });
    }
    const isReport = REQUIRED_TEXT_FIELDS.every((field) => typeof report[field] === "string") &&
        typeof report.seconds === "number" && typeof report.kills === "number";
    if (!isReport) return new Response("Not a play report", { status: 400, headers: cors });

    await env.DB.prepare(
        `INSERT INTO runs (game_version, platform, mode, combat_style, starting_weapon, outcome, seconds, kills, report)
         VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)`)
        .bind(report.gameVersion, report.platform, report.mode, report.combatStyle, report.startingWeapon,
            report.outcome, report.seconds, report.kills, text)
        .run();
    return new Response(null, { status: 204, headers: cors });
}

async function summarize(request, env) {
    const expected = `Bearer ${env.ADMIN_KEY}`;
    if (!env.ADMIN_KEY || request.headers.get("Authorization") !== expected) {
        return new Response("Unauthorized", { status: 401 });
    }

    const runs = await env.DB.prepare(
        `SELECT game_version, mode, combat_style, starting_weapon, outcome,
                COUNT(*) AS runs, ROUND(AVG(seconds)) AS average_seconds, ROUND(AVG(kills)) AS average_kills
         FROM runs GROUP BY game_version, mode, combat_style, starting_weapon, outcome
         ORDER BY game_version DESC, runs DESC`).all();

    const skills = await env.DB.prepare(
        `SELECT json_extract(skill.value, '$.name') AS skill,
                COUNT(*) AS runs_learned,
                SUM(json_extract(skill.value, '$.uses')) AS total_uses,
                ROUND(AVG(json_extract(skill.value, '$.learnedAtSeconds'))) AS average_learned_at_seconds
         FROM runs, json_each(runs.report, '$.skills') AS skill
         GROUP BY skill ORDER BY total_uses DESC`).all();

    return Response.json({ runs: runs.results, skills: skills.results });
}
