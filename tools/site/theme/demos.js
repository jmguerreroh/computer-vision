// The interactive demos of the guides. build_site.py leaves an empty
// <div class="cv-demo" data-demo="..."> in each example that has one, and
// this module fills it.
//
// The 2D demos call the same OpenCV functions as the C++ example, through the
// WebAssembly build of OpenCV (2.4 MB), which is only fetched when the reader
// presses the button. The 3D ones draw the example's own clouds with three.js
// when they scroll into view.

const OPENCV = 'https://cdn.jsdelivr.net/npm/@techstark/opencv-js@4.10.0-release.1/dist/opencv.js';
const ES = document.documentElement.lang.startsWith('es');
const say = (en, es) => (ES ? es : en);
const asset = (name) => new URL('demos/' + name, import.meta.url).href;

function el(tag, props = {}, ...children) {
  const node = Object.assign(document.createElement(tag), props);
  node.append(...children);
  return node;
}

// --- Controls, shared by all the demos ---------------------------------------

// Each control: {id, label, value, min, max, step} or {id, label, value, options}
function buildControls(controls, onChange) {
  const values = {};
  const inputs = {};
  const box = el('div', { className: 'cv-controls' });
  for (const c of controls) {
    values[c.id] = c.value;
    const out = el('output', { textContent: c.options ? '' : c.value });
    let input;
    if (c.options) {
      input = el('select');
      c.options.forEach((name, i) => input.append(el('option', { value: i, textContent: name })));
    } else {
      input = el('input', { type: 'range', min: c.min, max: c.max, step: c.step ?? 1 });
    }
    input.dataset.id = c.id;
    input.value = c.value;
    input.addEventListener('input', () => {
      values[c.id] = Number(input.value);
      if (!c.options) out.textContent = input.value;
      onChange(values);
    });
    inputs[c.id] = { input, out, control: c };
    box.append(el('label', {}, el('span', {}, c.label, ' ', out), input));
  }
  const reset = el('button', {
    type: 'button', className: 'cv-reset',
    textContent: say("Back to the example's values", 'Volver a los valores del ejemplo'),
  });
  reset.addEventListener('click', () => {
    for (const { input, out, control } of Object.values(inputs)) {
      input.value = control.value;
      values[control.id] = control.value;
      if (!control.options) out.textContent = control.value;
    }
    onChange(values);
  });
  box.append(reset);
  return { box, values, inputs };
}

// --- 2D: OpenCV in the browser -------------------------------------------------

let opencvPromise = null;

