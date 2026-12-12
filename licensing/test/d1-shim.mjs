// A small stand-in for Cloudflare D1 that runs on a real SQLite engine (node:sqlite), so the tests
// exercise the actual SQL, including the atomic "insert only if fewer than 2 devices" statement.
import { DatabaseSync } from "node:sqlite";
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

export function makeDb() {
  const db = new DatabaseSync(":memory:");
  db.exec(readFileSync(join(dirname(fileURLToPath(import.meta.url)), "../schema.sql"), "utf8"));
  return {
    raw: db,
    prepare(sql) {
      const stmt = db.prepare(sql);
      const make = (args) => ({
        bind: (...a) => make(a),
        first: async () => stmt.get(...args) ?? null,
        all: async () => ({ results: stmt.all(...args) }),
        run: async () => {
          const r = stmt.run(...args);
          return { success: true, meta: { changes: Number(r.changes) } };
        },
      });
      return make([]);
    },
  };
}
