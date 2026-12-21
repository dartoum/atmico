// Taalkeuze onthouden (voor de doorstuurpagina /) en het huidige sectie-anker
// vasthouden bij wisselen tussen Nederlands en Engels.
(function () {
  const LANG_KEY = 'atmico-taal'; // ook in index.html (keuzescherm)
  const EN = document.documentElement.lang.startsWith('en');
  const langSwitch = document.getElementById('lang-switch');

  try { localStorage.setItem(LANG_KEY, EN ? 'en' : 'nl'); } catch (e) { /* privémodus */ }

  function syncLangSwitch() {
    if (!langSwitch) return;
    const target = new URL(langSwitch.getAttribute('href').split('#')[0], location.href);
    target.hash = location.hash;
    langSwitch.href = target.href;
  }

  window.addEventListener('hashchange', syncLangSwitch);
  syncLangSwitch();
})();
