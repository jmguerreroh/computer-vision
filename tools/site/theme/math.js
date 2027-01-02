// The formulas of a page, which the guides write between $ as GitHub reads them
// and MkDocs leaves in .arithmatex. KaTeX is only downloaded if there is any.
const KATEX = new URL('vendor/katex/dist/', import.meta.url).href;   // brought by vendor.py

let loading;
function loadKatex() {
  loading ??= (() => {
    const style = document.createElement('link');
    style.rel = 'stylesheet';
    style.href = KATEX + 'katex.min.css';
    document.head.appendChild(style);
    return import(KATEX + 'katex.mjs').then((module) => module.default);
  })();
  return loading;
}

async function draw(formulas) {
  if (!formulas.length) return;
  const katex = await loadKatex();
  for (const formula of formulas) {
    if (formula.dataset.drawn) continue;
    formula.dataset.drawn = 'yes';
    const text = formula.textContent;           // \(...\), or \[...\] on its own line
    katex.render(text.slice(2, -2), formula, { displayMode: text.startsWith('\\['), throwOnError: false });
  }
}

// The results of the search, which quote the pages, are written as one types
const results = document.querySelector('.md-search-result__list');
if (results) {
  new MutationObserver(() => draw(results.querySelectorAll('.arithmatex:not([data-drawn])')))
    .observe(results, { childList: true, subtree: true });
}

await draw(document.querySelectorAll('.md-content .arithmatex'));
