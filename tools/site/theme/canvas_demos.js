// The demos where the reader puts the data: on a canvas, or with sliders alone.
// All but the digits work without OpenCV.

import { RNG, asset, buildControls, el, loadOpenCV, number, say, scope } from './demo_tools.js';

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
    'En rojo, el intervalo que sale nítido. La marca es el plano enfocado. Sensor de 36 mm y 6000 px, como en el ejemplo.') }));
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
    { id: 'k', label: say('Neighbors k', 'Vecinos k'), value: 3, min: 1, max: 15, step: 2 },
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
    'Click on the plane to add points. The example trains with k = 3 and k = 15; it opens empty, here there are some points to begin with.',
    'Haz clic en el plano para añadir puntos. El ejemplo entrena con k = 3 y k = 15; se abre vacío, y aquí hay algunos puntos para empezar.') }));
  draw();
}

// --- k-means of 17_05: one iteration at a time -------------------------------------

function kmeansDemo(root) {
  const SIDE = 500;
  const COLORS = ['#ff4d4d', '#3fb950', '#6c8cff', '#ff5cff', '#ffe14d'];
  const canvas = el('canvas', { width: SIDE, height: SIDE });
  canvas.setAttribute('role', 'img');
  canvas.setAttribute('aria-label', say('Points, colored by cluster', 'Puntos, coloreados por grupo'));
  const status = el('p', { className: 'cv-status' });
  let rng;
  let points;
  let groups;

  // The same draws as the example: K groups of points around random centers
  function generate() {
    groups = rng.uniform(2, 6);
    const n = rng.uniform(1, 1001);
    points = [];
    for (let k = 0; k < groups; k++) {
      const center = [rng.uniform(0, SIDE), rng.uniform(0, SIDE)];
      const last = Math.floor(((k + 1) * n) / groups);
      while (points.length < last) points.push([center[0] + 25 * rng.normal(), center[1] + 25 * rng.normal()]);
    }
    for (let i = 0; i < n; i++) { const j = rng.next() % n; [points[i], points[j]] = [points[j], points[i]]; }
  }

  const far = (p, q) => (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2;
  const assign = (centers) => {
    let compactness = 0;
    const labels = points.map((p) => {
      let best = 0;
      for (let k = 1; k < centers.length; k++) if (far(p, centers[k]) < far(p, centers[best])) best = k;
      compactness += far(p, centers[best]);
      return best;
    });
    return { centers, labels, compactness };
  };

  // k-means++ picks each center far from the previous ones; then, by turns, each
  // point goes to its nearest center and each center to the mean of its points
  function cluster(k, iterations, seed) {
    const draw = new RNG(seed);
    let centers = [points[draw.uniform(0, points.length)]];
    while (centers.length < k) {
      const weights = points.map((p) => Math.min(...centers.map((c) => far(p, c))));
      let r = (draw.next() / 2 ** 32) * weights.reduce((a, b) => a + b, 0);
      let i = 0;
      while (i < points.length - 1 && r > weights[i]) r -= weights[i++];
      centers.push(points[i]);
    }
    let state = assign(centers);
    let done = 0;
    while (done < iterations) {
      const sums = centers.map(() => [0, 0, 0]);
      points.forEach((p, i) => { const s = sums[state.labels[i]]; s[0] += p[0]; s[1] += p[1]; s[2] += 1; });
      const next = sums.map((s, i) => (s[2] ? [s[0] / s[2], s[1] / s[2]] : centers[i]));
      const shift = Math.max(...next.map((c, i) => far(c, centers[i])));
      centers = next;
      state = assign(centers);
      done += 1;
      if (shift <= 1) break;
    }
    return { ...state, done };
  }

  function draw() {
    const v = ui.values;
    const k = Math.min(v.k, points.length);
    const runs = [1, 2, 3].map((seed) => cluster(k, 10, seed));
    const best = runs.reduce((a, b, i) => (b.compactness < runs[a].compactness ? i : a), 0);
    const { centers, labels, compactness, done } = cluster(k, v.iterations, best + 1);
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, SIDE, SIDE);
    points.forEach((p, i) => { ctx.fillStyle = COLORS[labels[i]]; ctx.beginPath(); ctx.arc(p[0], p[1], 2.4, 0, 2 * Math.PI); ctx.fill(); });
    ctx.lineWidth = 2;
    centers.forEach((c, i) => {
      ctx.strokeStyle = COLORS[i];
      ctx.beginPath();
      ctx.arc(c[0], c[1], 40, 0, 2 * Math.PI);
      ctx.moveTo(c[0] - 7, c[1]);
      ctx.lineTo(c[0] + 7, c[1]);
      ctx.moveTo(c[0], c[1] - 7);
      ctx.lineTo(c[0], c[1] + 7);
      ctx.stroke();
    });
    status.textContent = say(
      `${points.length} points drawn around ${groups} centers · compactness ${Math.round(compactness)} after ${done} iteration${done === 1 ? '' : 's'}${done < v.iterations ? ', and it no longer moves' : ''}`,
      `${points.length} puntos generados alrededor de ${groups} centros · compacidad ${Math.round(compactness)} tras ${done} ${done === 1 ? 'iteración' : 'iteraciones'}${done < v.iterations ? ', y ya no se mueve' : ''}`);
  }

  rng = new RNG(12345);
  generate();
  const ui = buildControls([
    { id: 'k', label: say('Clusters k', 'Grupos k'), value: groups, min: 1, max: 5 },
    { id: 'iterations', label: say('Iterations', 'Iteraciones'), value: 10, min: 0, max: 10 }], (v, id) => {
    if (id === null) { rng = new RNG(12345); generate(); }
    draw();
  });
  const other = el('button', { type: 'button', className: 'cv-reset', textContent: say('Other points', 'Otros puntos') });
  other.addEventListener('click', () => { do generate(); while (points.length < 50); draw(); });
  ui.box.append(other);
  root.append(el('div', { className: 'cv-stage cv-square' }, canvas), ui.box, status, el('p', { className: 'cv-note', textContent: say(
    'The first points are those of the example. Each circle marks a center: take the iterations to 0 and raise them one by one to see it move.',
    'Los primeros puntos son los del ejemplo. Cada círculo marca un centro: baja las iteraciones a 0 y súbelas de una en una para ver cómo se mueve.') }));
  draw();
}

