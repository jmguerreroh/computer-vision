// The demos of the examples that write the whole algorithm themselves, because
// OpenCV does not have it: the same steps here, in the same order. They have the
// format of image_demos.js.

import { RNG, number, say, scope } from './demo_tools.js';

const MAGENTA = [255, 0, 255, 255];
const round = (x, y) => [Math.round(x), Math.round(y)];

function psnr(a, b) {
  let sum = 0;
  for (let i = 0; i < a.length; i++) sum += (a[i] - b[i]) ** 2;
  return 10 * Math.log10((255 * 255 * a.length) / sum);
}

// --- 06_03: Haar wavelets ----------------------------------------------------------

const SHRINK = [
  (d) => d,
  (d, t) => (Math.abs(d) > t ? d : 0),
  (d, t) => (Math.abs(d) > t ? Math.sign(d) * (Math.abs(d) - t) : 0),
  (d, t) => (Math.abs(d) > t ? d - (t * t) / d : 0),
];

// One level in place, on the top left w × h corner
function haar(data, stride, w, h) {
  const out = new Float32Array(w * h);
  const [hw, hh] = [w / 2, h / 2];
  for (let y = 0; y < hh; y++) {
    for (let x = 0; x < hw; x++) {
      const i = 2 * y * stride + 2 * x;
      const [a, b, c, d] = [data[i], data[i + 1], data[i + stride], data[i + stride + 1]];
      out[y * w + x] = (a + b + c + d) / 2;
      out[y * w + x + hw] = (a + b - c - d) / 2;
      out[(y + hh) * w + x] = (a - b + c - d) / 2;
      out[(y + hh) * w + x + hw] = (a - b - c + d) / 2;
    }
  }
  for (let y = 0; y < h; y++) data.set(out.subarray(y * w, (y + 1) * w), y * stride);
}

function inverseHaar(data, stride, w, h, shrink, t) {
  const out = new Float32Array(w * h);
  const [hw, hh] = [w / 2, h / 2];
  for (let y = 0; y < hh; y++) {
    for (let x = 0; x < hw; x++) {
      const c = data[y * stride + x];
      const dh = shrink(data[y * stride + x + hw], t);
      const dv = shrink(data[(y + hh) * stride + x], t);
      const dd = shrink(data[(y + hh) * stride + x + hw], t);
      const i = 2 * y * w + 2 * x;
      out[i] = (c + dh + dv + dd) / 2;
      out[i + 1] = (c + dh - dv - dd) / 2;
      out[i + w] = (c - dh + dv - dd) / 2;
      out[i + w + 1] = (c - dh - dv + dd) / 2;
    }
  }
  for (let y = 0; y < h; y++) data.set(out.subarray(y * w, (y + 1) * w), y * stride);
}

