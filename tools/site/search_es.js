// A search in Spanish that does not mind the accents: "camara" finds "cámara",
// and "cámara", "camara". The search of Material, lunr, has no option for it, so
// hooks.py adds this file after the Spanish support of lunr, which only the
// Spanish pages load. Both the words of the index and those of the query lose
// their accents (and the ñ its tilde); what the results show does not change.
(() => {
  const plain = (text) => text.normalize('NFD').replace(/[\u0300-\u036f]/g, '');
  const written = new Map();                 // a word without accents -> as the guides write it

  const fold = (token) => token.update((word) => {
    const key = plain(word);
    if (!written.has(key)) written.set(key, word);
    return key;
  });
  lunr.Pipeline.registerFunction(fold, 'fold-es');

  const spanish = lunr.es;
  lunr.es = Object.assign(function () {
    spanish.apply(this);
    this.pipeline.add(fold);                 // after the stop words, which have accents
  }, spanish);

  // "de" is not in the index, but the search also takes it for the start of a word,
  // so "detección de bordes" would find every page with "descriptor" or "desde"
  const SMALL = /(^|\s)\+?(?:al?|con|del?|el|en|las?|los?|para|por|una?|y)\*?(?=\s|$)/gi;

  const { run } = lunr.QueryLexer.prototype;   // the one of search_plurals.js
  lunr.QueryLexer.prototype.run = function () {
    this.str = plain(this.str);
    const rest = this.str.replace(SMALL, '$1');
    if (rest.trim()) this.str = rest;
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
