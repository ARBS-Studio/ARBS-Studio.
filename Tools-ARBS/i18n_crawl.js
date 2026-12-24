// ARBS Studio - kalon neper te gjitha seksionet dhe butonat e paletes ne gjuhen e dhene
// dhe nxjerr tekstet e nderfaqes qe nuk kane perkthim (pa te dhenat e katalogut dhe te modelit prove).
// Perdorimi:
//   <build>/arbs_tests Data --ui-catalog uicat.json      (katalogu si ne Archicad)
//   node Tools-ARBS/i18n_crawl.js en-US uicat.json [mungesat.json]
// Kerkon Playwright (npm i playwright; npx playwright install chromium).
const { chromium } = require('playwright');
const fs = require('fs');
const path = require('path');
const ROOT = path.resolve(__dirname, '..');
const lang = process.argv[2] || 'en-US', catFile = process.argv[3] || 'uicat.json', outFile = process.argv[4] || ('i18n_missing_' + lang + '.json');
const cat = JSON.parse(fs.readFileSync(catFile, 'utf8'));
const i18n = {};
for (const l of ['en-US', 'de-DE']) i18n[l] = JSON.parse(fs.readFileSync(path.join(ROOT, 'Data', 'i18n_' + l + '.json'), 'utf8')).strings;
const PALETTE = 'file://' + path.join(ROOT, 'Src', 'UI', 'arbs_palette.html').replace(/\\/g, '/');
cat.i18n = i18n;
const comp0 = cat.composites[0];
const DATA = f => JSON.parse(fs.readFileSync(path.join(ROOT, 'Data', f), 'utf8').split('\n').filter(l => !l.trim().startsWith('//')).join('\n'));
const PERMITS = DATA('permits.json');
const MOCK = {
  init: { ok: true, version: '0.6.0', catalog: cat, office: { gjuha: lang, kompania: 'ARBS', cmimet: {} }, folder: 'C:/Docs/ARBS',
          project: { emri: 'Banesa', nr: '12', destinimi_kodi: 'BK', bts: 1200, paramasa: {} }, plan: {},
          license: { usable: true, state: 'trial', daysLeft: 9, trialEnd: '02.01.2027', to: '20.11.2027', warn: true, number: 'ARBS-1234', customer: 'Zyra' } },
  modelSummary: { ok: true, stories: [{ index: 0, name: 'Përdhesa' }, { index: -1, name: 'Bodrumi' }], floorsAbove: 3, floorsBelow: 1, netArea: 420, doors: 12, windows: 20, objects: 5,
                  composites: [{ code: 'MJ-001', name: 'MJ-001 Mur', area: 120 }, { code: 'KR-001', name: 'KR-001 Kulm', area: 80 }], unknownComposites: [{ name: 'Muri im', area: 20 }], zones: 14 },
  history: { ok: true, entries: [{ id: 2, kind: 'project', date: '2026-12-24 10:02', author: 'A', reason: 'Të dhënat e projektit', keys: ['bts'] }, { id: 1, kind: 'plan', date: 'x', reason: 'Plani dinamik', keys: [] }, { id: 3, kind: 'boq', date: 'x', reason: 'Zgjidhjet e paramasës', keys: [] }] },
  restoreRevision: { ok: true, kind: 'project', project: { emri: 'X' }, entries: [] },
  setupTemplate: { ok: true, preview: { layers: { create: 40, keep: 8 }, combinations: { create: 10, update: ['a'] }, phases: ['PK'], viewMap: true, layoutBook: true, sheetsMax: 22, deletes: 0 },
                   report: { created: { layers: 40, combinations: 10, views: 12, sheets: 20 }, updated: { layers: 1 }, errors: ['gabim test'] } },
  createComposites: { ok: true, preview: { materials: { create: ['ARBS · Bllok'], update: ['b'], keep: 3 }, composites: { create: ['MJ-001'], update: ['MJ-002'], keep: ['MJ-003'] } }, report: { materials: 3, composites: 2, updated: 1, errors: ['e'] } },
  billOfQuantities: { ok: true, files: ['C:/a/Paramasa.xlsx'], boq: { works: 100000, contingencyRate: 5, contingency: 5000, net: 105000, vatRate: 18, vat: 18900, total: 123900, bts: 1200, perM2: 87.5,
     groups: [{ id: '01', name: 'Punimet përgatitore', total: 5000, lines: [{ code: '01.01', desc: 'Pozicion', qty: 10, unit: 'm²', price: 5, total: 50, source: 'modeli', estimated: true }] }], notes: [] },
     parts: [{ name: 'Blloku B1', bts: 600, net: 50000, total: 59000, perM2: 83 }],
     editor: { groups: [{ id: '01', name: 'Punimet përgatitore', items: [{ code: '01.01', desc: 'Pozicion', unit: 'm²', qty: 10, auto: 10, source: 'nga modeli', price: 5, include: true }] }] } },
  technicalDescription: { ok: true, files: ['C:/a/T01.html'] },
  buildingPhysics: { ok: true, files: ['C:/a/T02.html'] },
  insolation: { ok: true, files: ['C:/a/T03.html'] },
  schedule: { ok: true, files: ['C:/a/S.html'], count: 12 },
  dynamicPlan: { ok: true, start: '2027-03-01', finish: '2027-12-01', workingDays: 180, calendarDays: 275, files: ['C:/a/P.html'],
     holidays: [{ name: 'Dita e Pavarësisë', observed: '2027-02-17', shifted: true, estimated: true }],
     tasks: [{ wbs: '1.1', name: 'Fasada', duration: 10, start: '2027-05-01', finish: '2027-05-14', critical: true }],
     blocks: [{ code: 'B1', name: 'Blloku B1', start: '2027-03-01', finish: '2027-10-01', workingDays: 150 }],
     excluded: [{ id: 'kulmi', name: 'Konstruksioni i kulmit', reason: 'modeli nuk ka kulm të pjerrët' }] },
  structureInfo: { ok: true, blocks: [{ code: 'B1', name: 'Blloku B1', foot: 300, net: 900, entrances: 2, units: 8 }], entrances: 2, unitZones: 8, rooms: 40 },
  units: { ok: true, units: [{ block: 'B1', entrance: 'H1', story: 1, number: '1', kind: 'Banesë', net: 70, rooms: [] }], files: ['C:/a/U.html'] },
  activateLicense: { ok: true, license: { usable: true, state: 'active', daysLeft: 300, to: '20.11.2027' } },
  saveProject: { ok: true, projectInfo: 12 }, saveOffice: { ok: true }, savePrices: { ok: true, count: 3 }, saveBoqSettings: { ok: true }, setLocation: { ok: true },
  setLanguage: { ok: true, menuItems: 80 }, open: { ok: true }, log: { ok: true, path: 'C:/log.txt' },
  projects: { ok: true, projects: [{ path: 'C:/P/Banesa.pln', file: 'Banesa.pln', nr: '12', emri: 'Banesa', destinimi: 'Objekt banimi', date: '2026-12-24 10:00' }, { path: '', file: 'TW', teamwork: true, emri: 'Kompleksi', date: '2026-12-20 09:00' }] },
  officeComposites: { ok: true, composites: [{ code: 'MJ-011', name: 'MJ-011 Mur i zyrës', usage: 'wall', umax: 'mur_jashtem', layers: [{ m: 'EPS-F', d: 120, order: 2 }, { m: 'BLL-QER25', d: 250, core: true, order: 1 }] }],
    summary: [{ code: 'MJ-011', u: 0.27 }], catalog: cat.composites.slice(0, 3).map(function (c) { return { code: c.code, name: c.name, usage: c.usage, umax: 'mur_jashtem', layers: [{ m: 'EPS-F', d: 100 }, { m: 'BLL-QER25', d: 250, core: true }] }; }),
    materials: [{ id: 'EPS-F', name: 'EPS-F', group: 'Termoizolim', lambda: 0.038 }, { id: 'BLL-QER25', name: 'Bllok', group: 'Murature', lambda: 0.2 }] },
  checkComposite: { ok: true, summary: { code: 'MJ-011', u: 0.27, umax: 0.35, compliant: true, thickness: 370, arealMass: 250, glaser: 'Pa kondensim', condensation: false, fRsi: 0.93, mouldOk: true } },
  saveOfficeComposite: { ok: true, composites: [], summary: [], catalog: [] }, deleteOfficeComposite: { ok: true, composites: [], summary: [], catalog: [] },
  insulation: { ok: true, umax: 0.35, umaxLabel: 'Muri i jashtëm', result: { code: 'MJ-001', targetU: 0.3, currentU: 0.32, area: 120, options: [{ material: 'EPS-F', name: 'EPS-F', lambda: 0.038, thickness: 0.12, u: 0.29, volume: 14.4, hasPrice: true, priceM2: 40.4, cost: 4848 }, { material: 'EPS-G', name: 'EPS-G', lambda: 0.031, thickness: 0.1, u: 0.28, volume: 12, hasPrice: false }] } },
  physicsExtras: { ok: true, climate: { thetaI: 20, thetaE: -10 }, phi: 0.5, mould: [{ code: 'MJ-001', name: 'Mur', u: 0.3, fRsi: 0.92, fRsiMin: 0.7, thetaSi: 17.6, ok: true }, { code: 'TH-002', name: 'x', u: 2.1, fRsi: 0.47, fRsiMin: 0.7, thetaSi: 4.2, ok: false }],
    junctions: [{ id: 'W', name: 'Dritare/derë – shpallet (korniza në rrafshin e izolimit)', psi: 0.05 }, { id: 'GF', name: 'Mur i jashtëm – pllakë mbi tokë / bodrum', psi: 0.3 }], defaults: { W: 20, GF: 40 }, lengths: { W: 20, GF: 40 }, psi: {}, bridges: { hTB: 13, envelopeArea: 400, deltaU: 0.033 } },
  teamwork: { ok: true, teamwork: { teamwork: false } },
  graphicStandard: { ok: true, name: 'ARBS Studio – ISO 128', changes: 2, pens: [{ index: 1, use: 'Vija ndihmëse, shrafura, mobilie', now: 0.1, new: 0.13, change: true }, { index: 5, use: 'Mure dhe pllaka në prerje', now: 0.5, new: 0.5, change: false }], changed: 1 },
  favorites: { ok: true, composites: [{ code: 'MJ-001', name: 'MJ-001 Mur', usage: 'wall' }], created: 1, errors: [] },
  standards: { ok: true, verify: 'x', items: [{ kind: 'law', code: 'Ligji Nr. 04/L-110', title: 'për Ndërtim', use: 'Përshkrimi teknik, fazat e dokumentimit, template' }], files: ['C:/a/T08.html'] },
  compliance: { ok: true, files: ['C:/a/T09.html'] },
  materialsSchedule: { ok: true, files: ['C:/a/A26.html'], rows: [{ id: 'EPS-F', name: 'EPS', volume: 1 }] },
  finishes: { ok: true, zones: [{ name: 'Banjo', finish: { floor: 'Pllaka', wall: 'Pllaka', ceiling: 'Lyerje' }, custom: true }] },
  progress: { ok: true, summary: { status: '2027-04-15', planned: 30, actual: 20, late: 1, rows: [{ id: 'a', wbs: '1.1', name: 'Fasada', planned: 50, actual: 20, delay: 2, critical: true }] } },
  checks: { ok: true, rooms: [{ item: '1 Dhoma', value: '10 m²', limit: '≥ 12 m²', ok: false }], stairs: [{ item: 'SH-1 – lartësia e shkallës h', value: '20 cm', limit: '≤ 18 cm', ok: false }], ramps: [], access: [{ item: 'Dyert e brendshme (3)', value: 'të gjitha ≥ 80,0 cm', limit: '≥ 80,0 cm', ok: true, note: 'gjerësia nominale e hapjes' }], rampInput: [] },
  details: { ok: true, details: [{ id: 'D01', name: 'Mur i jashtëm – pllakë ndërkatëshe', svg: '<svg width="10" height="10"></svg>' }], all: 9 },
  qaqc: { ok: true, issues: [{ id: 'Q001', severity: 'error', category: 'geometry', element: 'Mur W1 / W2', location: 'Përdhesa', message: 'Mure të dyfishta në të njëjtin vend: sasitë dhe kostot dyfishohen.', fix: 'Fshini njërin nga muret.' }, { id: 'Q002', severity: 'warning', category: 'bim', element: 'Zona 1', location: 'x', message: 'Zona nuk ka numër.', fix: 'Numërojini zonat (Zone › Numri).' }] },
  exportDocs: { ok: true, files: ['C:/a/T01.pdf'], errors: [] }, exportSettings: { ok: true, formats: ['pdf'] },
  compositeThickness: { ok: true, changed: 1, trashesite: { 'MJ-001': [5, 5, 150, 250, 20] }, composites: cat.composites },
  permitForm: { ok: true, form: { id: 'kushte', ref: PERMITS.forms[0].ref, note: PERMITS.note, sections: PERMITS.forms[0].sections.map(function (x) { return { title: x.title, fields: x.fields.map(function (f) { return Object.assign({ value: '', auto: '', type: 'text' }, f); }) }; }) }, formularet: {}, files: ['C:/a/L01.docx'] },
  designers: { ok: true, designers: PERMITS.roles.map(function (r) { return Object.assign({ emri: '', titulli: '', licenca: '' }, r); }), projektuesit_roleve: {}, files: ['C:/a/L10.docx'] },
  titleBlock: { ok: true, info: [{ name: 'A3 horizontale', w: 420, h: 297, exists: true }, { name: 'A1 horizontale', w: 841, h: 594, exists: false }], report: { masters: 2, errors: [] } },
  profiles: { ok: true, profiles: DATA('profiles.json').profiles.map(function (p, i) { return Object.assign({ exists: i === 0 }, p); }), report: { profiles: 7, errors: [] } },
  aiContext: { ok: true, context: {} }, viewImage: { ok: false, error: 'x' }
};
(async () => {
  const b = await chromium.launch();
  const miss = {};
  const errs = [];
  const visit = async (pending, act) => {
    const pg = await b.newPage({ viewport: { width: 430, height: 900 } });
    pg.on('pageerror', e => errs.push(pending + ': ' + e.message));
    await pg.addInitScript(([MOCK, pending]) => {
      window.ARBSMock = function (cmd, req) {
        if (cmd === 'pending') { const p = pending; pending = ''; return { ok: true, section: p, auto: false }; }
        if (cmd === 'license' && req && req.fail) return { ok: false, error: 'x' };
        return JSON.parse(JSON.stringify(MOCK[cmd] || { ok: true }));
      };
    }, [MOCK, pending]);
    await pg.goto(PALETTE);
    await pg.waitForTimeout(500);
    if (act) { try { await act(pg); } catch (e) { errs.push(pending + ' act: ' + e.message.split('\n')[0]); } }
    const m = await pg.evaluate(() => window.ARBS_L10N.miss);
    for (const k in m) miss[k] = (miss[k] || 0) + m[k];
    await pg.close();
  };
  const sections = ['profile', 'template', 'composites', 'techdesc', 'boq', 'physics', 'insolation', 'schedules', 'plan', 'modules', 'history', 'settings', 'about', 'license', 'projects', 'compedit', 'insulation', 'graphics', 'favorites', 'standards', 'dims', 'details', 'qaqc', 'ai', 'aicfg', 'exportdocs', 'permits', 'designers', 'titleblock', 'profiles'];
  const groups = cat.menu;
  const actions = [];
  groups.forEach(g => g.items.forEach((it, i) => { if (it.name !== '-') actions.push(it.action === 'planned' ? 'planned:' + g.code + ':' + (i + 1) : it.action); }));
  for (const s of sections.concat(actions)) await visit(s);
  // klikime ne cdo buton te cdo seksioni (nje nga nje)
  for (const s of sections) {
    const pg0 = await b.newPage();
    await pg0.addInitScript(([MOCK, s]) => { window.ARBSMock = function (cmd) { if (cmd === 'pending') return { ok: true, section: s }; return JSON.parse(JSON.stringify(MOCK[cmd] || { ok: true })); }; }, [MOCK, s]);
    await pg0.goto(PALETTE); await pg0.waitForTimeout(400);
    const n = await pg0.$$eval('#main button, #main summary, #main .comp h3, #main [data-mg], #main input[type=checkbox], #main a[data-ced], #main a[data-lup]', e => e.length);
    await pg0.close();
    for (let i = 0; i < n; ++i) {
      for (const ok of [false, true]) {
        await visit(s, async pg => {
          const el = (await pg.$$('#main button, #main summary, #main .comp h3, #main [data-mg], #main input[type=checkbox], #main a[data-ced], #main a[data-lup]'))[i];
          if (!el) return;
          await el.click({ timeout: 1000 }).catch(() => {});
          await pg.waitForTimeout(250);
          if (await pg.$('#dlg')) { await pg.click(ok ? '#dlgOk' : '#dlgNo', { timeout: 1000 }).catch(() => {}); await pg.waitForTimeout(200); }
          // klikime te dyta ne rezultate (p.sh. grupet e paramases)
          const more = await pg.$$('#main .bqg, #main details summary');
          for (const x of more.slice(0, 3)) await x.click({ timeout: 500 }).catch(() => {});
        });
        if (!ok) { /* vetem nje here kur s'ka dialog */ }
      }
    }
  }
  // largo te dhenat (katalogu, modeli prove): nuk jane tekste te nderfaqes
  const tmpl = function (t) { let i = 0; return t.replace(/\s+/g, ' ').trim().replace(/\d+(?:[.,]\d+)*/g, function () { return '{' + (i++) + '}'; }); };
  const data = new Set();
  const walk = function (v) { if (typeof v === 'string') data.add(tmpl(v)); else if (v && typeof v === 'object') Object.values(v).forEach(walk); };
  ['composites', 'prices', 'layers', 'combinations', 'cities'].forEach(function (k) { walk(cat[k]); });
  (cat.phases || []).forEach(function (p) { walk((p.sheets || []).map(function (s) { return s.name; })); });
  walk(MOCK);
  // tekste pa fjale per t'u perkthyer, ose emra qe mbeten ne shqip (zonat «Blloku B1», kontaktet)
  ['U {0}', 'U {0} ≤ {1}', '{0} cm', '{0} m²', 'v{0}', '× {0}', '€/m²', 'max', 'auto', 'Mob: +{0}', 'service@arbsstudio.com',
   'ARBS Studio · service@arbsstudio.com · Mob: +{0}', '«Banesa»', '«Blloku B{0}»', '«Hyrja H{0}»'].forEach(function (k) { data.add(k); });
  const out = {};
  Object.keys(miss).sort().forEach(function (k) { if (!data.has(k) && !/^[IVX]+\. /.test(k)) out[k] = miss[k]; });
  fs.writeFileSync(outFile, JSON.stringify(out, null, 1));
  console.log(lang + ': tekste pa perkthim:', Object.keys(out).length, '(' + outFile + ')', 'gabime JS:', errs.length);
  errs.slice(0, 10).forEach(e => console.log('  ', e));
  await b.close();
})();