const wavelet = {
  image: 'building_facade_read.webp', grey: true,
  input: say('Input: the photo with Gaussian noise, σ = 20', 'Entrada: la foto con ruido gaussiano, σ = 20'),
  controls: [
    { id: 't', label: say('Threshold T', 'Umbral T'), value: 30, min: 0, max: 120 },
    { id: 'rule', label: say('Shrinkage', 'Encogimiento'), value: 3, options: say(['None', 'Hard', 'Soft', 'Garrote'], ['Ninguno', 'Duro', 'Suave', 'Garrote']) },
    { id: 'levels', label: say('Levels', 'Niveles'), value: 3, min: 1, max: 5 },
    { id: 'view', label: say('Show', 'Mostrar'), value: 0, options: say(['The clean image', 'The coefficients kept'], ['La imagen sin ruido', 'Los coeficientes conservados']) }],
  enabled: (v) => ({ t: v.rule > 0 }),
  prepare(cv, src) {
    const noisy = new cv.Mat(src.rows, src.cols, cv.CV_8U);
    const rng = new RNG(42);
    for (let i = 0; i < noisy.data.length; i++) {
      noisy.data[i] = Math.min(255, Math.max(0, Math.round(src.data[i] + 20 * rng.normal())));
    }
    return { noisy, before: psnr(src.data, noisy.data) };
  },
  before(cv, src, shown, v, { kept }) { kept.noisy.copyTo(shown); },
  run(cv, src, dst, v, { kept }) {
    const m = scope(cv);
    const side = 2 ** v.levels;
    const [w, h] = [Math.ceil(src.cols / side) * side, Math.ceil(src.rows / side) * side];
    const [padded, image] = [m.mat(), m.mat()];
    cv.copyMakeBorder(kept.noisy, padded, 0, h - src.rows, 0, w - src.cols, cv.BORDER_REPLICATE);
    padded.convertTo(image, cv.CV_32F);
    const data = image.data32F;
    for (let k = 0; k < v.levels; k++) haar(data, w, w >> k, h >> k);
    if (v.view) {
      const [aw, ah] = [w / side, h / side];
      for (let y = 0, i = 0; y < h; y++) {
        for (let x = 0; x < w; x++, i++) {
          data[i] = x < aw && y < ah ? data[i] / side : 127.5 + 1.275 * SHRINK[v.rule](data[i], v.t);
        }
      }
    } else for (let k = v.levels - 1; k >= 0; k--) inverseHaar(data, w, w >> k, h >> k, SHRINK[v.rule], v.t);
    m.keep(image.roi(new cv.Rect(0, 0, v.view ? w : src.cols, v.view ? h : src.rows))).convertTo(dst, cv.CV_8U);
    m.free();
    return v.view ? say('Mid-gray, a detail of 0. Top left, the reduced image', 'En gris medio, un detalle de 0. Arriba a la izquierda, la imagen reducida')
      : say(`PSNR against the clean photo: ${number(kept.before, 2)} → ${number(psnr(src.data, dst.data), 2)} dB`, `PSNR frente a la foto limpia: ${number(kept.before, 2)} → ${number(psnr(src.data, dst.data), 2)} dB`);
  },
};

// --- 09_03: least squares and RANSAC -------------------------------------------------

function leastSquares(points) {
  const n = points.length;
  let [sx, sy, sxx, sxy] = [0, 0, 0, 0];
  for (const [x, y] of points) { sx += x; sy += y; sxx += x * x; sxy += x * y; }
  const d = n * sxx - sx * sx;
  const line = { m: (n * sxy - sx * sy) / d, b: (sxx * sy - sx * sxy) / d };
  line.rms = Math.sqrt(points.reduce((sum, [x, y]) => sum + (y - (line.m * x + line.b)) ** 2, 0) / n);
  line.angle = (Math.atan(line.m) * 180) / Math.PI;
  return line;
}

function ransac(points, threshold, outliers) {
  const rng = new RNG(12345);
  const iterations = Math.trunc(Math.log(1 - 0.99) / Math.log(1 - (1 - outliers) ** 2)) + 1;
  let best = [];
  for (let k = 0; k < iterations; k++) {
    const p = points[rng.uniform(0, points.length)];
    const q = points[rng.uniform(0, points.length)];
    const [dx, dy] = [q[0] - p[0], q[1] - p[1]];
    const length = Math.hypot(dx, dy);
    if (length === 0) continue;
    const near = points.filter((r) => Math.abs(dx * (r[1] - p[1]) - dy * (r[0] - p[0])) / length < threshold);
    if (near.length > best.length) best = near;
  }
  return { ...leastSquares(best), iterations, consensus: best };
}

const [VIEW_X, VIEW_Y] = [225, 345];           // the part of the photo that is shown, 290 × 215 and × 3
const moveBird = (bird, [x, y]) => bird.map((p) => [p[0] + Math.round((x - 300) / 3), p[1] + Math.round((y - 97) / 3)]);

function drawPoints(cv, dst, points, color) {
  for (const [x, y] of points) cv.circle(dst, new cv.Point(3 * (x - VIEW_X), 3 * (y - VIEW_Y)), 2, color, -1);
}

