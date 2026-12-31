// What all the demos share: languages, controls, OpenCV and its random numbers.

export const OPENCV = 'https://cdn.jsdelivr.net/npm/@techstark/opencv-js@4.10.0-release.1/dist/opencv.js';
export const ES = document.documentElement.lang.startsWith('es');
export const say = (en, es) => (ES ? es : en);
export const asset = (name) => new URL('demos/' + name, import.meta.url).href;

export function el(tag, props = {}, ...children) {
  const node = Object.assign(document.createElement(tag), props);
  node.append(...children);
  return node;
}

// --- Controls, shared by all the demos ---------------------------------------

// Each control: {id, label, value, min, max, step}, {id, label, value, options}
// or {id, label, grid}, a mask of numbers to type. The label is HTML, for the
// subscripts. onChange(values, id) gets the control that moved, or null after a
// reset; `inputs` has a set() for each one.
export function buildControls(controls, onChange) {
  const values = {};
  const inputs = {};
  const box = el('div', { className: 'cv-controls' });
  for (const c of controls) {
    const out = el('output');
    let input;
    let set;
    if (c.grid) {
      const cells = c.grid.map((x, i) => el('input', { type: 'number', step: 'any', value: x,
        ariaLabel: say(`Row ${Math.floor(i / 3) + 1}, column ${i % 3 + 1}`, `Fila ${Math.floor(i / 3) + 1}, columna ${i % 3 + 1}`) }));
      input = el('fieldset', { className: 'cv-grid' }, ...cells);
      set = (value) => { values[c.id] = [...value]; cells.forEach((cell, i) => { cell.value = value[i]; }); };
      input.addEventListener('input', () => { values[c.id] = cells.map((cell) => Number(cell.value) || 0); onChange(values, c.id); });
    } else {
      if (c.options) {
        input = el('select');
        c.options.forEach((name, i) => input.append(el('option', { value: i, textContent: name })));
      } else {
        input = el('input', { type: 'range', min: c.min, max: c.max, step: c.step ?? 1 });
      }
      set = (value) => {
        values[c.id] = value;
        input.value = value;
        if (!c.options) out.textContent = c.show ? c.show(value) : number(value, (String(value).split('.')[1] ?? '').length);
      };
      input.addEventListener('input', () => { set(Number(input.value)); onChange(values, c.id); });
    }
    input.dataset.id = c.id;
    set(c.grid ?? c.value);
    inputs[c.id] = { input, set, control: c };
    box.append(el(c.grid ? 'div' : 'label', { className: c.grid ? 'cv-field' : '' }, el('span', { innerHTML: c.label }, ' ', out), input));
  }
  const reset = el('button', {
    type: 'button', className: 'cv-reset',
    textContent: say("Back to the example's values", 'Volver a los valores del ejemplo'),
  });
  reset.addEventListener('click', () => {
    for (const { set, control } of Object.values(inputs)) set(control.grid ?? control.value);
    onChange(values, null);
  });
  box.append(reset);
  return { box, values, inputs };
}

// --- 2D: OpenCV in the browser -------------------------------------------------

let opencvPromise = null;

export function loadOpenCV() {
  opencvPromise ??= new Promise((resolve, reject) => {
    const script = el('script', { src: OPENCV, async: true });
    script.onerror = () => { opencvPromise = null; reject(new Error('opencv.js')); };
    script.onload = async () => {
      let cv = window.cv;
      if (cv instanceof Promise) cv = await cv;
      // Wrapped in an object: the module has a then() of its own in some
      // builds, and a promise resolved with it would never settle.
      if (cv.Mat) resolve({ cv });
      else cv.onRuntimeInitialized = () => resolve({ cv });
    };
    document.head.append(script);
  });
  return opencvPromise;
}

export const SHAPES = say(['Rectangle', 'Cross', 'Ellipse'], ['Rectángulo', 'Cruz', 'Elipse']);
export const number = (x, digits) => { const text = x.toFixed(digits).replace('-', '−'); return ES ? text.replace('.', ',') : text; };

