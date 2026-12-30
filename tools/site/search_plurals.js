// A search that does not mind the plurals, in both languages. The search of
// Material, lunr, already finds what starts with the words of the query, plurals
// included, so a plural is cut down to its singular, if the guides use it:
// histograms, histogram; matches, match; frequencies, frequenc(y); píxeles,
// píxel; matrices, matri(x) and matri(z). The shortest ones stay as they are:
// "ejes" would also find "ejemplo". hooks.py adds this file after that search.
(() => {
  let words = new Set();                     // the words of the index

  const { build } = lunr.Builder.prototype;
  lunr.Builder.prototype.build = function () {
    words = new Set(Object.keys(this.invertedIndex));
    return build.call(this);
  };

  const singular = (word) => {
    const cut = (n) => word.slice(0, -n);
    if (word.length > 4 && words.has(cut(1))) return cut(1);
    if (word.length > 5 && word.endsWith('es') && words.has(cut(2))) return cut(2);
    if (word.length > 6 && word.endsWith('ies') && words.has(`${cut(3)}y`)) return cut(3);
    if (word.length > 6 && word.endsWith('ces') && (words.has(`${cut(3)}z`) || words.has(`${cut(3)}x`))) return cut(3);
    return word;
  };

  const { run } = lunr.QueryLexer.prototype;
  lunr.QueryLexer.prototype.run = function () {
    // Material ends with an asterisk each word that may go on
    this.str = this.str.replace(/[a-z]+s(?=\*)/gi, (word) => singular(word.toLowerCase()));
    run.call(this);
  };
})();