const fit = {
  image: 'building_facade_read.webp', grey: true, corners: [[300, 97]], free: true,
  input: say('Input: the cornice in green and the bird in red. Drag the bird', 'Entrada: la cornisa en verde y el pájaro en rojo. Arrastra el pájaro'),
  controls: [
    { id: 'method', label: say('Method', 'Método'), value: 0, options: say(['Least squares', 'RANSAC'], ['Mínimos cuadrados', 'RANSAC']) },
    { id: 't', label: say('RANSAC: threshold (px)', 'RANSAC: umbral (px)'), value: 4, min: 0.5, max: 60, step: 0.5 },
    { id: 'e', label: say('RANSAC: expected outliers', 'RANSAC: atípicos esperados'), value: 0.5, min: 0.1, max: 0.9, step: 0.1 }],
  enabled: (v) => ({ t: v.method === 1, e: v.method === 1 }),
  prepare(cv, src) {
    const m = scope(cv);
    const edges = m.mat();
    cv.GaussianBlur(src, edges, new cv.Size(5, 5), 1.4);
    cv.Canny(edges, edges, 60, 140);
    const edge = (x, y) => edges.data[y * src.cols + x] > 0;
    const [cornice, bird] = [[], []];
    for (let x = 240; x <= 500; x++) for (let y = 525; y < 535; y++) if (edge(x, y)) { cornice.push([x, y]); break; }
    for (let y = 355; y < 400; y++) for (let x = 305; x < 345; x++) if (edge(x, y)) bird.push([x, y]);
    const view = new cv.Mat();
    cv.resize(m.keep(src.roi(new cv.Rect(VIEW_X, VIEW_Y, 290, 215))), view, new cv.Size(870, 645), 0, 0, cv.INTER_NEAREST);
    cv.cvtColor(view, view, cv.COLOR_GRAY2RGB);
    m.free();
    return { cornice, bird, view };
  },
  live: true,
  before(cv, src, shown, v, { corners, kept }) {
    kept.view.copyTo(shown);
    drawPoints(cv, shown, kept.cornice, [0, 200, 0, 255]);
    drawPoints(cv, shown, moveBird(kept.bird, corners[0]), [220, 0, 0, 255]);
  },
  run(cv, src, dst, v, { corners, kept, shown }) {
    const bird = moveBird(kept.bird, corners[0]);
    const all = [...kept.cornice, ...bird];
    const squares = leastSquares(all);
    const robust = ransac(all, v.t, v.e);
    const line = v.method ? robust : squares;
    shown.copyTo(dst);
    const ends = [VIEW_X, VIEW_X + 290].map((x) => new cv.Point(3 * (x - VIEW_X), Math.round(3 * (line.m * x + line.b - VIEW_Y))));
    cv.line(dst, ends[0], ends[1], MAGENTA, 2, cv.LINE_AA);
    const inside = robust.consensus.filter((p) => bird.includes(p)).length;
    return say(
      `Least squares: ${number(squares.angle, 2)}°, error ${number(squares.rms, 2)} px · RANSAC: ${number(robust.angle, 2)}° in ${robust.iterations} iterations, consensus of ${robust.consensus.length} points, ${inside} from the bird`,
      `Mínimos cuadrados: ${number(squares.angle, 2)}°, error ${number(squares.rms, 2)} px · RANSAC: ${number(robust.angle, 2)}° en ${robust.iterations} iteraciones, consenso de ${robust.consensus.length} puntos, ${inside} del pájaro`);
  },
};

// --- 09_04: active contour, greedy algorithm of Williams and Shah ----------------------

const POINTS = 80;

function normalizeTerm(term, least = 0) {
  const low = Math.min(...term);
  const range = Math.max(Math.max(...term) - low, least);
  for (let k = 0; k < term.length; k++) term[k] = range > 0 ? (term[k] - low) / range : 0;
}

const gapTo = (p, q) => Math.hypot(p[0] - q[0], p[1] - q[1]);

function greedy(curve, strength, alpha, beta, gamma) {
  const n = curve.length;
  let spacing = 0;
  for (let i = 0; i < n; i++) spacing += gapTo(curve[(i + 1) % n], curve[i]);
  spacing /= n;
  let moved = 0;
  for (let i = 0; i < n; i++) {
    const [previous, next] = [curve[(i + n - 1) % n], curve[(i + 1) % n]];
    const [places, continuity, curvature, image] = [[], [], [], []];
    for (let dy = -2; dy <= 2; dy++) {
      for (let dx = -2; dx <= 2; dx++) {
        const x = Math.min(Math.max(Math.fround(curve[i][0] + dx), 1), strength.cols - 2);
        const y = Math.min(Math.max(Math.fround(curve[i][1] + dy), 1), strength.rows - 2);
        places.push([x, y]);
        continuity.push((spacing - gapTo([x, y], previous)) ** 2);
        curvature.push((previous[0] - 2 * x + next[0]) ** 2 + (previous[1] - 2 * y + next[1]) ** 2);
        image.push(-strength.data[Math.round(y) * strength.cols + Math.round(x)]);
      }
    }
    normalizeTerm(continuity);
    normalizeTerm(curvature);
    normalizeTerm(image, 0.02);
    let [best, least] = [0, Infinity];
    for (let k = 0; k < places.length; k++) {
      const energy = alpha * continuity[k] + beta[i] * curvature[k] + gamma * image[k];
      if (energy < least) { least = energy; best = k; }
    }
    if (places[best][0] !== curve[i][0] || places[best][1] !== curve[i][1]) moved += 1;
    curve[i] = places[best];
  }
  return moved;
}