// A structuring element of side 2n + 1, as the sliders of chapter 11 build it
export function element(cv, shape, n) {
  const side = 2 * n + 1;
  return cv.getStructuringElement([cv.MORPH_RECT, cv.MORPH_CROSS, cv.MORPH_ELLIPSE][shape],
    new cv.Size(side, side), new cv.Point(n, n));
}

// Runs one operation on the V channel of an image, leaving its hue alone
export function onValueChannel(cv, rgb, dst, operation) {
  const planes = new cv.MatVector();
  cv.cvtColor(rgb, dst, cv.COLOR_RGB2HSV);
  cv.split(dst, planes);
  const value = planes.get(2);
  operation(value);
  planes.set(2, value);
  cv.merge(planes, dst);
  cv.cvtColor(dst, dst, cv.COLOR_HSV2RGB);
  value.delete();
  planes.delete();
}

// Copies one channel: this build lacks cv::extractChannel
export function extractChannel(cv, src, dst, i) {
  const planes = new cv.MatVector();
  cv.split(src, planes);
  const plane = planes.get(i);
  plane.copyTo(dst);
  plane.delete();
  planes.delete();
}

// Percentage of pixels that are not zero
export const share = (cv, mask) => (100 * cv.countNonZero(mask)) / (mask.rows * mask.cols);

export const RED = [255, 0, 0, 255];
export const GREEN = [0, 255, 0, 255];

// The matrices of one operation, freed all at once
export function scope(cv) {
  const made = [];
  const keep = (x) => { made.push(x); return x; };
  return { keep, mat: (...args) => keep(new cv.Mat(...args)), free: () => made.forEach((x) => x.delete()) };
}

// cv::RNG, so that a demo starts from the very random numbers of its example.
// The state has 64 bits, kept in two halves: a product of JavaScript is only
// exact up to 2^53
const [FACTOR, TWO16, TWO32] = [4164903690, 2 ** 16, 2 ** 32];
let ziggurat = null;

export class RNG {
  constructor(seed) { this.low = seed >>> 0; this.high = 0; }

  next() {
    const product = (this.low >>> 16) * FACTOR;
    const sum = (this.low & 0xffff) * FACTOR + this.high + (product % TWO16) * TWO16;
    this.low = sum % TWO32;
    this.high = Math.floor(product / TWO16) + Math.floor(sum / TWO32);
    return this.low;
  }

  uniform(from, to) { return from + (this.next() % (to - from)); }

  // Standard normal, by the ziggurat method: cv::randn and RNG::gaussian
  normal() {
    ziggurat ??= zigguratTables();
    const { k, w, f } = ziggurat;
    const [r, unit] = [3.442620, 2.3283064365386963e-10];
    for (;;) {
      const h = this.low | 0;
      this.next();
      const i = h & 127;
      const x = Math.fround(h * w[i]);
      if (Math.abs(h) < k[i]) return x;
      if (i === 0) {
        let tail, y;
        do {
          tail = Math.fround(this.low * unit);
          this.next();
          y = Math.fround(this.low * unit);
          this.next();
          tail = Math.fround(-Math.log(tail + 1.17549435e-38) * 0.2904764);
          y = Math.fround(-Math.log(y + 1.17549435e-38));
        } while (y + y < tail * tail);
        return h > 0 ? r + tail : -r - tail;
      }
      const y = Math.fround(this.low * unit);
      this.next();
      if (f[i] + y * (f[i - 1] - f[i]) < Math.exp(-0.5 * x * x)) return x;
    }
  }
}

function zigguratTables() {
  const [k, w, f] = [new Uint32Array(128), new Float32Array(128), new Float32Array(128)];
  const [m, v] = [2147483648, 9.91256303526217e-3];
  let d = 3.442619855899;
  let t = d;
  const q = v / Math.exp(-0.5 * d * d);
  k[0] = (d / q) * m;
  w[0] = q / m;
  w[127] = d / m;
  f[0] = 1;
  f[127] = Math.exp(-0.5 * d * d);
  for (let i = 126; i >= 1; i--) {
    d = Math.sqrt(-2 * Math.log(v / d + Math.exp(-0.5 * d * d)));
    k[i + 1] = (d / t) * m;
    t = d;
    f[i] = Math.exp(-0.5 * d * d);
    w[i] = d / m;
  }
  return { k, w, f };
}