function loadOpenCV() {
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

const SHAPES = say(['Rectangle', 'Cross', 'Ellipse'], ['Rectángulo', 'Cruz', 'Elipse']);
const number = (x, digits) => (ES ? x.toFixed(digits).replace('.', ',') : x.toFixed(digits));

// A structuring element of side 2n + 1, as the sliders of chapter 11 build it
function element(cv, shape, n) {
  const side = 2 * n + 1;
  return cv.getStructuringElement([cv.MORPH_RECT, cv.MORPH_CROSS, cv.MORPH_ELLIPSE][shape],
    new cv.Size(side, side), new cv.Point(n, n));
}

// Runs one operation on the V channel of an image, leaving its hue alone
function onValueChannel(cv, rgb, dst, operation) {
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

// Percentage of pixels that are not zero
const share = (cv, mask) => (100 * cv.countNonZero(mask)) / (mask.rows * mask.cols);

const RED = [255, 0, 0, 255];
const GREEN = [0, 255, 0, 255];

// Every demo opens with the image and the values of its example: check_demos.py
// compares both, pixel by pixel where the example shows the same window.
// `image` is what the example's run() starts from; `grey` says that it is
// already a grey level image, converted by OpenCV when the site was built.
const IMAGE_DEMOS = {
  points: {
    image: 'starry_night_read.webp', grey: true,
    controls: [
      { id: 'op', label: say('Operation', 'Operación'), value: 0, options: say(['Negative', 'Binary threshold'], ['Negativo', 'Umbral binario']) },
      { id: 't', label: say('Threshold', 'Umbral'), value: 128, min: 0, max: 255 }],
    enabled: (v) => ({ t: v.op === 1 }),
    run(cv, src, dst, v) {
      if (v.op === 0) { cv.bitwise_not(src, dst); return '255 − r'; }
      cv.threshold(src, dst, v.t, 255, cv.THRESH_BINARY);
      return say(`White above ${v.t}, black below`, `Blanco por encima de ${v.t}, negro por debajo`);
    },
  },
  gamma: {
    image: 'building_facade.webp',
    controls: [
      { id: 'curve', label: say('Curve', 'Curva'), value: 0, options: say(['Gamma', 'Logarithmic', 'Negative'], ['Gamma', 'Logarítmica', 'Negativo']) },
      { id: 'g', label: 'Gamma', value: 0.45, min: 0.1, max: 4, step: 0.05 }],
    enabled: (v) => ({ g: v.curve === 0 }),
    run(cv, src, dst, v) {
      const curve = [(r) => r ** v.g, (r) => Math.log1p(r) / Math.LN2, (r) => 1 - r][v.curve];
      const lut = cv.matFromArray(1, 256, cv.CV_8U, Array.from({ length: 256 }, (_, i) => Math.round(255 * curve(i / 255))));
      cv.LUT(src, lut, dst);
      const mid = lut.data[64];
      lut.delete();
      return say(`Level 64 becomes ${mid}`, `El nivel 64 pasa a ${mid}`);
    },
  },
  smoothing: {
    image: 'starry_night_noisy.webp',
    controls: [
      { id: 'filter', label: say('Filter', 'Filtro'), value: 1, options: say(['Gaussian', 'Median', 'Mean', 'Bilateral'], ['Gaussiano', 'Mediana', 'Media', 'Bilateral']) },
      { id: 'k', label: say('Kernel side', 'Lado del filtro'), value: 5, min: 1, max: 15, step: 2 }],
    run(cv, src, dst, v) {
      const size = new cv.Size(v.k, v.k);
      if (v.filter === 0) cv.GaussianBlur(src, dst, size, 0);
      else if (v.filter === 1) cv.medianBlur(src, dst, v.k);
      else if (v.filter === 2) cv.blur(src, dst, size);
      else cv.bilateralFilter(src, dst, v.k, 2 * v.k, v.k / 2);
      return say('Input with the salt-and-pepper noise of the example (5 %)', 'Entrada con el ruido de sal y pimienta del ejemplo (5 %)');
    },
  },
  equalization: {
    image: 'building_facade.webp',
    controls: [
      { id: 'mode', label: say('Method', 'Método'), value: 0, options: say(['Each RGB channel', 'V channel only', 'CLAHE on V'], ['Cada canal RGB', 'Solo el canal V', 'CLAHE sobre V']) },
      { id: 'clip', label: say('CLAHE: contrast limit', 'CLAHE: límite de contraste'), value: 2, min: 1, max: 10, step: 0.5 },
      { id: 'tiles', label: say('CLAHE: tiles per side', 'CLAHE: teselas por lado'), value: 8, min: 2, max: 16 }],
    enabled: (v) => ({ clip: v.mode === 2, tiles: v.mode === 2 }),
    run(cv, src, dst, v) {
      if (v.mode === 0) {
        const planes = new cv.MatVector();
        cv.split(src, planes);
        for (let i = 0; i < 3; i++) { const p = planes.get(i); cv.equalizeHist(p, p); planes.set(i, p); p.delete(); }
        cv.merge(planes, dst);
        planes.delete();
        return say('Contrast grows, but the colors shift', 'Gana contraste, pero los colores cambian');
      }
      onValueChannel(cv, src, dst, (value) => {
        if (v.mode === 1) { cv.equalizeHist(value, value); return; }
        const clahe = new cv.CLAHE(v.clip, new cv.Size(v.tiles, v.tiles));
        clahe.apply(value, value);
        clahe.delete();
      });
      return v.mode === 1 ? say('The hue is preserved', 'El matiz se conserva')
        : say('One histogram per tile, with its peaks cut', 'Un histograma por tesela, con los picos recortados');
    },
  },
  affine: {
    image: 'starry_night.webp',
    controls: [
      { id: 'angle', label: say('Angle (degrees)', 'Ángulo (grados)'), value: -50, min: -180, max: 180 },
      { id: 'scale', label: say('Scale', 'Escala'), value: 0.6, min: 0.1, max: 2, step: 0.05 },
      { id: 'tx', label: say('Shift in x (px)', 'Traslación en x (px)'), value: 0, min: -600, max: 600, step: 10 },
      { id: 'ty', label: say('Shift in y (px)', 'Traslación en y (px)'), value: 0, min: -600, max: 600, step: 10 }],
    run(cv, src, dst, v) {
      const m = cv.getRotationMatrix2D(new cv.Point(Math.floor(src.cols / 2), Math.floor(src.rows / 2)), v.angle, v.scale);
      m.data64F[2] += v.tx;
      m.data64F[5] += v.ty;
      cv.warpAffine(src, dst, m, new cv.Size(src.cols, src.rows), cv.INTER_LINEAR);
      const row = (i) => [0, 1, 2].map((k) => number(m.data64F[3 * i + k], k < 2 ? 3 : 1)).join('  ');
      const text = `M = [ ${row(0)} ; ${row(1)} ]`;
      m.delete();
      return text;
    },
  },
  perspective: {
    image: 'left12.webp',
    corners: [[227.4, 82.0], [423.5, 70.9], [449.5, 408.0], [198.6, 408.8]],
    controls: [],
    run(cv, src, dst, v, corners) {
      const [w, h] = [5 * 58, 8 * 58];
      const from = cv.matFromArray(4, 1, cv.CV_32FC2, corners.flat());
      const to = cv.matFromArray(4, 1, cv.CV_32FC2, [0, 0, w, 0, w, h, 0, h]);
      const m = cv.getPerspectiveTransform(from, to);
      cv.warpPerspective(src, dst, m, new cv.Size(w, h));
      for (const x of [from, to, m]) x.delete();
      return say('Drag the four corners on the input image', 'Arrastra las cuatro esquinas sobre la imagen de entrada');
    },
  },
  sobel: {
    image: 'building_facade_read.webp', grey: true,
    controls: [
      { id: 'dir', label: say('Derivative', 'Derivada'), value: 2, options: say(['X (vertical edges)', 'Y (horizontal edges)', 'Both combined', 'Mixed, d²/dxdy'], ['X (bordes verticales)', 'Y (bordes horizontales)', 'Las dos combinadas', 'Cruzada, d²/dxdy']) },
      { id: 'k', label: say('Mask side', 'Lado de la máscara'), value: 3, min: 3, max: 7, step: 2 }],
    run(cv, src, dst, v) {
      const d = new cv.Mat();
      const gradient = (dx, dy, out) => { cv.Sobel(src, d, cv.CV_16S, dx, dy, v.k); cv.convertScaleAbs(d, out); };
      if (v.dir === 2) {
        const y = new cv.Mat();
        gradient(1, 0, dst);
        gradient(0, 1, y);
        cv.addWeighted(dst, 0.5, y, 0.5, 0, dst);
        y.delete();
      } else gradient(...[[1, 0], [0, 1], null, [1, 1]][v.dir], dst);
      d.delete();
      return `cv::Sobel, ${v.k} × ${v.k}`;
    },
  },
  canny: {
    image: 'building_facade_cvt.webp', grey: true,
    controls: [
      { id: 'low', label: say('Low threshold', 'Umbral bajo'), value: 50, min: 0, max: 300 },
      { id: 'high', label: say('High threshold', 'Umbral alto'), value: 150, min: 0, max: 300 },
      { id: 'blur', label: say('Gaussian blur 5×5, σ = 1.4', 'Suavizado gaussiano 5×5, σ = 1,4'), value: 0, options: say(['No', 'Yes'], ['No', 'Sí']) }],
    run(cv, src, dst, v) {
      const input = new cv.Mat();
      if (v.blur) cv.GaussianBlur(src, input, new cv.Size(5, 5), 1.4); else src.copyTo(input);
      cv.Canny(input, dst, v.low, v.high, 3, false);
      input.delete();
      return say(`Edge pixels: ${number(share(cv, dst), 1)} % of the image`, `Píxeles de borde: ${number(share(cv, dst), 1)} % de la imagen`);
    },
  },
  laplacian: {
    image: 'building_facade_cvt.webp', grey: true,
    controls: [{ id: 'mask', label: say('Mask', 'Máscara'), value: 0, options: say(['4 neighbors', '8 neighbors', 'cv::Laplacian, ksize = 1', 'cv::Laplacian, ksize = 3'], ['4 vecinos', '8 vecinos', 'cv::Laplacian, ksize = 1', 'cv::Laplacian, ksize = 3']) }],
    run(cv, src, dst, v) {
      const d = new cv.Mat();
      if (v.mask < 2) {
        const mask = cv.matFromArray(3, 3, cv.CV_32F, [[0, 1, 0, 1, -4, 1, 0, 1, 0], [1, 1, 1, 1, -8, 1, 1, 1, 1]][v.mask]);
        cv.filter2D(src, d, cv.CV_16S, mask);
        mask.delete();
      } else cv.Laplacian(src, d, cv.CV_16S, v.mask === 2 ? 1 : 3);
      cv.convertScaleAbs(d, dst);
      d.delete();
      return ['0 1 0 · 1 −4 1 · 0 1 0', '1 1 1 · 1 −8 1 · 1 1 1', say('The same as 4 neighbors', 'Igual que con 4 vecinos'), '2 0 2 · 0 −8 0 · 2 0 2'][v.mask];
    },
  },
  contours: {
    image: 'coins_cvt.webp', grey: true,
    controls: [
      { id: 'low', label: say('Canny: low threshold', 'Canny: umbral bajo'), value: 50, min: 0, max: 300 },
      { id: 'high', label: say('Canny: high threshold', 'Canny: umbral alto'), value: 100, min: 0, max: 300 }],
    run(cv, src, dst, v) {
      const edges = new cv.Mat();
      const contours = new cv.MatVector();
      const hierarchy = new cv.Mat();
      cv.GaussianBlur(src, edges, new cv.Size(5, 5), 0);
      cv.Canny(edges, edges, v.low, v.high, 3);
      cv.findContours(edges, contours, hierarchy, cv.RETR_TREE, cv.CHAIN_APPROX_SIMPLE);
      dst.create(src.rows, src.cols, cv.CV_8UC3);
      dst.setTo(new cv.Scalar(0, 0, 0, 0));
      cv.drawContours(dst, contours, -1, RED, 2, cv.LINE_8, hierarchy, 5);
      const n = contours.size();
      for (const x of [edges, contours, hierarchy]) x.delete();
      return say(`Contours: ${n}`, `Contornos: ${n}`);
    },
  },
  lines: {
    image: 'chess_cvt.webp', grey: true,
    controls: [
      { id: 'kind', label: say('Transform', 'Transformada'), value: 0, options: say(['Standard', 'Probabilistic'], ['Estándar', 'Probabilística']) },
      { id: 'votes', label: say('Standard: votes', 'Estándar: votos'), value: 200, min: 80, max: 500, step: 5 },
      { id: 'pvotes', label: say('Probabilistic: votes', 'Probabilística: votos'), value: 50, min: 20, max: 300, step: 5 },
      { id: 'length', label: say('Minimum length (px)', 'Longitud mínima (px)'), value: 50, min: 10, max: 400, step: 5 },
      { id: 'gap', label: say('Maximum gap (px)', 'Hueco máximo (px)'), value: 10, min: 0, max: 60 }],
    enabled: (v) => ({ votes: v.kind === 0, pvotes: v.kind === 1, length: v.kind === 1, gap: v.kind === 1 }),
    run(cv, src, dst, v) {
      const edges = new cv.Mat();
      const found = new cv.Mat();
      cv.Canny(src, edges, 50, 200, 3);
      cv.cvtColor(edges, dst, cv.COLOR_GRAY2RGB);
      if (v.kind === 0) cv.HoughLines(edges, found, 1, Math.PI / 180, v.votes, 0, 0);
      else cv.HoughLinesP(edges, found, 1, Math.PI / 180, v.pvotes, v.length, v.gap);
      const reach = Math.hypot(src.cols, src.rows);
      for (let i = 0; i < found.rows; i++) {
        let ends;
        if (v.kind === 0) {
          const [rho, theta] = found.data32F.subarray(2 * i, 2 * i + 2);
          const [a, b] = [Math.cos(theta), Math.sin(theta)];
          ends = [a * rho - reach * b, b * rho + reach * a, a * rho + reach * b, b * rho - reach * a].map(Math.round);
        } else ends = found.data32S.subarray(4 * i, 4 * i + 4);
        cv.line(dst, new cv.Point(ends[0], ends[1]), new cv.Point(ends[2], ends[3]), RED, 3, cv.LINE_AA);
      }
      const n = found.rows;
      edges.delete();
      found.delete();
      return v.kind === 0 ? say(`Lines: ${n}`, `Rectas: ${n}`) : say(`Segments: ${n}`, `Segmentos: ${n}`);
    },
  },
  circles: {
    image: 'smarties.webp',
    controls: [
      { id: 'canny', label: say('Canny threshold (param1)', 'Umbral de Canny (param1)'), value: 100, min: 20, max: 300, step: 5 },
      { id: 'votes', label: say('Votes (param2)', 'Votos (param2)'), value: 30, min: 5, max: 100 }],
    run(cv, src, dst, v) {
      const grey = new cv.Mat();
      const found = new cv.Mat();
      cv.cvtColor(src, grey, cv.COLOR_RGB2GRAY);
      cv.medianBlur(grey, grey, 5);
      const h = grey.rows;                     // integer divisions, as in C++
      cv.HoughCircles(grey, found, cv.HOUGH_GRADIENT, 1, Math.floor(h / 16), v.canny, v.votes, Math.floor(h / 40), Math.floor(h / 12));
      src.copyTo(dst);
      for (let i = 0; i < found.cols; i++) {
        const [x, y, r] = found.data32F.subarray(3 * i, 3 * i + 3);
        cv.circle(dst, new cv.Point(Math.round(x), Math.round(y)), Math.round(r), RED, 3, cv.LINE_AA);
      }
      const n = found.cols;
      grey.delete();
      found.delete();
      return say(`Circles: ${n}`, `Círculos: ${n}`);
    },
  },
  threshold: {
    image: 'coins_read.webp', grey: true,
    controls: [
      { id: 'method', label: say('Method', 'Método'), value: 0, options: ['BINARY', 'BINARY_INV', 'TRUNC', 'TOZERO', 'TOZERO_INV', 'OTSU', 'TRIANGLE', 'ADAPTIVE'] },
      { id: 'thresh', label: say('Threshold', 'Umbral'), value: 127, min: 0, max: 255 },
      { id: 'block', label: say('Window (blockSize)', 'Ventana (blockSize)'), value: 11, min: 3, max: 101, step: 2 },
      { id: 'c', label: say('Constant C', 'Constante C'), value: 2, min: -10, max: 20 }],
    enabled: (v) => ({ thresh: v.method < 5, block: v.method === 7, c: v.method === 7 }),
    run(cv, src, dst, v) {
      if (v.method === 7) {
        cv.adaptiveThreshold(src, dst, 255, cv.ADAPTIVE_THRESH_GAUSSIAN_C, cv.THRESH_BINARY, v.block, v.c);
        return say('One threshold per pixel, from its own window', 'Un umbral por píxel, calculado en su ventana');
      }
      const type = [cv.THRESH_BINARY, cv.THRESH_BINARY_INV, cv.THRESH_TRUNC, cv.THRESH_TOZERO, cv.THRESH_TOZERO_INV,
        cv.THRESH_BINARY | cv.THRESH_OTSU, cv.THRESH_BINARY | cv.THRESH_TRIANGLE][v.method];
      const used = cv.threshold(src, dst, v.method < 5 ? v.thresh : 0, 255, type);
      return v.method < 5 ? say(`Fixed threshold: ${used}`, `Umbral fijo: ${used}`)
        : say(`Threshold computed from the histogram: ${used}`, `Umbral calculado a partir del histograma: ${used}`);
    },
  },
  components: {
    image: 'coins_read.webp', grey: true,
    controls: [{ id: 'area', label: say('Minimum area (px)', 'Área mínima (px)'), value: 100, min: 0, max: 30000, step: 100 }],
    run(cv, src, dst, v) {
      const [binary, labels, stats, centers] = [0, 0, 0, 0].map(() => new cv.Mat());
      const otsu = cv.threshold(src, binary, 0, 255, cv.THRESH_BINARY_INV | cv.THRESH_OTSU);
      const n = cv.connectedComponentsWithStats(binary, labels, stats, centers, 8, cv.CV_32S);
      const keep = Array.from({ length: n }, (_, i) => i > 0 && stats.intAt(i, cv.CC_STAT_AREA) >= v.area);
      const colors = keep.map((k, i) => (k ? [97 * i % 206 + 50, 151 * i % 206 + 50, 53 * i % 206 + 50] : [0, 0, 0]));
      dst.create(src.rows, src.cols, cv.CV_8UC3);
      for (let i = 0; i < labels.data32S.length; i++) dst.data.set(colors[labels.data32S[i]], 3 * i);
      const kept = keep.filter(Boolean).length;
      for (const x of [binary, labels, stats, centers]) x.delete();
      return say(`Otsu: ${otsu} · ${kept} valid components of ${n - 1}`, `Otsu: ${otsu} · ${kept} componentes válidas de ${n - 1}`);
    },
  },
  color: {
    image: 'smarties.webp',
    controls: [
      { id: 'from', label: say('Hue from', 'Matiz desde'), value: 6, min: 0, max: 179 },
      { id: 'to', label: say('Hue to', 'Matiz hasta'), value: 20, min: 0, max: 179 },
      { id: 's', label: say('Minimum saturation', 'Saturación mínima'), value: 120, min: 0, max: 255 },
      { id: 'val', label: say('Minimum value', 'Valor mínimo'), value: 120, min: 0, max: 255 }],
    run(cv, src, dst, v) {
      const hsv = new cv.Mat();
      const mask = new cv.Mat();
      cv.cvtColor(src, hsv, cv.COLOR_RGB2HSV);
      const low = new cv.Mat(hsv.rows, hsv.cols, hsv.type(), [v.from, v.s, v.val, 0]);
      const high = new cv.Mat(hsv.rows, hsv.cols, hsv.type(), [v.to, 255, 255, 255]);
      cv.inRange(hsv, low, high, mask);
      dst.create(src.rows, src.cols, cv.CV_8UC3);
      dst.setTo(new cv.Scalar(0, 0, 0, 0));
      src.copyTo(dst, mask);
      const p = number(share(cv, mask), 2);
      for (const x of [hsv, mask, low, high]) x.delete();
      return say(`Selected: ${p} % of the image. Green is 58–82 and blue 100–130`, `Seleccionado: ${p} % de la imagen. El verde es 58–82 y el azul, 100–130`);
    },
  },
  morphology: {
    image: 'horse.webp',
    controls: [
      { id: 'op', label: say('Operator', 'Operador'), value: 0, options: say(['Erode', 'Dilate'], ['Erosión', 'Dilatación']) },
      { id: 'shape', label: say('Structuring element', 'Elemento estructurante'), value: 0, options: SHAPES },
      { id: 'n', label: say('Size n (side 2n + 1)', 'Tamaño n (lado 2n + 1)'), value: 1, min: 0, max: 21 }],
    run(cv, src, dst, v) {
      const e = element(cv, v.shape, v.n);
      if (v.op === 0) cv.erode(src, dst, e); else cv.dilate(src, dst, e);
      e.delete();
      return say(`${2 * v.n + 1} × ${2 * v.n + 1} element`, `Elemento de ${2 * v.n + 1} × ${2 * v.n + 1}`);
    },
  },
  compound: {
    image: 'horse.webp',
    controls: [
      { id: 'op', label: say('Operation', 'Operación'), value: 0, options: say(['Opening', 'Closing', 'Gradient', 'Top-hat', 'Black-hat'], ['Apertura', 'Cierre', 'Gradiente', 'Top-hat', 'Black-hat']) },
      { id: 'shape', label: say('Structuring element', 'Elemento estructurante'), value: 0, options: SHAPES },
      { id: 'n', label: say('Size n (side 2n + 1)', 'Tamaño n (lado 2n + 1)'), value: 1, min: 0, max: 21 }],
    run(cv, src, dst, v) {
      const e = element(cv, v.shape, v.n);
      cv.morphologyEx(src, dst, [cv.MORPH_OPEN, cv.MORPH_CLOSE, cv.MORPH_GRADIENT, cv.MORPH_TOPHAT, cv.MORPH_BLACKHAT][v.op], e);
      e.delete();
      return say(`${2 * v.n + 1} × ${2 * v.n + 1} element`, `Elemento de ${2 * v.n + 1} × ${2 * v.n + 1}`);
    },
  },
  outline: {
    image: 'horse.webp',
    controls: [
      { id: 'op', label: say('Contour', 'Contorno'), value: 0, options: say(['Internal', 'External', 'Gradient'], ['Interior', 'Exterior', 'Gradiente']) },
      { id: 'shape', label: say('Structuring element', 'Elemento estructurante'), value: 0, options: SHAPES },
      { id: 'n', label: say('Size n (side 2n + 1)', 'Tamaño n (lado 2n + 1)'), value: 1, min: 0, max: 21 }],
    run(cv, src, dst, v) {
      const e = element(cv, v.shape, v.n);
      const [small, big] = [new cv.Mat(), new cv.Mat()];
      cv.erode(src, small, e);
      cv.dilate(src, big, e);
      cv.subtract(v.op === 0 ? src : big, v.op === 1 ? src : small, dst);
      for (const x of [e, small, big]) x.delete();
      return [say('Original minus eroded', 'Original menos erosionada'), say('Dilated minus original', 'Dilatada menos original'),
        say('Dilated minus eroded', 'Dilatada menos erosionada')][v.op];
    },
  },
  illumination: {
    image: 'page_uneven_read.webp', grey: true,
    controls: [
      { id: 'op', label: say('Correction', 'Corrección'), value: 1, options: say(['None: Otsu directly', 'Black-hat', 'Top-hat'], ['Ninguna: Otsu directo', 'Black-hat', 'Top-hat']) },
      { id: 'n', label: say('Size n (side 2n + 1)', 'Tamaño n (lado 2n + 1)'), value: 12, min: 0, max: 30 }],
    enabled: (v) => ({ n: v.op > 0 }),
    run(cv, src, dst, v) {
      let used;
      if (v.op === 0) used = cv.threshold(src, dst, 0, 255, cv.THRESH_BINARY_INV | cv.THRESH_OTSU);
      else {
        const e = element(cv, 2, v.n);
        cv.morphologyEx(src, dst, v.op === 1 ? cv.MORPH_BLACKHAT : cv.MORPH_TOPHAT, e);
        used = cv.threshold(dst, dst, 0, 255, cv.THRESH_BINARY | cv.THRESH_OTSU);
        e.delete();
      }
      const p = number(share(cv, dst), 1);
      return say(`Otsu: ${used} · marks ${p} % of the image`, `Otsu: ${used} · marca el ${p} % de la imagen`);
    },
  },
  hull: {
    image: 'horse_read.webp', grey: true,
    controls: [{ id: 'depth', label: say('Minimum depth of a defect (px)', 'Profundidad mínima de un defecto (px)'), value: 10, min: 1, max: 130 }],
    run(cv, src, dst, v) {
      const binary = new cv.Mat();
      const contours = new cv.MatVector();
      const [hierarchy, points, indices, defects] = [0, 0, 0, 0].map(() => new cv.Mat());
      cv.threshold(src, binary, 0, 255, cv.THRESH_BINARY | cv.THRESH_OTSU);
      cv.findContours(binary, contours, hierarchy, cv.RETR_EXTERNAL, cv.CHAIN_APPROX_NONE);
      let best = 0;
      for (let i = 1; i < contours.size(); i++) if (cv.contourArea(contours.get(i)) > cv.contourArea(contours.get(best))) best = i;
      const contour = contours.get(best);
      cv.convexHull(contour, points, false, true);
      cv.convexHull(contour, indices, false, false);
      cv.convexityDefects(contour, indices, defects);
      const solidity = cv.contourArea(contour) / cv.contourArea(points);
      cv.cvtColor(binary, dst, cv.COLOR_GRAY2RGB);
      dst.setTo(new cv.Scalar(60, 60, 60, 255), binary);
      const outline = new cv.MatVector();
      outline.push_back(points);
      cv.drawContours(dst, outline, 0, [200, 40, 40, 255], 2);
      let deep = 0;
      for (let i = 0; i < defects.rows; i++) {
        const [start, end, far, depth] = defects.data32S.subarray(4 * i, 4 * i + 4);
        if (depth / 256 < v.depth) continue;
        deep += 1;
        const at = (k) => new cv.Point(contour.data32S[2 * k], contour.data32S[2 * k + 1]);
        cv.line(dst, at(start), at(far), [255, 160, 0, 255], 1, cv.LINE_AA);
        cv.line(dst, at(end), at(far), [255, 160, 0, 255], 1, cv.LINE_AA);
        cv.circle(dst, at(far), 4, GREEN, -1);
      }
      for (const x of [binary, contours, hierarchy, points, indices, defects, contour, outline]) x.delete();
      return say(`Solidity: ${number(solidity, 4)} · defects: ${deep}`, `Solidez: ${number(solidity, 4)} · defectos: ${deep}`);
    },
  },
  harris: {
    image: 'chess.webp',
    controls: [{ id: 't', label: say('Threshold of the response', 'Umbral de la respuesta'), value: 120, min: 60, max: 255 }],
    run(cv, src, dst, v) {
      const [grey, response] = [new cv.Mat(), new cv.Mat()];
      cv.cvtColor(src, grey, cv.COLOR_RGB2GRAY);
      cv.cornerHarris(grey, response, 2, 3, 0.04);
      cv.normalize(response, response, 0, 255, cv.NORM_MINMAX, cv.CV_32FC1);
      src.copyTo(dst);
      let n = 0;
      for (let i = 0; i < response.data32F.length; i++) {
        if (Math.trunc(response.data32F[i]) <= v.t) continue;
        n += 1;
        const p = new cv.Point(i % response.cols, Math.floor(i / response.cols));
        cv.circle(dst, p, 5, GREEN, 2);
        cv.circle(dst, p, 2, RED, -1);
      }
      grey.delete();
      response.delete();
      return say(`Pixels above the threshold: ${n}`, `Píxeles por encima del umbral: ${n}`);
    },
  },
  shitomasi: {
    image: 'chess.webp',
    controls: [
      { id: 'max', label: say('Maximum corners', 'Máximo de esquinas'), value: 100, min: 1, max: 500 },
      { id: 'quality', label: say('Quality (%)', 'Calidad (%)'), value: 1, min: 1, max: 100 },
      { id: 'distance', label: say('Minimum distance (px)', 'Distancia mínima (px)'), value: 10, min: 0, max: 100 }],
    run(cv, src, dst, v) {
      const [grey, corners] = [new cv.Mat(), new cv.Mat()];
      cv.cvtColor(src, grey, cv.COLOR_RGB2GRAY);
      cv.goodFeaturesToTrack(grey, corners, v.max, v.quality / 100, v.distance, new cv.Mat(), 3, false, 0.04);
      src.copyTo(dst);
      for (let i = 0; i < corners.rows; i++) {
        const p = new cv.Point(Math.round(corners.data32F[2 * i]), Math.round(corners.data32F[2 * i + 1]));
        cv.circle(dst, p, 5, RED, 2, cv.LINE_AA);
      }
      const n = corners.rows;
      grey.delete();
      corners.delete();
      return say(`Corners: ${n}`, `Esquinas: ${n}`);
    },
  },
  orb: {
    image: 'building_facade.webp',
    controls: [{ id: 'n', label: say('Maximum features', 'Máximo de puntos'), value: 500, min: 10, max: 2000, step: 10 }],
    run(cv, src, dst, v) {
      const [grey, descriptors, none] = [new cv.Mat(), new cv.Mat(), new cv.Mat()];
      const found = new cv.KeyPointVector();
      cv.cvtColor(src, grey, cv.COLOR_RGB2GRAY);
      const orb = new cv.ORB(v.n);
      orb.detectAndCompute(grey, none, found, descriptors);
      // This build only draws dots: size and orientation are drawn here, as
      // cv::DrawMatchesFlags::DRAW_RICH_KEYPOINTS does
      src.copyTo(dst);
      for (let i = 0; i < found.size(); i++) {
        const k = found.get(i);
        const [x, y, r, a] = [k.pt.x, k.pt.y, k.size / 2, (k.angle * Math.PI) / 180];
        const center = new cv.Point(Math.round(x), Math.round(y));
        cv.circle(dst, center, Math.round(r), GREEN, 1, cv.LINE_AA);
        cv.line(dst, center, new cv.Point(Math.round(x + r * Math.cos(a)), Math.round(y + r * Math.sin(a))), GREEN, 1, cv.LINE_AA);
      }
      const text = say(`Features: ${found.size()} · descriptors of ${descriptors.cols} bytes`, `Puntos: ${found.size()} · descriptores de ${descriptors.cols} bytes`);
      for (const x of [grey, descriptors, none, found, orb]) x.delete();
      return text;
    },
  },
};

// Four handles over the input image, that the reader drags (or moves with the
// arrow keys)
function dragCorners(stage, picture, corners, initial, onChange) {
  const NS = 'http://www.w3.org/2000/svg';
  const [w, h] = [picture.naturalWidth, picture.naturalHeight];
  const svg = document.createElementNS(NS, 'svg');
  svg.setAttribute('viewBox', `0 0 ${w} ${h}`);
  const outline = document.createElementNS(NS, 'polygon');
  svg.append(outline);
  const handles = corners.map((c, i) => {
    const dot = document.createElementNS(NS, 'circle');
    dot.setAttribute('r', 11);
    dot.setAttribute('tabindex', 0);
    dot.setAttribute('role', 'button');
    dot.setAttribute('aria-label', say(`Corner ${i + 1}: arrow keys to move`, `Esquina ${i + 1}: flechas para mover`));
    const move = (x, y) => {
      c[0] = Math.min(w, Math.max(0, x));
      c[1] = Math.min(h, Math.max(0, y));
      place();
      onChange();
    };
    dot.addEventListener('pointerdown', (e) => { dot.setPointerCapture(e.pointerId); e.preventDefault(); dot.focus(); });
    dot.addEventListener('pointermove', (e) => {
      if (!dot.hasPointerCapture(e.pointerId)) return;
      const box = svg.getBoundingClientRect();
      move(((e.clientX - box.left) * w) / box.width, ((e.clientY - box.top) * h) / box.height);
    });
    dot.addEventListener('keydown', (e) => {
      const step = { ArrowLeft: [-2, 0], ArrowRight: [2, 0], ArrowUp: [0, -2], ArrowDown: [0, 2] }[e.key];
      if (step) { e.preventDefault(); move(c[0] + step[0], c[1] + step[1]); }
    });
    svg.append(dot);
    return dot;
  });
  function place() {
    outline.setAttribute('points', corners.map((c) => c.join(',')).join(' '));
    handles.forEach((dot, i) => { dot.setAttribute('cx', corners[i][0]); dot.setAttribute('cy', corners[i][1]); });
  }
  dragCorners.reset = () => { corners.forEach((c, i) => { [c[0], c[1]] = initial[i]; }); place(); };
  stage.classList.add('cv-corners');
  stage.append(svg);
  place();
}

function imageDemo(root, demo) {
  // The page shows a light version. The exact one, lossless and up to 3 MB,
  // is only downloaded to run the demo.
  const light = asset(demo.image.replace('.webp', '_small.webp'));
  const picture = el('img', { alt: say('Input image', 'Imagen de entrada'), loading: 'lazy' });
  const canvas = el('canvas', { hidden: true });
  canvas.setAttribute('role', 'img');
  canvas.setAttribute('aria-label', say('Result', 'Resultado'));
  const start = el('button', {
    type: 'button', className: 'cv-start', textContent: say('Run the demo', 'Ejecutar la demo'),
  });
  const right = el('div', { className: 'cv-stage' }, start, canvas);
  const status = el('p', { className: 'cv-status' });
  status.setAttribute('aria-live', 'polite');
  const left = el('div', { className: 'cv-stage' }, picture);
  const loading = el('span', { className: 'cv-loading', textContent: say('Loading the image…', 'Cargando la imagen…') });
  const retry = () => {
    loading.textContent = say('Loading the image…', 'Cargando la imagen…');
    picture.loading = 'eager';
    picture.src = `${light}?retry=${Date.now()}`;
  };
  left.append(loading);
  picture.addEventListener('load', () => loading.remove());
  picture.addEventListener('error', () => {
    loading.textContent = say('The image could not be loaded. ', 'No se ha podido cargar la imagen. ');
    const again = el('button', { type: 'button', textContent: say('Try again', 'Reintentar') });
    again.addEventListener('click', retry);
    loading.append(again);
  });
  picture.src = light;
  root.append(
    el('div', { className: 'cv-panels' },
      el('figure', {}, left,
        el('figcaption', { textContent: say('Input', 'Entrada') })),
      el('figure', {}, right, el('figcaption', { textContent: say('Result', 'Resultado') }))),
    status, el('p', { className: 'cv-note',
      textContent: say("The example's own image, functions and initial values, computed in your browser.",
        'La imagen, las funciones y los valores iniciales del propio ejemplo, calculados en tu navegador.') }));

  let exact;
  const loadExact = () => new Promise((resolve, reject) => {
    exact = el('img', { alt: picture.alt });
    exact.onload = resolve;
    exact.onerror = () => reject(new Error(demo.image));
    exact.src = asset(demo.image);
  });

  start.addEventListener('click', async () => {
    start.disabled = true;
    start.textContent = say('Loading OpenCV…', 'Cargando OpenCV…');
    try {
      const [{ cv }] = await Promise.all([loadOpenCV(), loadExact()]);
      loading.remove();
      picture.replaceWith(exact);
      const scratch = el('canvas', { width: exact.naturalWidth, height: exact.naturalHeight });
      scratch.getContext('2d').drawImage(exact, 0, 0);
      const rgba = cv.imread(scratch);
      const src = new cv.Mat();
      cv.cvtColor(rgba, src, demo.grey ? cv.COLOR_RGBA2GRAY : cv.COLOR_RGBA2RGB);
      rgba.delete();
      const dst = new cv.Mat();
      let queued = false;
      const corners = demo.corners?.map((c) => [...c]);
      const update = () => {
        if (queued) return;               // one run per frame, however fast the slider moves
        queued = true;
        requestAnimationFrame(() => {
          queued = false;
          status.textContent = demo.run(cv, src, dst, ui.values, corners);
          cv.imshow(canvas, dst);
          if (demo.enabled) {
            for (const [id, on] of Object.entries(demo.enabled(ui.values))) ui.inputs[id].input.disabled = !on;
          }
        });
      };
      const ui = buildControls(demo.controls, () => {
        if (corners) dragCorners.reset?.();
        update();
      });
      if (corners) dragCorners(left, exact, corners, demo.corners, update);
      root.insertBefore(ui.box, status);
      start.remove();
      canvas.hidden = false;
      update();
    } catch (error) {
      console.error(error);
      start.disabled = false;
      start.textContent = say('It could not be loaded. Try again', 'No se ha podido cargar. Reintentar');
    }
  });
}

// --- 3D: the example's clouds with three.js -------------------------------------

const CLOUD_DEMOS = {
  icp: {
    clouds: [{ file: 'parasaurolophus_source.bin', color: 0xcb0017 },
      { file: 'parasaurolophus_target.bin', color: 0x3fb950 }],
    size: 1.6,
    // The pose 15_06 prints: no rotation, only this translation
    pose: [100, -100, -300],
    controls: [{ id: 't', label: say('From the start (0) to the ICP result (100)', 'Del inicio (0) al resultado del ICP (100)'),
      value: 0, min: 0, max: 100 }],
    note: say('Red, the source cloud; green, the target. The slider applies the transformation the example computes. Drag to rotate, wheel or pinch to zoom.',
      'En rojo, la nube origen; en verde, la de destino. El deslizador aplica la transformación que calcula el ejemplo. Arrastra para girar; rueda o pellizco para acercar.'),
  },
  head: {
    clouds: [{ file: 'head.bin', color: null }],
    size: 0.6,
    note: say('100,000 points, colored by height. Drag to rotate, wheel or pinch to zoom.',
      '100.000 puntos, coloreados por altura. Arrastra para girar; rueda o pellizco para acercar.'),
  },
};

async function cloudDemo(root, demo) {
  const stage = el('div', { className: 'cv-stage cv-stage-3d', textContent: say('Loading the cloud…', 'Cargando la nube…') });
  root.append(stage, el('p', { className: 'cv-note', textContent: demo.note }));
  await new Promise((resolve) => {
    const seen = new IntersectionObserver((entries) => {
      if (entries.some((e) => e.isIntersecting)) { seen.disconnect(); resolve(); }
    }, { rootMargin: '300px' });
    seen.observe(stage);
  });
  try {
    const THREE = await import('three');
    const { OrbitControls } = await import('three/addons/controls/OrbitControls.js');
    const files = await Promise.all(demo.clouds.map(async (c) => {
      const reply = await fetch(asset(c.file));
      if (!reply.ok) throw new Error(c.file);
      return new Float32Array(await reply.arrayBuffer());
    }));

    const renderer = new THREE.WebGLRenderer({ antialias: true });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    const scene = new THREE.Scene();
    scene.background = new THREE.Color(0x000000);
    const box = new THREE.Box3();
    const points = demo.clouds.map((c, i) => {
      const geometry = new THREE.BufferGeometry();
      geometry.setAttribute('position', new THREE.BufferAttribute(files[i], 3));
      geometry.computeBoundingBox();
      box.union(geometry.boundingBox);
      return { geometry, spec: c };
    });
    const center = box.getCenter(new THREE.Vector3());
    const extent = box.getSize(new THREE.Vector3()).length();
    const objects = points.map(({ geometry, spec }) => {
      const material = new THREE.PointsMaterial({ size: (spec.color === null ? 0.002 : 0.004) * extent * demo.size });
      if (spec.color === null) {
        const { min, max } = geometry.boundingBox;
        const p = geometry.attributes.position;
        const colors = new Float32Array(p.count * 3);
        const color = new THREE.Color();
        for (let i = 0; i < p.count; i++) {
          color.setHSL(0.66 * ((p.getY(i) - min.y) / (max.y - min.y)), 0.9, 0.55);
          color.toArray(colors, 3 * i);
        }
        geometry.setAttribute('color', new THREE.BufferAttribute(colors, 3));
        material.vertexColors = true;
      } else {
        material.color.set(spec.color);
      }
      const object = new THREE.Points(geometry, material);
      scene.add(object);
      return object;
    });

    // Both clouds have y pointing down, as a camera does: with the usual y up
    // they would hang upside down.
    const camera = new THREE.PerspectiveCamera(45, 1, extent / 1000, extent * 10);
    camera.up.set(0, -1, 0);
    camera.position.copy(center).add(new THREE.Vector3(0.35, -0.25, 1).multiplyScalar(extent * 0.95));
    const orbit = new OrbitControls(camera, renderer.domElement);
    orbit.target.copy(center);
    const draw = () => renderer.render(scene, camera);
    orbit.addEventListener('change', draw);
    orbit.update();

    if (demo.pose) {
      const ui = buildControls(demo.controls, (v) => {
        objects[0].position.set(...demo.pose.map((d) => (d * v.t) / 100));
        draw();
      });
      root.insertBefore(ui.box, stage.nextSibling);
    }
    stage.textContent = '';
    stage.append(renderer.domElement);
    new ResizeObserver(() => {
      const { clientWidth: w, clientHeight: h } = stage;
      renderer.setSize(w, h, false);
      camera.aspect = w / h;
      camera.updateProjectionMatrix();
      draw();
    }).observe(stage);
  } catch (error) {
    console.error(error);
    stage.textContent = say('The 3D view could not be loaded in this browser.', 'La vista 3D no se ha podido cargar en este navegador.');
  }
}

// --- 3D: what each example leaves in its visualizer -------------------------------

// A scene written by build_site.py: one or more views, each with its clouds
// (x y z float32, then r g b uint8, in one file) and its polylines
async function sceneDemo(root, file) {
  const stage = el('div', { className: 'cv-stage cv-stage-3d', textContent: say('Loading the 3D view…', 'Cargando la vista 3D…') });
  const legend = el('div', { className: 'cv-legend' });
  root.append(stage, legend, el('p', { className: 'cv-note', textContent: say('Drag to rotate, wheel or pinch to zoom, right button to pan.',
    'Arrastra para girar; rueda o pellizco para acercar; botón derecho para desplazar.') }));
  await new Promise((resolve) => {
    const seen = new IntersectionObserver((entries) => {
      if (entries.some((e) => e.isIntersecting)) { seen.disconnect(); resolve(); }
    }, { rootMargin: '300px' });
    seen.observe(stage);
  });
  try {
    const THREE = await import('three');
    const { OrbitControls } = await import('three/addons/controls/OrbitControls.js');
    const spec = await (await fetch(asset(file))).json();
    const renderer = new THREE.WebGLRenderer({ antialias: true });
    renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    const camera = new THREE.PerspectiveCamera(45, 1, 0.01, 100);
    camera.up.set(...spec.up);
    const orbit = new OrbitControls(camera, renderer.domElement);
    let scene = new THREE.Scene();
    const draw = () => renderer.render(scene, camera);
    orbit.addEventListener('change', draw);

    async function show(view) {
      const next = new THREE.Scene();
      const box = new THREE.Box3();
      const items = await Promise.all(view.clouds.map(async (c) => {
        const reply = await fetch(asset(c.file));
        if (!reply.ok) throw new Error(c.file);
        const raw = await reply.arrayBuffer();
        const geometry = new THREE.BufferGeometry();
        geometry.setAttribute('position', new THREE.BufferAttribute(new Float32Array(raw, 0, 3 * c.count), 3));
        const rgb = new Uint8Array(raw, 12 * c.count, 3 * c.count);
        const linear = new Float32Array(rgb.length);
        const color = new THREE.Color();
        for (let i = 0; i < c.count; i++) {
          color.setRGB(rgb[3 * i] / 255, rgb[3 * i + 1] / 255, rgb[3 * i + 2] / 255, THREE.SRGBColorSpace).toArray(linear, 3 * i);
        }
        geometry.setAttribute('color', new THREE.BufferAttribute(linear, 3));
        // Framed by where most points are: a few stray ones would push the camera away
        const step = 3 * Math.max(1, Math.floor(c.count / 4000));
        const p = geometry.attributes.position.array;
        const ends = [0, 1, 2].map((axis) => {
          const sorted = [];
          for (let i = axis; i < p.length; i += step) sorted.push(p[i]);
          sorted.sort((a, b) => a - b);
          const cut = c.count > 100 ? Math.floor(0.03 * sorted.length) : 0;
          return [sorted[cut], sorted[sorted.length - 1 - cut]];
        });
        box.expandByPoint(new THREE.Vector3(...ends.map((e) => e[0])));
        box.expandByPoint(new THREE.Vector3(...ends.map((e) => e[1])));
        const material = new THREE.PointsMaterial({ vertexColors: true, size: c.count < 20 ? 9 : c.count < 3000 ? 4 : 1.6, sizeAttenuation: false });
        return { name: say(c.name, c.name_es ?? c.name), color: `rgb(${rgb[0]},${rgb[1]},${rgb[2]})`, count: c.count, object: new THREE.Points(geometry, material) };
      }));
      for (const l of view.lines ?? []) {
        const geometry = new THREE.BufferGeometry().setFromPoints(l.points.map((p) => new THREE.Vector3(...p)));
        items.push({ name: say(l.name, l.name_es ?? l.name), color: l.color, object: new THREE.Line(geometry, new THREE.LineBasicMaterial({ color: l.color })) });
      }
      scene = next;
      scene.background = new THREE.Color(0x000000);
      legend.textContent = '';
      for (const item of items) {
        scene.add(item.object);
        const check = el('input', { type: 'checkbox', checked: true });
        check.addEventListener('change', () => { item.object.visible = check.checked; draw(); });
        const swatch = el('i');
        swatch.style.background = item.color;
        const count = item.count ? ` (${item.count.toLocaleString(ES ? 'es-ES' : 'en-US')} ${say('points', 'puntos')})` : '';
        legend.append(el('label', {}, check, swatch, `${item.name}${count}`));
      }
      const center = box.getCenter(new THREE.Vector3());
      const extent = box.getSize(new THREE.Vector3()).length();
      camera.near = extent / 500;
      camera.far = extent * 20;
      camera.position.copy(center).add(new THREE.Vector3(...(view.view ?? spec.view)).normalize().multiplyScalar(extent * 0.95));
      camera.updateProjectionMatrix();
      orbit.target.copy(center);
      orbit.update();
      draw();
    }

    if (spec.views.length > 1) {
      const pick = el('select');
      spec.views.forEach((v, i) => pick.append(el('option', { value: i, textContent: ES ? v.name_es ?? v.name : v.name })));
      pick.addEventListener('change', () => show(spec.views[pick.value]));
      root.insertBefore(el('div', { className: 'cv-controls' }, el('label', {}, say('View', 'Vista'), pick)), stage);
    }
    await show(spec.views[0]);
    stage.textContent = '';
    stage.append(renderer.domElement);
    new ResizeObserver(() => {
      renderer.setSize(stage.clientWidth, stage.clientHeight, false);
      camera.aspect = stage.clientWidth / stage.clientHeight;
      camera.updateProjectionMatrix();
      draw();
    }).observe(stage);
  } catch (error) {
    console.error(error);
    stage.textContent = say('The 3D view could not be loaded in this browser.', 'La vista 3D no se ha podido cargar en este navegador.');
  }
}

// --- The thin lens of 02_01: only formulas, no image ------------------------------

function lensDemo(root) {
  const imageDistance = (f, u) => (u * f) / (u - f);
  const field = (f, n, u, c) => {
    const hyperfocal = (f * f) / (n * c) + f;
    const top = u * (hyperfocal - f);
    return [top / (hyperfocal + u - 2 * f), u >= hyperfocal ? Infinity : top / (hyperfocal - u)];
  };
  const figures = el('div', { className: 'cv-lens' });
  const update = (v) => {
    const u = v.u * 1000;
    const image = imageDistance(v.f, u);
    const pixel = 36 / 6000;
    const rows = [[say('Photographic, c = 0.03 mm', 'Fotográfico, c = 0,03 mm'), 0.03], [say('One pixel, c = 0.006 mm', 'Un píxel, c = 0,006 mm'), pixel]]
      .map(([name, c]) => [name, ...field(v.f, v.n, u, c).map((x) => x / 1000)]);
    const reach = Math.max(2 * v.u, ...rows.map((r) => (Number.isFinite(r[2]) ? 1.1 * r[2] : 0)));
    const at = (x) => `${Math.min(100, (100 * x) / reach)}%`;
    figures.textContent = '';
    figures.append(el('p', { className: 'cv-status', textContent:
      say(`Image distance v = ${number(image, 3)} mm · magnification m = ${number(-image / u, 3)}`,
        `Distancia imagen v = ${number(image, 3)} mm · magnificación m = ${number(-image / u, 3)}`) }));
    for (const [name, near, far] of rows) {
      const range = el('b');
      range.style.left = at(near);
      range.style.right = Number.isFinite(far) ? `calc(100% - ${at(far)})` : '0';
      const focus = el('i');
      focus.style.left = at(v.u);
      const text = Number.isFinite(far)
        ? say(`sharp from ${number(near, 3)} to ${number(far, 3)} m (${number(far - near, 3)} m)`, `nítido de ${number(near, 3)} a ${number(far, 3)} m (${number(far - near, 3)} m)`)
        : say(`sharp from ${number(near, 3)} m to infinity`, `nítido de ${number(near, 3)} m a infinito`);
      figures.append(el('p', {}, el('strong', { textContent: name }), `: ${text}`), el('div', { className: 'cv-range' }, range, focus));
    }
  };
  const ui = buildControls([
    { id: 'f', label: say('Focal length (mm)', 'Focal (mm)'), value: 50, min: 10, max: 200 },
    { id: 'n', label: say('f-number', 'Número f'), value: 2.8, min: 1.4, max: 22, step: 0.1 },
    { id: 'u', label: say('Focused at (m)', 'Enfocada a (m)'), value: 2, min: 0.5, max: 20, step: 0.1 }], update);
  root.append(ui.box, figures, el('p', { className: 'cv-note', textContent: say(
    'Red, the range that comes out sharp; the mark, the plane in focus. Sensor of 36 mm and 6000 px, as in the example.',
    'En rojo, el intervalo que sale nítido; la marca, el plano enfocado. Sensor de 36 mm y 6000 px, como en el ejemplo.') }));
  update(ui.values);
}

// --- k-NN of 17_01: the reader puts the points ------------------------------------

function knnDemo(root) {
  const [W, H, STEP] = [640, 480, 5];
  const COLORS = [[63, 185, 80], [203, 0, 23]];
  const canvas = el('canvas', { width: W, height: H });
  canvas.setAttribute('role', 'img');
  canvas.setAttribute('aria-label', say('Plane with the points of both classes', 'Plano con los puntos de las dos clases'));
  const start = [[120, 110, 0], [170, 180, 0], [90, 240, 0], [210, 130, 0], [150, 300, 0], [250, 210, 0], [300, 120, 0],
    [430, 330, 1], [500, 260, 1], [380, 390, 1], [540, 370, 1], [460, 420, 1], [330, 300, 1], [400, 200, 1]];
  let points = [...start];
  const status = el('p', { className: 'cv-status' });
  const draw = () => {
    const { k } = ui.values;
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, W, H);
    if (points.length) {
      for (let y = 0; y < H; y += STEP) {
        for (let x = 0; x < W; x += STEP) {
          const near = points.map((p) => [(p[0] - x) ** 2 + (p[1] - y) ** 2, p[2]]).sort((a, b) => a[0] - b[0]).slice(0, k);
          const ones = near.filter((n) => n[1]).length;
          const [r, g, b] = COLORS[ones > near.length / 2 ? 1 : 0];
          ctx.fillStyle = `rgba(${r},${g},${b},0.45)`;
          ctx.fillRect(x, y, STEP, STEP);
        }
      }
    }
    for (const [x, y, c] of points) {
      ctx.beginPath();
      ctx.arc(x, y, 6, 0, 2 * Math.PI);
      ctx.fillStyle = `rgb(${COLORS[c]})`;
      ctx.fill();
      ctx.lineWidth = 2;
      ctx.strokeStyle = '#fff';
      ctx.stroke();
    }
    const n = [0, 1].map((c) => points.filter((p) => p[2] === c).length);
    status.textContent = say(`Points: ${n[0]} green, ${n[1]} red`, `Puntos: ${n[0]} verdes, ${n[1]} rojos`);
  };
  const ui = buildControls([
    { id: 'k', label: say('Neighbors K', 'Vecinos K'), value: 3, min: 1, max: 15, step: 2 },
    { id: 'c', label: say('Class of the next point', 'Clase del siguiente punto'), value: 0, options: say(['0 (green)', '1 (red)'], ['0 (verde)', '1 (rojo)']) }], draw);
  const clear = el('button', { type: 'button', className: 'cv-reset', textContent: say('Remove all the points', 'Quitar todos los puntos') });
  clear.addEventListener('click', () => { points = []; draw(); });
  ui.box.append(clear);
  ui.box.querySelector('.cv-reset').addEventListener('click', () => { points = [...start]; draw(); });
  canvas.addEventListener('click', (e) => {
    const box = canvas.getBoundingClientRect();
    points.push([((e.clientX - box.left) * W) / box.width, ((e.clientY - box.top) * H) / box.height, ui.values.c]);
    draw();
  });
  canvas.style.cursor = 'crosshair';
  root.append(el('div', { className: 'cv-stage' }, canvas), ui.box, status, el('p', { className: 'cv-note', textContent: say(
    'Click on the plane to add points. The example trains with K = 3 and K = 15; it opens empty, here there are some points to begin with.',
    'Haz clic en el plano para añadir puntos. El ejemplo entrena con K = 3 y K = 15; se abre vacío, y aquí hay algunos puntos para empezar.') }));
  draw();
}

for (const root of document.querySelectorAll('.cv-demo')) {
  const name = root.dataset.demo;
  if (name === 'scene') { sceneDemo(root, root.dataset.scene); continue; }
  if (name === 'lens') lensDemo(root);
  else if (name === 'knn') knnDemo(root);
  else if (IMAGE_DEMOS[name]) imageDemo(root, IMAGE_DEMOS[name]);
  else if (CLOUD_DEMOS[name]) cloudDemo(root, CLOUD_DEMOS[name]);
}