function evolve(curve, strength, alpha, beta, gamma, limit) {
  let twoAgo = '';
  let oneAgo = curve.join();
  for (let i = 1; i <= limit; i++) {
    const moved = greedy(curve, strength, alpha, beta, gamma);
    const now = curve.join();
    if (moved < 0.02 * POINTS || now === twoAgo) return i;
    [twoAgo, oneAgo] = [oneAgo, now];
  }
  return limit;
}

function findCorners(curve, strength) {
  const n = curve.length;
  const turn = curve.map((p, i) => {
    const [a, b] = [curve[(i + n - 1) % n], curve[(i + 1) % n]];
    const [u, v] = [gapTo(p, a), gapTo(b, p)];
    return u && v ? Math.hypot((p[0] - a[0]) / u - (b[0] - p[0]) / v, (p[1] - a[1]) / u - (b[1] - p[1]) / v) : 0;
  });
  return curve.map(([x, y], i) => turn[i] >= turn[(i + n - 1) % n] && turn[i] >= turn[(i + 1) % n] && turn[i] > 0.25
    && strength.data[Math.round(y) * strength.cols + Math.round(x)] > 0.35);
}

const snake = {
  image: 'shapes_read.webp', grey: true, corners: [[550, 550]], free: true,
  input: say('Input: click to place the starting circle', 'Entrada: haz clic para colocar el círculo inicial'),
  controls: [
    { id: 'radius', label: say('Radius of the circle (px)', 'Radio del círculo (px)'), value: 100, min: 20, max: 250 },
    { id: 'alpha', label: say('α, continuity', 'α, continuidad'), value: 1, min: 0, max: 3, step: 0.1 },
    { id: 'beta', label: say('β, curvature', 'β, curvatura'), value: 1, min: 0, max: 3, step: 0.1 },
    { id: 'gamma', label: say('γ, image', 'γ, imagen'), value: 1.2, min: 0, max: 3, step: 0.1 },
    { id: 'corners', label: say('β = 0 at the corners', 'β = 0 en las esquinas'), value: 0, options: say(['No', 'Yes'], ['No', 'Sí']) },
    { id: 'limit', label: say('Stop at iteration', 'Parar en la iteración'), value: 400, min: 0, max: 400 }],
  prepare(cv, src) {
    const m = scope(cv);
    const [smooth, gx, gy, strength] = [m.mat(), m.mat(), m.mat(), m.mat()];
    src.convertTo(smooth, cv.CV_32F);
    cv.GaussianBlur(smooth, smooth, new cv.Size(61, 61), 10);
    cv.Sobel(smooth, gx, cv.CV_32F, 1, 0, 3);
    cv.Sobel(smooth, gy, cv.CV_32F, 0, 1, 3);
    cv.magnitude(gx, gy, strength);
    cv.normalize(strength, strength, 0, 1, cv.NORM_MINMAX);
    const kept = { rows: src.rows, cols: src.cols, data: Float32Array.from(strength.data32F) };
    m.free();
    return kept;
  },
  run(cv, src, dst, v, { corners: [center], kept }) {
    const curve = Array.from({ length: POINTS }, (_, i) => {
      const t = (2 * Math.PI * i) / POINTS;
      return [Math.fround(center[0] + v.radius * Math.cos(t)), Math.fround(center[1] + v.radius * Math.sin(t))];
    });
    const flat = Array(POINTS).fill(v.beta);
    const first = evolve(curve, kept, v.alpha, flat, v.gamma, v.limit);
    let marks = [];
    let second = 0;
    if (v.corners && first < v.limit) {
      marks = findCorners(curve, kept);
      second = evolve(curve, kept, v.alpha, flat.map((b, i) => (marks[i] ? 0 : b)), v.gamma, v.limit - first);
    }
    cv.cvtColor(src, dst, cv.COLOR_GRAY2RGB);
    cv.circle(dst, new cv.Point(...round(...center)), v.radius, [160, 160, 160, 255], 1, cv.LINE_AA);
    for (let i = 0; i < POINTS; i++) {
      cv.line(dst, new cv.Point(...round(...curve[i])), new cv.Point(...round(...curve[(i + 1) % POINTS])), MAGENTA, 2, cv.LINE_AA);
    }
    marks.forEach((mark, i) => { if (mark) cv.circle(dst, new cv.Point(...round(...curve[i])), 6, [0, 200, 0, 255], 2, cv.LINE_AA); });
    const n = marks.filter(Boolean).length;
    return v.corners ? say(`${first} iteration${first === 1 ? '' : 's'}, and ${second} more with ${n} point${n === 1 ? '' : 's'} without curvature`, `${first} ${first === 1 ? 'iteración' : 'iteraciones'}, y ${second} más con ${n} ${n === 1 ? 'punto' : 'puntos'} sin curvatura`)
      : say(`${first} iteration${first === 1 ? '' : 's'}`, `${first} ${first === 1 ? 'iteración' : 'iteraciones'}`);
  },
};