// --- Kalman filter of 16_05: it follows the pointer -----------------------------------

function kalmanDemo(root) {
  const [W, H, TRAIL] = [800, 600, 100];
  const canvas = el('canvas', { width: W, height: H });
  canvas.setAttribute('role', 'img');
  canvas.setAttribute('aria-label', say('Noisy measurements in red and estimate in green', 'Medidas con ruido en rojo y estimación en verde'));
  const status = el('p', { className: 'cv-status' });
  const rng = new RNG(12345);
  let pointer = null;                    // until the reader moves it, the target goes round by itself
  let hidden = false;
  let clock = 0;
  let trails;
  let axes;                              // position and velocity: x and y are independent
  let p;                                 // covariance [pp, pv, vv], the same for both axes

  function restart() {
    axes = [[W / 2, 0], [H / 2, 0]];
    p = [1, 0, 1];
    trails = { target: [], measured: [], filtered: [] };
  }

  function step(v) {
    const [q, r] = [10 ** v.q, Math.max(v.noise ** 2, 0.01)];
    clock += 0.02;
    const target = pointer ?? [W / 2 + 280 * Math.sin(0.25 * clock), H / 2 + 200 * Math.sin(0.5 * clock)];
    // Predict: the position advances with the velocity, and the uncertainty grows
    for (const a of axes) a[0] += a[1];
    p = [p[0] + 2 * p[1] + p[2] + q, p[1] + p[2], p[2] + q];
    let measured = null;
    if (!hidden) {
      measured = target.map((x) => Math.round(x + v.noise * rng.normal()));
      // Correct: the gain says how much of the difference to believe
      const [kp, kv] = [p[0] / (p[0] + r), p[1] / (p[0] + r)];
      axes.forEach((a, i) => { const d = measured[i] - a[0]; a[0] += kp * d; a[1] += kv * d; });
      p = [(1 - kp) * p[0], (1 - kp) * p[1], p[2] - kv * p[1]];
    }
    trails.target.push(target);
    trails.measured.push(measured);
    trails.filtered.push([axes[0][0], axes[1][0]]);
    for (const trail of Object.values(trails)) if (trail.length > TRAIL) trail.shift();
  }

  function draw() {
    const ctx = canvas.getContext('2d');
    ctx.fillStyle = '#000';
    ctx.fillRect(0, 0, W, H);
    ctx.lineWidth = 3;
    for (const [name, color] of [['measured', '#ff4d4d'], ['filtered', '#3fb950']]) {
      ctx.strokeStyle = color;
      ctx.beginPath();
      let pen = false;
      for (const q of trails[name]) {
        if (!q) { pen = false; continue; }
        if (pen) ctx.lineTo(...q); else ctx.moveTo(...q);
        pen = true;
      }
      ctx.stroke();
    }
    ctx.lineWidth = 4;
    ctx.beginPath();
    ctx.arc(axes[0][0], axes[1][0], 11, 0, 2 * Math.PI);
    ctx.stroke();
    const error = (trail) => {
      const all = trail.map((q, i) => q && Math.hypot(q[0] - trails.target[i][0], q[1] - trails.target[i][1])).filter((x) => x !== null);
      return all.length ? number(all.reduce((a, b) => a + b, 0) / all.length, 1) : '–';
    };
    status.textContent = hidden
      ? say(`Hidden: it predicts with the last velocity · uncertainty ±${number(Math.sqrt(p[0]), 0)} px`, `Oculto: predice con la última velocidad · incertidumbre ±${number(Math.sqrt(p[0]), 0)} px`)
      : say(`Mean distance to the target: ${error(trails.measured)} px the measurements, ${error(trails.filtered)} px the filter`, `Distancia media al objetivo: ${error(trails.measured)} px las medidas, ${error(trails.filtered)} px el filtro`);
  }

  const ui = buildControls([
    { id: 'q', label: say('Q, distrust of the model', 'Q, desconfianza en el modelo'), value: -2, min: -5, max: 1, step: 0.5, show: (x) => number(10 ** x, Math.max(0, Math.ceil(-x))) },
    { id: 'noise', label: say('Noise of the measurement σ (px)', 'Ruido de la medida σ (px)'), value: 8, min: 0, max: 40 }], (v, id) => { if (id === null) { pointer = null; clock = 0; restart(); } });
  const hide = el('button', { type: 'button', className: 'cv-reset' });
  const label = () => { hide.textContent = hidden ? say('Show the target', 'Mostrar el objetivo') : say('Hide the target', 'Ocultar el objetivo'); };
  hide.addEventListener('click', () => { hidden = !hidden; label(); });
  label();
  ui.box.append(hide);
  const follow = (e) => {
    const box = canvas.getBoundingClientRect();
    pointer = [((e.clientX - box.left) * W) / box.width, ((e.clientY - box.top) * H) / box.height];
  };
  canvas.addEventListener('pointermove', follow);
  canvas.addEventListener('pointerdown', follow);
  canvas.style.cursor = 'crosshair';
  canvas.style.touchAction = 'none';
  root.append(el('div', { className: 'cv-stage' }, canvas), ui.box, status, el('p', { className: 'cv-note', textContent: say(
    'Red, the noisy measurements; green, the estimate. Move the pointer over the box and the filter follows it. Hide the target, as when something covers it, and look where the estimate goes. If it lags behind on the turns, raise Q.',
    'En rojo, las medidas con ruido; en verde, la estimación. Mueve el puntero sobre el recuadro y el filtro lo seguirá. Oculta el objetivo, como cuando algo lo tapa, y mira hacia dónde va la estimación. Si se retrasa en los giros, sube Q.') }));

  restart();
  // A step every 20 ms, as the example, and only while it is on the screen
  let last = null;
  let visible = false;
  const still = matchMedia('(prefers-reduced-motion: reduce)');
  function tick(now) {
    if (!visible) { last = null; return; }
    last ??= now - 20;
    if (pointer || !still.matches) for (let n = 0; now - last >= 20; last += 20) if (n++ < 5) step(ui.values);
    draw();
    requestAnimationFrame(tick);
  }
  new IntersectionObserver(([entry]) => {
    const was = visible;
    visible = entry.isIntersecting;
    if (visible && !was) requestAnimationFrame(tick);
  }).observe(canvas);
}

