// The click of 18_05. The encoder of MobileSAM has already run on the photo of
// the example (make_segment_data.py), so only its decoder runs in the browser,
// with ONNX Runtime Web. Nothing is downloaded until the reader runs the demo.

import { asset, number, say } from './demo_tools.js';

const RUNTIME = new URL('vendor/onnxruntime/dist/ort.wasm.min.mjs', import.meta.url).href;   // brought by vendor.py
const LOW = 256;                       // side of the masks of the decoder
const TINT = [255, 40, 160];

async function load() {
  const ort = await import(RUNTIME);
  ort.env.wasm.numThreads = 1;         // more need headers that GitHub Pages does not send
  const [session, raw] = await Promise.all([
    ort.InferenceSession.create(asset('segment/decoder.onnx')),
    fetch(asset('segment/football_player.bin')).then((reply) => {
      if (!reply.ok) throw new Error('football_player.bin');
      return reply.arrayBuffer();
    })]);
  // 256 channels of 64 × 64, in 8 bits: first the scale of each one
  const scales = new Float32Array(raw, 0, 256);
  const values = Float32Array.from(new Int8Array(raw, 1024), (x, i) => x * scales[i >> 12]);
  return { engine: { ort, session, embedding: new ort.Tensor('float32', values, [1, 256, 64, 64]), point: null } };
}

// The three masks of a point, at the size of the photo and from the smallest to the largest
async function masksAt(engine, [x, y], width, height) {
  const { ort, session, embedding } = engine;
  const scale = 1024 / Math.max(width, height);
  const point = new ort.Tensor('float32', [x * scale, y * scale], [1, 2]);
  const { masks, scores } = await session.run({ embedding, point });
  // Bilinear. The masks cover a square of 1024, padded below or on the right
  const step = (scale * LOW) / 1024;
  const axis = (n) => Array.from({ length: n }, (_, i) => {
    const p = Math.max(0, (i + 0.5) * step - 0.5);
    const k = Math.min(LOW - 2, Math.floor(p));
    return [k, p - k];
  });
  const [columns, rows] = [axis(width), axis(height)];
  return [0, 1, 2].map((k) => {
    const low = masks.data.subarray(k * LOW * LOW, (k + 1) * LOW * LOW);
    const mask = new Uint8Array(width * height);
    let area = 0;
    let i = 0;
    for (const [r, b] of rows) {
      for (const [c, a] of columns) {
        const j = r * LOW + c;
        const on = (1 - b) * ((1 - a) * low[j] + a * low[j + 1]) + b * ((1 - a) * low[j + LOW] + a * low[j + LOW + 1]) > 0;
        mask[i++] = on;
        area += on;
      }
    }
    return { mask, area: (100 * area) / mask.length, score: scores.data[k] };
  }).sort((p, q) => p.area - q.area);
}

export const SEGMENT_DEMO = {
  image: 'football_player.webp', corners: [[1116, 1205]], free: true, load,
  input: say('Input: click on anything in the photo', 'Entrada: haz clic en cualquier cosa de la foto'),
  note: say('The photo of the example and its network, MobileSAM (Apache 2.0). The part that looks at the whole photo has already run; the one that answers each click runs in your browser, with another library, so its figures differ a little from those of the example. About 10 MB.',
    'La foto del ejemplo y su red, MobileSAM (Apache 2.0). La parte que mira la foto entera ya se ha ejecutado; la que responde a cada clic se ejecuta en tu navegador, con otra biblioteca, y por eso sus cifras se apartan un poco de las del ejemplo. Unos 10 MB.'),
  controls: [{ id: 'mask', label: say('Mask shown', 'Máscara mostrada'), value: 1, options: say(['1, the smallest', '2', '3, the largest'], ['1, la más pequeña', '2', '3, la más grande']) }],
  async run(engine, photo, canvas, v, { corners: [[x, y]] }) {
    const [width, height] = [photo.naturalWidth, photo.naturalHeight];
    const point = [Math.floor(x), Math.floor(y)];
    if (engine.point !== point.join()) {
      engine.masks = await masksAt(engine, point, width, height);
      engine.point = point.join();
    }
    if (canvas.width !== width) { canvas.width = width; canvas.height = height; }
    const ctx = canvas.getContext('2d', { willReadFrequently: true });
    ctx.drawImage(photo, 0, 0);
    const image = ctx.getImageData(0, 0, width, height);
    const { mask } = engine.masks[v.mask];
    for (let i = 0; i < mask.length; i++) {
      if (!mask[i]) continue;
      const c = i % width;
      const edge = (c > 1 && !mask[i - 2]) || (c < width - 2 && !mask[i + 2]) || !(mask[i - 2 * width] ?? 1) || !(mask[i + 2 * width] ?? 1);
      for (let k = 0; k < 3; k++) image.data[4 * i + k] = edge ? 255 : 0.45 * image.data[4 * i + k] + 0.55 * TINT[k];
    }
    ctx.putImageData(image, 0, 0);
    ctx.beginPath();
    ctx.arc(...point, 11, 0, 2 * Math.PI);
    ctx.fillStyle = '#3fb950';
    ctx.fill();
    ctx.lineWidth = 5;
    ctx.strokeStyle = '#000';
    ctx.stroke();
    return {
      text: say(`Three masks for the click at (${point.join(', ')})`, `Tres máscaras para el clic en (${point.join(', ')})`),
      table: [['', '1', '2', '3'], [say('Area (%)', 'Área (%)'), ...engine.masks.map((k) => number(k.area, 2))],
        [say('Score', 'Puntuación'), ...engine.masks.map((k) => number(k.score, 2))]],
    };
  },
};
