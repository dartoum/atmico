// Licht/donker-knop rechtsonder. Standaard volgt de pagina het systeem; een keuze met de
// knop wordt onthouden (localStorage, alleen in je eigen browser). Het attribuut
// data-theme wordt al in de <head> gezet, zodat de pagina niet eerst in de verkeerde
// kleur flitst. De iconen zijn vaste SVG (geen invoer van buiten).
(function () {
  const KEY = 'open-airco-thema';
  const root = document.documentElement;
  const EN = root.lang.startsWith('en');
  const media = window.matchMedia('(prefers-color-scheme: dark)');
  const SUN = '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/></svg>';
  const MOON = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M20.5 14.1A8.5 8.5 0 1 1 9.9 3.5a6.6 6.6 0 0 0 10.6 10.6z"/></svg>';

  const isDark = () => (root.dataset.theme || (media.matches ? 'dark' : 'light')) === 'dark';

  const button = document.createElement('button');
  button.type = 'button';
  button.className = 'theme-toggle';

  function render() {
    const dark = isDark();
    // Het icoon toont waar je naartoe gaat: maan in licht, zon in donker.
    button.innerHTML = dark ? SUN : MOON;
    const label = dark
      ? (EN ? 'Switch to light mode' : 'Lichte modus')
      : (EN ? 'Switch to dark mode' : 'Donkere modus');
    button.setAttribute('aria-label', label);
    button.title = label;
  }

  button.addEventListener('click', () => {
    const next = isDark() ? 'light' : 'dark';
    root.dataset.theme = next;
    try { localStorage.setItem(KEY, next); } catch (e) { /* privémodus */ }
    render();
  });
  media.addEventListener('change', render);

  render();
  document.body.appendChild(button);
})();
