-- Lumen licence database (Cloudflare D1 / SQLite)

CREATE TABLE IF NOT EXISTS licenses (
  id                    TEXT PRIMARY KEY,           -- SHA-256 (hex) of the licence key. The key itself is never stored here.
  email                 TEXT NOT NULL,              -- lower-cased
  status                TEXT NOT NULL DEFAULT 'active',  -- active | refunded | disputed | revoked
  max_devices           INTEGER NOT NULL DEFAULT 2,
  source                TEXT NOT NULL DEFAULT 'stripe',  -- stripe | admin
  stripe_session        TEXT UNIQUE,
  stripe_payment_intent TEXT,
  note                  TEXT,
  reset_count           INTEGER NOT NULL DEFAULT 0,
  last_reset            INTEGER,
  created_at            INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS licenses_email ON licenses (email);
CREATE INDEX IF NOT EXISTS licenses_pi ON licenses (stripe_payment_intent);

CREATE TABLE IF NOT EXISTS devices (
  license_id TEXT NOT NULL,
  device_id  TEXT NOT NULL,                         -- SHA-256 (hex) computed on the user's computer
  platform   TEXT,
  version    TEXT,
  country    TEXT,                                  -- from Cloudflare, not the IP address
  first_seen INTEGER NOT NULL,
  last_seen  INTEGER NOT NULL,
  PRIMARY KEY (license_id, device_id)
);

-- Temporary copy of a new key so the thank-you page can show it. Deleted after 24 hours.
CREATE TABLE IF NOT EXISTS sessions (
  session_id TEXT PRIMARY KEY,
  license_key TEXT NOT NULL,
  expires_at INTEGER NOT NULL
);

-- Stripe event ids already handled (webhooks can arrive more than once).
CREATE TABLE IF NOT EXISTS events (
  id TEXT PRIMARY KEY,
  at INTEGER NOT NULL
);

-- People who asked for the free trial on the website. We email each one the download links.
CREATE TABLE IF NOT EXISTS trial_requests (
  id         INTEGER PRIMARY KEY AUTOINCREMENT,
  email      TEXT NOT NULL,                         -- lower-cased
  created_at INTEGER NOT NULL,
  os         TEXT,                                  -- mac | windows | other (a guess from the browser)
  updates    INTEGER NOT NULL DEFAULT 0,            -- 1 = ticked "send me news about Lumen"
  emailed    INTEGER NOT NULL DEFAULT 0
);
CREATE INDEX IF NOT EXISTS trial_email ON trial_requests (email, created_at);
CREATE INDEX IF NOT EXISTS trial_time ON trial_requests (created_at);

-- Checkouts whose buyer has been emailed (so the backup checker on GitHub doesn't email them again).
CREATE TABLE IF NOT EXISTS emailed (
  session_id TEXT PRIMARY KEY,
  at INTEGER NOT NULL
);