// --- 10_04: split and merge ------------------------------------------------------------

const splitmerge = {
  image: 'coins_read.webp', grey: true,
  controls: [
    { id: 'split', label: say('Split: maximum distance to the mean', 'División: distancia máxima a la media'), value: 20, min: 4, max: 100 },
    { id: 'merge', label: say('Merge: difference of means', 'Fusión: diferencia de medias'), value: 8, min: 1, max: 60 },
    { id: 'least', label: say('Smallest block', 'Bloque mínimo'), value: 0, options: ['4 × 4', '8 × 8', '16 × 16', '32 × 32'] },
    { id: 'view', label: say('Show', 'Mostrar'), value: 0, options: say(['Split: the quadtree', 'Merge with the same criterion', 'Merge by difference of means'], ['División: el quadtree', 'Fusión con el mismo criterio', 'Fusión por diferencia de medias']) }],
  enabled: (v) => ({ merge: v.view === 2 }),
  // Sum, minimum and maximum of every block of every size, each from its four quarters
  prepare(cv, src) {
    const SIDE = 1024;
    const part = src.roi(new cv.Rect((src.cols - SIDE) / 2, (src.rows - SIDE) / 2, SIDE, SIDE));
    const crop = part.clone();
    part.delete();
    const levels = { 1: { sum: Float64Array.from(crop.data), low: crop.data.slice(), high: crop.data.slice() } };
    for (let side = 2; side <= SIDE; side *= 2) {
      const [n, fine] = [SIDE / side, levels[side / 2]];
      const level = { sum: new Float64Array(n * n), low: new Uint8Array(n * n), high: new Uint8Array(n * n) };
      for (let y = 0; y < n; y++) {
        for (let x = 0; x < n; x++) {
          const i = 4 * y * n + 2 * x;
          const four = [i, i + 1, i + 2 * n, i + 2 * n + 1];
          level.sum[y * n + x] = four.reduce((s, k) => s + fine.sum[k], 0);
          level.low[y * n + x] = Math.min(...four.map((k) => fine.low[k]));
          level.high[y * n + x] = Math.max(...four.map((k) => fine.high[k]));
        }
      }
      levels[side] = level;
    }
    return { SIDE, crop, levels };
  },
  run(cv, src, dst, v, { kept }) {
    const { SIDE, crop, levels } = kept;
    const least = 4 * 2 ** v.least;
    const leaves = [];
    const regions = [];
    const deviation = (r) => Math.max(r.sum / r.count - r.low, r.high - r.sum / r.count);
    const pending = [[0, 0, SIDE]];
    while (pending.length) {
      const [x, y, side] = pending.pop();
      const [level, i] = [levels[side], (y / side) * (SIDE / side) + x / side];
      const region = { count: side * side, sum: level.sum[i], low: level.low[i], high: level.high[i] };
      if (side <= least || deviation(region) < v.split) { leaves.push([x, y, side]); regions.push(region); continue; }
      const half = side / 2;
      pending.push([x, y, half], [x + half, y, half], [x, y + half, half], [x + half, y + half, half]);
    }
    if (v.view === 0) {
      cv.cvtColor(crop, dst, cv.COLOR_GRAY2RGB);
      for (const [x, y, side] of leaves) cv.rectangle(dst, new cv.Point(x, y), new cv.Point(x + side - 1, y + side - 1), [200, 40, 40, 255]);
      return say(`${leaves.length} leaves`, `${leaves.length} hojas`);
    }
    const leafOf = new Int32Array(SIDE * SIDE);
    leaves.forEach(([x, y, side], i) => { for (let r = y; r < y + side; r++) leafOf.fill(i, r * SIDE + x, r * SIDE + x + side); });
    // The pairs of neighbors, once each and in order: the result depends on it
    const n = leaves.length;
    const keys = [];
    const pair = (a, b) => { if (a !== b) keys.push(Math.min(a, b) * n + Math.max(a, b)); };
    for (let y = 0, i = 0; y < SIDE; y++) {
      for (let x = 0; x < SIDE; x++, i++) {
        if (x + 1 < SIDE) pair(leafOf[i], leafOf[i + 1]);
        if (y + 1 < SIDE) pair(leafOf[i], leafOf[i + SIDE]);
      }
    }
    const pairs = Float64Array.from(keys).sort().filter((k, i, all) => k !== all[i - 1]);
    const parent = Int32Array.from({ length: n }, (_, i) => i);
    const root = (label) => {
      while (parent[label] !== label) { parent[label] = parent[parent[label]]; label = parent[label]; }
      return label;
    };
    const join = (a, b) => ({ count: a.count + b.count, sum: a.sum + b.sum, low: Math.min(a.low, b.low), high: Math.max(a.high, b.high) });
    const accept = v.view === 1 ? (a, b) => deviation(join(a, b)) < v.split
      : (a, b) => Math.abs(a.sum / a.count - b.sum / b.count) < v.merge;
    for (let changed = true; changed;) {
      changed = false;
      for (const key of pairs) {
        const [a, b] = [root(Math.floor(key / n)), root(key % n)];
        if (a === b || !accept(regions[a], regions[b])) continue;
        const kept = Math.min(a, b);
        regions[kept] = join(regions[a], regions[b]);
        parent[Math.max(a, b)] = kept;
        changed = true;
      }
    }
    let [count, largest] = [0, 0];
    for (let i = 0; i < n; i++) {
      parent[i] = root(i);
      if (parent[i] === i) { count += 1; largest = Math.max(largest, regions[i].count); }
    }
    dst.create(SIDE, SIDE, cv.CV_8U);
    for (let y = 0, i = 0; y < SIDE; y++) {
      for (let x = 0; x < SIDE; x++, i++) {
        const here = parent[leafOf[i]];
        dst.data[i] = (x + 1 < SIDE && parent[leafOf[i + 1]] !== here) || (y + 1 < SIDE && parent[leafOf[i + SIDE]] !== here) ? 0 : 255;
      }
    }
    const area = number((100 * largest) / (SIDE * SIDE), 1);
    return say(`${n} leaves joined into ${count} regions, the largest one with ${area} % of the crop`, `${n} hojas unidas en ${count} regiones; la mayor ocupa el ${area} % del recorte`);
  },
};

