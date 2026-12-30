// The formulas of a page, which the guides write between $ as GitHub reads them
// and MkDocs leaves in .arithmatex. KaTeX is only downloaded if there is any.
const KATEX = 'https://cdn.jsdelivr.net/npm/katex@0.19.5/dist/';

const formulas = document.querySelectorAll('.arithmatex');
if (formulas.length) {
  const style = document.createElement('link');
  style.rel = 'stylesheet';
  style.href = KATEX + 'katex.min.css';
  document.head.appendChild(style);
  const { default: katex } = await import(KATEX + 'katex.mjs');
  for (const formula of formulas) {
    const text = formula.textContent;           // \(...\), or \[...\] on its own line
    katex.render(text.slice(2, -2), formula, { displayMode: text.startsWith('\\['), throwOnError: false });
  }
}
