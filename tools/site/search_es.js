// A search in Spanish that does not mind the accents or the plurals: "camaras"
// finds "cámara". The search of Material, lunr, has no option for it, so hooks.py
// adds this file after the Spanish support of lunr, which only the Spanish pages
// load. Both the words of the index and those of the query lose their accents
// (and the ñ its tilde); what the results show does not change.
(() => {
  const plain = (text) => text.normalize('NFD').replace(/[\u0300-\u036f]/g, '');
  const written = new Map();                 // a word without accents -> as the guides write it

  const words = new Set();                   // the same words, without the punctuation around them

  // The search already finds what starts with the words of the query, plurals
  // included. So a plural is cut down to its singular, if the guides use it:
  // histogramas, histograma; pixeles, pixel; matrices, matri(z). The shortest
  // ones stay as they are: "ejes" would also find "ejemplo".
  const singular = (word) => {
    if (word.length > 4 && words.has(word.slice(0, -1))) return word.slice(0, -1);
    if (word.length > 5 && word.endsWith('es') && words.has(word.slice(0, -2))) return word.slice(0, -2);
    if (word.length > 6 && word.endsWith('ces') && words.has(`${word.slice(0, -3)}z`)) return word.slice(0, -3);
    return word;
  };

  const fold = (token) => token.update((word) => {
    const key = plain(word);
    words.add(key.replace(/^[^a-z0-9]+|[^a-z0-9]+$/g, ''));
    if (!written.has(key)) written.set(key, word);
    return key;
  });
  lunr.Pipeline.registerFunction(fold, 'fold-es');

  const spanish = lunr.es;
  lunr.es = Object.assign(function () {
    spanish.apply(this);
    this.pipeline.add(fold);                 // after the stop words, which have accents
  }, spanish);

  const { run } = lunr.QueryLexer.prototype;
  lunr.QueryLexer.prototype.run = function () {
    // Material ends with an asterisk each word that may go on
    this.str = plain(this.str).replace(/[a-z]+s(?=\*)/gi, (word) => singular(word.toLowerCase()));
    run.call(this);
  };

  // The word suggested in the search box comes from the index: give its accents back
  const post = self.postMessage.bind(self);
  self.postMessage = (message) => {
    const { data } = message;
    if (data?.suggest) data.suggest = data.suggest.map((word) => written.get(word) ?? word);
    post(message);
  };
})();