// --- 11_04: thinning of Zhang and Suen ---------------------------------------------------

const thinning = {
  image: 'star_read.webp', grey: true,
  controls: [{ id: 'k', label: say('Iterations', 'Iteraciones'), value: 93, min: 0, max: 93 }],
  // The iteration that removes each pixel: with it, the slider needs no more work
  prepare(cv, src) {
    const { rows, cols } = src;
    const on = Uint8Array.from(src.data, (x) => Number(x > 127));
    const age = new Int32Array(on.length);
    const around = [-cols, -cols + 1, 1, cols + 1, cols, cols - 1, -1, -cols - 1];
    let alive = [];
    for (let y = 1; y < rows - 1; y++) for (let x = 1; x < cols - 1; x++) if (on[y * cols + x]) alive.push(y * cols + x);
    let iteration = 0;
    for (let removed = 1; removed;) {
      removed = 0;
      iteration += 1;
      for (const step of [1, 2]) {
        const out = alive.filter((i) => {
          let [neighbors, transitions] = [0, 0];
          for (let k = 0; k < 8; k++) {
            const here = on[i + around[k]];
            neighbors += here;
            if (!here && on[i + around[(k + 1) % 8]]) transitions += 1;
          }
          if (neighbors < 2 || neighbors > 6 || transitions !== 1) return false;
          const [p1, p3, p5, p7] = [0, 2, 4, 6].map((k) => on[i + around[k]]);
          return step === 1 ? !(p1 && p3 && p5) && !(p3 && p5 && p7) : !(p1 && p3 && p7) && !(p1 && p5 && p7);
        });
        for (const i of out) { on[i] = 0; age[i] = iteration; }
        removed += out.length;
        alive = alive.filter((i) => on[i]);
      }
    }
    return { age, iteration };
  },
  run(cv, src, dst, v, { kept }) {
    dst.create(src.rows, src.cols, cv.CV_8UC3);
    let left = 0;
    for (let i = 0; i < kept.age.length; i++) {
      const inside = src.data[i] > 127;
      const alive = inside && (kept.age[i] === 0 || kept.age[i] > v.k);
      left += alive;
      dst.data.set(alive ? [255, 0, 0] : inside ? [70, 70, 70] : [0, 0, 0], 3 * i);
    }
    return say(`${left} pixels left in red; in gray, those already removed. It ends after ${kept.iteration} iterations`, `Quedan ${left} píxeles, en rojo; en gris, los ya eliminados. Termina tras ${kept.iteration} iteraciones`);
  },
};

