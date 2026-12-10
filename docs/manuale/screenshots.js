// FCP NASTRO - immagini dei manuali (shots/nastro-<nome>-<lingua>.jpg) dal pannello vero (ui/index.html), con il
// segnale di prova che il pannello genera da solo quando gira fuori dal plugin.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
// Uso (dalla cartella NASTRO), una lingua per avvio:
//   NASTRO_LANGS=it ../VIXER/FCP-VIXER-app/node_modules/electron/dist/Electron.app/Contents/MacOS/Electron docs/manuale/screenshots.js
//   NASTRO_SHOTS=window,stereo,... per rifarne solo alcune (predefinito: tutte)
const { app, BrowserWindow } = require('electron');
const path = require('path'), fs = require('fs');
const out = path.join(__dirname, 'shots');
const LANGS = (process.env.NASTRO_LANGS || 'it').split(',');
const SHOTS = (process.env.NASTRO_SHOTS || 'window,stereo,wave,sono,machines,presets,io,gr,small,help,email,support,about').split(',');
const preset = n => `loadPreset(allPresets().find(p => p.name === ${JSON.stringify(n)}));`;
const STATE = {
  window: preset('Vocal tape'),
  stereo: preset('Glue on the mix') + "SCOPE.setView('stereo');",
  wave: preset('Glue on the mix') + "SCOPE.setView('wave');",
  sono: preset('Drum bus tape') + "SCOPE.setView('sono');",
  machines: preset('Glue on the mix') + "document.querySelector('.mname').click();",
  presets: preset('Glue on the mix') + "document.getElementById('presetName').click(); const f = document.querySelector('.menu .mi.fc'); f && f.dispatchEvent(new MouseEvent('mouseenter'));",
  io: "H._emit({type:'layout', key:'5.1', channels:6, inOrder:'film', outOrder:'smpte'}); document.getElementById('ioBtn').click();",
  gr: preset('Kick and snare thump') + "UI.vu='gr'; refreshVuSel(); DECK.dirty=true;",
  small: preset('Mix bus glue + comp') + "UI.scope=false; applyScopeUi();",
  help: preset('Glue on the mix') + "showHelp('drive');",
  email: "showEmailGate();",
  support: "window.__nagShot = showNag();",
  about: "showAbout();",
};
const ui = 'file://' + path.join(__dirname, '..', '..', 'ui', 'index.html');
const wait = ms => new Promise(r => setTimeout(r, ms));
app.on('window-all-closed', () => {});
app.whenReady().then(async () => {
  fs.mkdirSync(out, { recursive: true });
  for (const lang of LANGS) {
    const w = new BrowserWindow({ width: 1116, height: 958, useContentSize: true, show: false, backgroundColor: '#141414' });
    await w.loadURL(ui);
    await w.webContents.executeJavaScript(`localStorage.setItem('nastro.email','demo@example.com'); localStorage.setItem('nastro.lang','${lang}'); sessionStorage.setItem('nastro.nag','1'); void 0`);
    await new Promise(r => { w.webContents.once('did-finish-load', r); w.webContents.reload(); });
    await wait(15000);  // lo spettrogramma (60 s) si riempie un po'
    for (const sh of SHOTS) {
      w.setContentSize(1116, sh === 'small' ? 766 : 958); await wait(400);
      await w.webContents.executeJavaScript(STATE[sh] + ' void 0');
      await wait(sh === 'support' ? 2600 : 3800);
      const img = await w.webContents.capturePage();
      fs.writeFileSync(path.join(out, `nastro-${sh}-${lang}.jpg`), img.toJPEG(88));
      console.log('shot', sh, lang);
      await w.webContents.executeJavaScript("closeMenus(); showHelp(null); document.querySelectorAll('.ovl').forEach(o => o.remove()); SCOPE.setView('spectro'); UI.scope=true; UI.vu='tape'; refreshVuSel(); DECK.dirty=true; H._emit({type:'layout', key:'stereo', channels:2, inOrder:'smpte', outOrder:'smpte'}); applyScopeUi(); void 0");
    }
    await w.webContents.executeJavaScript('localStorage.clear(); sessionStorage.clear(); void 0');
    w.destroy();
  }
  app.quit();
});
