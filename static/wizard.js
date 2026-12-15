// Wizard: één stap per scherm, de stap staat in de URL (#stap-3), zodat je op een
// ander apparaat verder kunt en de terugknop van de browser werkt.
// Zonder JavaScript staan alle stappen gewoon onder elkaar.
(function () {
  const TOTAL = 5;
  const STORAGE_KEY = 'mhi-ac-voorwaarden';
  const AGREEMENT_VERSION = '3'; // 3: garantie- en helpdeskvinkje eruit (2026-12-15)
  const LANG_KEY = 'open-airco-taal'; // ook in index.html (keuzescherm)
  // Tweetalig: index.html (nl) en en/index.html (en) delen dit script.
  const EN = document.documentElement.lang.startsWith('en');
  const T = EN ? {
    step: (n, total) => `Step ${n} of ${total}`,
    acceptFirst: 'Accept the terms first. Then you can continue.',
    missing: (total, n) => `Tick all ${total} items to continue. Not ticked yet: ${n}.`,
  } : {
    step: (n, total) => `Stap ${n} van ${total}`,
    acceptFirst: 'Accepteer eerst de voorwaarden. Daarna kun je verder.',
    missing: (total, n) => `Vink alle ${total} punten aan om verder te gaan. Nog niet aangevinkt: ${n}.`,
  };

  const steps = Array.from(document.querySelectorAll('.step'));
  // Ankers weghalen: anders springt de browser bij #stap-3 voorbij de voortgang.
  // Zonder JavaScript blijven de ankers gewoon werken.
  steps.forEach((s) => { s.dataset.id = s.id; s.removeAttribute('id'); });
  const byId = (id) => steps.find((s) => s.dataset.id === id);
  const progress = document.getElementById('progress');
  const progressLabel = document.getElementById('progress-label');
  const progressItems = Array.from(document.querySelectorAll('.progress-track li'));
  const boxes = Array.from(document.querySelectorAll('#agreements input[type="checkbox"]'));
  const errorBox = document.getElementById('agreements-error');
  const nextFromAgreements = document.getElementById('agreements-next');
  const handoffUrl = document.getElementById('handoff-url');

  function accepted() {
    try { return localStorage.getItem(STORAGE_KEY) === AGREEMENT_VERSION; } catch (e) { return false; }
  }
  function remember() {
    try { localStorage.setItem(STORAGE_KEY, AGREEMENT_VERSION); } catch (e) { /* privémodus: alleen deze sessie */ }
  }

  function stepFromHash() {
    const id = decodeURIComponent(location.hash.slice(1));
    return byId(id) || steps[0];
  }

  function show(step, moveFocus) {
    // Wifi instellen kan pas na het accepteren van de voorwaarden.
    if (step.dataset.id === 'stap-2' && !accepted()) {
      history.replaceState(null, '', '#stap-1');
      step = byId('stap-1');
      showErrors(T.acceptFirst);
    }

    steps.forEach((s) => s.classList.toggle('is-current', s === step));

    const n = Number(step.dataset.step);
    progress.hidden = n === 0;
    progressLabel.textContent = T.step(n, TOTAL);
    progressItems.forEach((li, i) => {
      li.dataset.state = i + 1 < n ? 'done' : i + 1 === n ? 'current' : 'todo';
    });
    document.title = `${step.querySelector('.step-title').textContent} – ${EN ? 'MHI air conditioner' : 'MHI airco'}`;

    if (moveFocus) {
      window.scrollTo(0, 0);
      step.querySelector('.step-title').focus();
    }
  }

  function showErrors(message) {
    const missing = boxes.filter((b) => !b.checked);
    boxes.forEach((b) => {
      const invalid = !b.checked;
      b.closest('.agreement').dataset.invalid = String(invalid);
      b.setAttribute('aria-invalid', String(invalid));
    });
    errorBox.textContent = message || T.missing(boxes.length, missing.length);
  }

  function clearError(box) {
    box.closest('.agreement').dataset.invalid = 'false';
    box.removeAttribute('aria-invalid');
    const missing = boxes.filter((b) => !b.checked).length;
    if (missing === 0) errorBox.textContent = '';
    else if (errorBox.textContent) {
      errorBox.textContent = T.missing(boxes.length, missing);
    }
  }

  // Voorwaarden: knop blijft klikbaar; bij ontbrekende vinkjes uitleg bij het vinkje zelf.
  if (accepted()) boxes.forEach((b) => { b.checked = true; });
  boxes.forEach((b) => b.addEventListener('change', () => { if (b.checked) clearError(b); }));
  nextFromAgreements.addEventListener('click', (event) => {
    if (boxes.every((b) => b.checked)) {
      remember();
      return; // de link gaat naar #stap-2
    }
    event.preventDefault();
    showErrors();
    const firstMissing = boxes.find((b) => !b.checked);
    errorBox.focus();
    firstMissing.scrollIntoView({ block: 'center' });
  });

  // Taalkeuze houdt de stap vast: #stap-3 in het Nederlands is #stap-3 in het Engels.
  const langSwitch = document.getElementById('lang-switch');
  // Gekozen taal onthouden; het keuzescherm (/) stuurt je daarna meteen door.
  try { localStorage.setItem(LANG_KEY, EN ? 'en' : 'nl'); } catch (e) { /* privémodus */ }
  function syncLangSwitch() {
    if (!langSwitch) return;
    const target = new URL(langSwitch.getAttribute('href').split('#')[0], location.href);
    target.hash = location.hash;
    langSwitch.href = target.href;
  }
  window.addEventListener('hashchange', syncLangSwitch);
  syncLangSwitch();

  // Adres om op de telefoon verder te gaan.
  if (handoffUrl) {
    const url = new URL(location.href);
    url.hash = 'stap-3';
    handoffUrl.textContent = url.host + url.pathname.replace(/\/index\.html$/, '/') + url.hash;
  }

  // Waarschuwing op start en stap 1 als deze browser geen Web Serial ondersteunt (bijv. Safari/telefoon).
  if (!('serial' in navigator)) {
    document.querySelectorAll('[data-serial-warning]').forEach((el) => { el.hidden = false; });
  }

  window.addEventListener('hashchange', () => show(stepFromHash(), true));
  show(stepFromHash(), false);
  window.scrollTo(0, 0);
})();