// --- 16_03: optical flow of Horn and Schunck ------------------------------------------------

const [SCENE, DISK] = [180, 34];

function hornSchunck(cv, prev, next, alpha, iterations) {
  const m = scope(cv);
  const derivative = (dx, dy) => {
    const [a, b] = [m.mat(), m.mat()];
    cv.Sobel(prev, a, cv.CV_32F, dx, dy);
    cv.Sobel(next, b, cv.CV_32F, dx, dy);
    return a.data32F.map((x, i) => (x + b.data32F[i]) / 16);
  };
  const [ix, iy] = [derivative(1, 0), derivative(0, 1)];
  m.free();
  const n = SCENE;
  const it = Float32Array.from(next.data, (x, i) => x - prev.data[i]);
  const inverse = ix.map((x, i) => 1 / (alpha * alpha + x * x + iy[i] * iy[i]));
  let [u, v, u2, v2] = [0, 0, 0, 0].map(() => new Float32Array(n * n));
  const mirror = (k) => (k < 0 ? -k : k >= n ? 2 * n - 2 - k : k);
  for (let k = 0; k < iterations; k++) {
    for (let y = 0, i = 0; y < n; y++) {
      const [up, here, down] = [mirror(y - 1) * n, y * n, mirror(y + 1) * n];
      for (let x = 0; x < n; x++, i++) {
        const [l, r] = [mirror(x - 1), mirror(x + 1)];
        const mean = (f) => (f[up + l] + f[up + r] + f[down + l] + f[down + r]) / 12 + (f[up + x] + f[down + x] + f[here + l] + f[here + r]) / 6;
        const [um, vm] = [mean(u), mean(v)];
        const common = (ix[i] * um + iy[i] * vm + it[i]) * inverse[i];
        u2[i] = um - ix[i] * common;
        v2[i] = vm - iy[i] * common;
      }
    }
    [u, v, u2, v2] = [u2, v2, u, v];
  }
  return { u, v };
}

function arrow(cv, dst, from, to, color) {
  const tip = 0.3 * Math.hypot(from[0] - to[0], from[1] - to[1]);
  const angle = Math.atan2(from[1] - to[1], from[0] - to[0]);
  const end = new cv.Point(...to);
  cv.line(dst, new cv.Point(...from), end, color, 2, cv.LINE_AA);
  for (const side of [Math.PI / 4, -Math.PI / 4]) {
    cv.line(dst, new cv.Point(...round(to[0] + tip * Math.cos(angle + side), to[1] + tip * Math.sin(angle + side))), end, color, 2, cv.LINE_AA);
  }
}