// --- The digits of 18_01: the reader draws one ------------------------------------------

function digitsDemo(root) {
  const SIDE = 280;
  const pad = el('canvas', { width: SIDE, height: SIDE });
  pad.setAttribute('role', 'img');
  pad.setAttribute('aria-label', say('Box to draw a digit', 'Recuadro para dibujar un dígito'));
  pad.style.touchAction = 'none';
  pad.style.cursor = 'crosshair';
  const seen = el('canvas', { width: 20, height: 20, className: 'cv-pixels' });
  const bars = Array.from({ length: 10 }, (_, i) => {
    const [bar, value] = [el('i'), el('span')];
    return { bar, value, row: el('div', { className: 'cv-bar' }, el('b', { textContent: i }), el('div', {}, bar), value) };
  });
  const start = el('button', { type: 'button', className: 'cv-start', textContent: say('Run the demo', 'Ejecutar la demo') });
  const status = el('p', { className: 'cv-status' });
  status.setAttribute('aria-live', 'polite');
  const button = (text, action) => {
    const b = el('button', { type: 'button', className: 'cv-reset', textContent: text, disabled: true });
    b.addEventListener('click', action);
    return b;
  };
  const ink = pad.getContext('2d', { willReadFrequently: true });
  let net = null;
  let cv = null;
  let mosaic = null;                      // digits.png in gray levels, 2000 × 1000

  function clear() {
    ink.fillStyle = '#000';
    ink.fillRect(0, 0, SIDE, SIDE);
    seen.getContext('2d').clearRect(0, 0, 20, 20);
    for (const { bar, value } of bars) { bar.style.width = '0'; value.textContent = ''; }
    status.textContent = say('Draw a digit from 0 to 9', 'Dibuja un dígito del 0 al 9');
  }

  // The scores of a 20 × 20 image, fed as in training: gray levels in [0, 1]
  function scores(cell) {
    const m = scope(cv);
    const blob = m.keep(cv.blobFromImage(cell, 1 / 255));
    net.setInput(blob);
    const values = [...m.keep(net.forward()).data32F];
    m.free();
    return values;
  }

  function classify(cell, truth) {
    const values = scores(cell);
    const top = Math.max(...values);
    const powers = values.map((x) => Math.exp(x - top));
    const total = powers.reduce((a, b) => a + b, 0);
    const answer = values.indexOf(top);
    bars.forEach(({ bar, value, row }, i) => {
      const percent = (100 * powers[i]) / total;
      bar.style.width = `${percent}%`;
      value.textContent = `${number(percent, 1)} %`;
      row.classList.toggle('cv-best', i === answer);
    });
    cv.imshow(seen, cell);
    status.textContent = say(`It says ${answer}, with ${number((100 * powers[answer]) / total, 1)} %`, `Dice ${answer}, con un ${number((100 * powers[answer]) / total, 1)} %`)
      + (truth === undefined ? '' : say(` · it was a ${truth}`, ` · era un ${truth}`));
  }

  // A drawing is left like the digits of the set: 14 pixels high, 15 wide at most,
  // and with its center of mass in the center of the cell
  function read() {
    const m = scope(cv);
    const rgba = m.keep(cv.matFromImageData(ink.getImageData(0, 0, SIDE, SIDE)));
    const grey = m.mat();
    cv.cvtColor(rgba, grey, cv.COLOR_RGBA2GRAY);
    const box = cv.boundingRect(grey);
    if (box.width > 0) {
      const scale = Math.min(14 / box.height, 15 / box.width);
      const { m00, m10, m01 } = cv.moments(grey, false);
      const [small, cell] = [m.mat(), m.mat()];
      // Smoothed first, or reducing it 14 times would leave broken strokes
      cv.GaussianBlur(grey, small, new cv.Size(0, 0), 0.4 / scale);
      const move = m.keep(cv.matFromArray(2, 3, cv.CV_64F, [scale, 0, 9.86 - (scale * m10) / m00, 0, scale, 9.86 - (scale * m01) / m00]));
      cv.warpAffine(small, cell, move, new cv.Size(20, 20), cv.INTER_LINEAR);
      cv.normalize(cell, cell, 0, 255, cv.NORM_MINMAX);
      classify(cell);
    }
    m.free();
  }

  let last = null;
  const where = (e) => { const box = pad.getBoundingClientRect(); return [((e.clientX - box.left) * SIDE) / box.width, ((e.clientY - box.top) * SIDE) / box.height]; };
  let drawn = false;                      // the first stroke after a digit of the set replaces it
  pad.addEventListener('pointerdown', (e) => {
    if (!net) return;
    if (!drawn) clear();
    drawn = true;
    pad.setPointerCapture(e.pointerId);
    last = where(e);
    stroke(last);
  });
  pad.addEventListener('pointermove', (e) => { if (last) { const p = where(e); stroke(p); last = p; } });
  const end = () => { if (last) { last = null; read(); } };
  pad.addEventListener('pointerup', end);
  pad.addEventListener('pointercancel', end);
  function stroke(p) {
    ink.strokeStyle = '#fff';
    ink.lineWidth = 26;
    ink.lineCap = 'round';
    ink.beginPath();
    ink.moveTo(...last);
    ink.lineTo(...p);
    ink.stroke();
  }

  // The test set is the right half of the mosaic: 50 columns, and 5 rows per digit
  const cellAt = (i) => mosaic.roi(new cv.Rect(1000 + 20 * (i % 50), 20 * Math.floor(i / 50), 20, 20));
  const truthOf = (i) => Math.floor(i / 250);
  function example() {
    const i = Math.floor(2500 * Math.random());
    const view = cellAt(i);
    const cell = view.clone();
    view.delete();
    drawn = false;
    classify(cell, truthOf(i));
    ink.imageSmoothingEnabled = false;
    ink.drawImage(seen, 0, 0, SIDE, SIDE);
    cell.delete();
  }

  async function test() {
    for (const b of buttons) b.disabled = true;
    let right = 0;
    for (let i = 0; i < 2500; i++) {
      const view = cellAt(i);
      const cell = view.clone();
      const values = scores(cell);
      right += values.indexOf(Math.max(...values)) === truthOf(i);
      view.delete();
      cell.delete();
      if (i % 100 === 99) {
        status.textContent = say(`Test set: ${right} right of ${i + 1} (${number((100 * right) / (i + 1), 2)} %)`, `Conjunto de test: ${right} aciertos de ${i + 1} (${number((100 * right) / (i + 1), 2)} %)`);
        await new Promise((r) => { setTimeout(r); });
      }
    }
    for (const b of buttons) b.disabled = false;
  }

  const buttons = [button(say('Erase', 'Borrar'), () => { drawn = false; clear(); }),
    button(say('A digit of the test set', 'Un dígito del conjunto de test'), example),
    button(say('Classify the 2500 of the test set', 'Clasificar los 2500 del conjunto de test'), test)];
  start.addEventListener('click', async () => {
    start.disabled = true;
    start.textContent = say('Loading OpenCV…', 'Cargando OpenCV…');
    try {
      const image = el('img', { src: asset('digits_read.webp') });
      const network = fetch(asset('digits_cnn.onnx')).then((reply) => { if (!reply.ok) throw new Error('digits_cnn.onnx'); return reply.arrayBuffer(); });
      const [loaded, raw] = await Promise.all([loadOpenCV(), network, image.decode()]);
      cv = loaded.cv;
      cv.FS_createDataFile('/', 'digits_cnn.onnx', new Uint8Array(raw), true, false, false);
      const scratch = el('canvas', { width: image.naturalWidth, height: image.naturalHeight });
      scratch.getContext('2d').drawImage(image, 0, 0);
      mosaic = cv.imread(scratch);
      cv.cvtColor(mosaic, mosaic, cv.COLOR_RGBA2GRAY);
      net = cv.readNetFromONNX('/digits_cnn.onnx');
      start.remove();
      for (const b of buttons) b.disabled = false;
      clear();
    } catch (error) {
      console.error(error);
      start.disabled = false;
      start.textContent = say('It could not be loaded. Try again', 'No se ha podido cargar. Reintentar');
    }
  });
  root.append(
    el('div', { className: 'cv-panels' },
      el('figure', {}, el('div', { className: 'cv-stage cv-square' }, pad, start), el('figcaption', { textContent: say('Draw here', 'Dibuja aquí') })),
      el('figure', {}, el('div', { className: 'cv-bars' }, ...bars.map((b) => b.row)), el('figcaption', { textContent: say('Probability of each digit', 'Probabilidad de cada dígito') })),
      el('figure', {}, el('div', { className: 'cv-stage cv-square' }, seen), el('figcaption', { textContent: say('What the network gets: 20 × 20 pixels', 'Lo que recibe la red: 20 × 20 píxeles') }))),
    el('div', { className: 'cv-controls' }, ...buttons), status, el('p', { className: 'cv-note', textContent: say(
      'The network of the example, data/digits_cnn.onnx, with the same cv::dnn module. It has only seen handwritten digits: draw a letter and it will answer with a digit all the same.',
      'La red del ejemplo, data/digits_cnn.onnx, con el mismo módulo cv::dnn. Solo ha visto dígitos manuscritos: si dibujas una letra, responderá igualmente con un dígito.') }));
  ink.fillStyle = '#000';
  ink.fillRect(0, 0, SIDE, SIDE);
}

export const CANVAS_DEMOS = { lens: lensDemo, knn: knnDemo, kmeans: kmeansDemo, kalman: kalmanDemo, digits: digitsDemo };
