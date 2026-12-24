import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { fileURLToPath } from 'node:url';

const I18N_MODULE_URL = new URL('../web/i18n.js', import.meta.url).href;
const SESSION_SOURCE = fs.readFileSync(fileURLToPath(new URL('../web/session.js', import.meta.url)), 'utf8');
const HOST_ENDED_KEY = 'conn.hostEnded';
const HOST_ENDED_EN = 'The host ended this session.';

let caseSeq = 0;

async function withLocale({ languages, cached = {} }, fn) {
  const origNavigator = Object.getOwnPropertyDescriptor(globalThis, 'navigator');
  const origLocalStorage = Object.getOwnPropertyDescriptor(globalThis, 'localStorage');
  const store = new Map(Object.entries(cached));

  Object.defineProperty(globalThis, 'navigator', {
    configurable: true,
    value: { languages: [...languages], language: languages[0] },
  });
  Object.defineProperty(globalThis, 'localStorage', {
    configurable: true,
    value: {
      get length() {
        return store.size;
      },
      key(i) {
        return [...store.keys()][i] ?? null;
      },
      getItem(k) {
        return store.has(k) ? store.get(k) : null;
      },
      setItem(k, v) {
        store.set(String(k), String(v));
      },
      removeItem(k) {
        store.delete(k);
      },
    },
  });

  try {
    return await fn(await import(`${I18N_MODULE_URL}?hostEndedCase=${++caseSeq}`));
  } finally {
    const restore = (name, desc) => {
      if (desc) Object.defineProperty(globalThis, name, desc);
      else delete globalThis[name];
    };
    restore('navigator', origNavigator);
    restore('localStorage', origLocalStorage);
  }
}

test('conn.hostEnded resolves to a non-empty English string', async () => {
  await withLocale({ languages: ['en-US'] }, async (mod) => {
    assert.equal(mod.getLanguage(), 'en');
    const text = mod.t(HOST_ENDED_KEY);
    assert.notEqual(text, HOST_ENDED_KEY, 'EN_DICT must define conn.hostEnded');
    assert.ok(text.trim().length > 0);
    assert.equal(text, HOST_ENDED_EN);
  });
});

test('conn.hostEnded falls back to English when the active locale pack lacks the key', async () => {
  const baseMod = await import(`${I18N_MODULE_URL}?hostEndedCase=${++caseSeq}`);
  const cached = {
    [`tailremote.i18n.de.${baseMod.I18N_VERSION}`]: JSON.stringify({ 'conn.connect': 'Verbinden' }),
  };
  await withLocale({ languages: ['de-DE'], cached }, async (mod) => {
    assert.equal(mod.getLanguage(), 'de');
    assert.equal(mod.t('conn.connect'), 'Verbinden');
    assert.equal(mod.t(HOST_ENDED_KEY), HOST_ENDED_EN);
  });
});

test('session-ended handler shows the translated string, not a hard-coded literal', () => {
  assert.match(
    SESSION_SOURCE,
    /data === 'session-ended'\)\s*\{\s*showSessionEnd\(t\('conn\.hostEnded'\)\);/,
    "the 'session-ended' branch must call showSessionEnd(t('conn.hostEnded'))",
  );
  assert.ok(
    !SESSION_SOURCE.includes(HOST_ENDED_EN),
    'web/session.js must not contain the English sentence as a literal',
  );
});