const flow = {
  input: say('Input: the first of the two frames', 'Entrada: el primero de los dos fotogramas'),
  controls: [
    { id: 'method', label: say('Method', 'Método'), value: 0, options: ['Horn-Schunck', 'Farnebäck'] },
    { id: 'alpha', label: say('α, weight of the smoothness', 'α, peso de la suavidad'), value: 8, min: 0.5, max: 60, step: 0.5 },
    { id: 'iterations', label: say('Iterations', 'Iteraciones'), value: 300, min: 10, max: 600, step: 10 },
    { id: 'shift', label: say('Motion of the disk (px)', 'Desplazamiento del disco (px)'), value: 1.5, min: 0, max: 12, step: 0.5 }],
  enabled: (v) => ({ alpha: v.method === 0, iterations: v.method === 0 }),
  // Two textures of smoothed noise: the background, and the disk that moves over it
  prepare(cv) {
    const rng = new RNG(7);
    const texture = (mean, deviation) => {
      const mat = new cv.Mat(SCENE, SCENE, cv.CV_32F);
      for (let i = 0; i < SCENE * SCENE; i++) mat.data32F[i] = rng.normal() * deviation + mean;
      cv.GaussianBlur(mat, mat, new cv.Size(0, 0), 2.2);
      return mat;
    };
    const background = texture(128, 45);
    const disk = texture(120, 55);
    const inside = (x, y, shift) => (x - 90 - shift) ** 2 + (y - 90) ** 2 <= DISK * DISK;
    const frame = (shift) => {
      const m = scope(cv);
      const move = m.keep(cv.matFromArray(2, 3, cv.CV_64F, [1, 0, shift, 0, 1, 0]));
      const [moved, all] = [m.mat(), m.keep(background.clone())];
      cv.warpAffine(disk, moved, move, new cv.Size(SCENE, SCENE), cv.INTER_LINEAR, cv.BORDER_REFLECT);
      for (let i = 0; i < SCENE * SCENE; i++) if (inside(i % SCENE, Math.floor(i / SCENE), shift)) all.data32F[i] = moved.data32F[i];
      const out = new cv.Mat();
      all.convertTo(out, cv.CV_8U);
      m.free();
      return out;
    };
    return { frame, inside, prev: frame(0) };
  },
  before(cv, src, shown, v, { kept }) { cv.resize(kept.prev, shown, new cv.Size(720, 720), 0, 0, cv.INTER_NEAREST); },
  run(cv, src, dst, v, { kept }) {
    const next = kept.frame(v.shift);
    let field;
    if (v.method === 0) field = hornSchunck(cv, kept.prev, next, v.alpha, v.iterations);
    else {
      const both = new cv.Mat();
      cv.calcOpticalFlowFarneback(kept.prev, next, both, 0.5, 3, 15, 3, 5, 1.2, 0);
      field = { u: both.data32F.filter((_, i) => i % 2 === 0), v: both.data32F.filter((_, i) => i % 2 === 1) };
      both.delete();
    }
    next.delete();
    const errors = [[0, 0], [0, 0]];
    for (let i = 0; i < SCENE * SCENE; i++) {
      const inside = kept.inside(i % SCENE, Math.floor(i / SCENE), 0);
      const error = errors[inside ? 0 : 1];
      error[0] += Math.hypot(field.u[i] - (inside ? v.shift : 0), field.v[i]);
      error[1] += 1;
    }
    cv.resize(kept.prev, dst, new cv.Size(720, 720), 0, 0, cv.INTER_NEAREST);
    dst.convertTo(dst, -1, 0.5, 110);
    cv.cvtColor(dst, dst, cv.COLOR_GRAY2RGB);
    cv.circle(dst, new cv.Point(360, 360), 4 * DISK, [40, 150, 60, 255], 2, cv.LINE_AA);
    for (let y = 4; y < SCENE; y += 9) {
      for (let x = 4; x < SCENE; x += 9) {
        const [du, dv] = [field.u[y * SCENE + x], field.v[y * SCENE + x]];
        arrow(cv, dst, [4 * x, 4 * y], round(4 * (x + 4 * du), 4 * (y + 4 * dv)), [200, 40, 40, 255]);
      }
    }
    const [inside, outside] = errors.map(([sum, n]) => number(sum / n, 2));
    return say(`Mean error: ${inside} px on the disk and ${outside} px outside. Arrows 4 times longer than the motion`, `Error medio: ${inside} px en el disco y ${outside} px fuera. Flechas 4 veces más largas que el movimiento`);
  },
};

export const ALGORITHM_DEMOS = { wavelet, fit, snake, splitmerge, thinning, flow };
