// The demos with an image in and another out. Each one: `controls`, the values
// of its example, and run(), which computes `dst` and returns the text below it.

import { GREEN, RED, SHAPES, element, extractChannel, number, onValueChannel, say, scope, share } from './demo_tools.js';
import { ALGORITHM_DEMOS } from './algorithm_demos.js';
import { SEGMENT_DEMO } from './segment_demo.js';

// The two thresholds that 10_01 programs, from the pixels of each gray level
function classes(src, split) {
  const sides = [0, 1].map(() => ({ n: 0, sum: 0, squares: 0 }));
  const histogram = new Float64Array(256);
  for (const level of src.data) histogram[level] += 1;
  histogram.forEach((n, level) => {
    const side = sides[level > split ? 1 : 0];
    side.n += n;
    side.sum += n * level;
    side.squares += n * level * level;
  });
  return sides.map(({ n, sum, squares }) => ({ weight: n / src.data.length, mean: sum / n, variance: squares / n - (sum / n) ** 2 }));
}

function ridlerCalvard(cv, src) {
  let threshold = cv.mean(src)[0];
  for (let i = 0; i < 100; i++) {
    const [dark, bright] = classes(src, threshold);
    const next = (dark.mean + bright.mean) / 2;
    if (Number.isNaN(next)) break;
    const step = Math.abs(next - threshold);
    threshold = next;
    if (step < 0.05) break;
  }
  return threshold;
}

function bayesThreshold(cv, src) {
  const binary = new cv.Mat();
  const otsu = cv.threshold(src, binary, 0, 255, cv.THRESH_BINARY | cv.THRESH_OTSU);
  binary.delete();
  const [{ weight: w1, mean: m1, variance: v1 }, { weight: w2, mean: m2, variance: v2 }] = classes(src, otsu);
  const a = v1 - v2;
  const b = 2 * (m1 * v2 - m2 * v1);
  const c = v1 * m2 * m2 - v2 * m1 * m1 + 2 * v1 * v2 * Math.log((Math.sqrt(v2) * w1) / (Math.sqrt(v1) * w2));
  const root = Math.sqrt(b * b - 4 * a * c);
  return [(-b - root) / (2 * a), (-b + root) / (2 * a)].find((t) => t > m1 && t < m2) ?? null;
}

// Every demo opens with the image and the values of its example: check_demos.py
// compares both, pixel by pixel where the example shows the same window.
// `image` is what the example's run() starts from; `grey` says that it is
// already a grey level image, converted by OpenCV when the site was built.
export const IMAGE_DEMOS = {
  spaces: {
    image: 'color_wheel_rgb.webp', corners: [[486, 250]], free: true,
    controls: [
      { id: 'space', label: say('Color space', 'Espacio de color'), value: 1, options: say(['Gray', 'HSV', 'L*a*b*', 'YCrCb'], ['Gris', 'HSV', 'L*a*b*', 'YCrCb']) },
      { id: 'channel', label: say('Channel', 'Canal'), value: 1, options: say(['The three, shown as BGR', 'H · L* · Y', 'S · a* · Cr', 'V · b* · Cb'], ['Los tres, mostrados como BGR', 'H · L* · Y', 'S · a* · Cr', 'V · b* · Cb']) }],
    enabled: (v) => ({ channel: v.space > 0 }),
    run(cv, src, dst, v, { corners }) {
      const codes = [cv.COLOR_RGB2GRAY, cv.COLOR_RGB2HSV, cv.COLOR_RGB2Lab, cv.COLOR_RGB2YCrCb];
      const [x, y] = corners[0].map(Math.floor);
      const pixel = cv.matFromArray(1, 1, cv.CV_8UC3, [...src.ucharPtr(y, x)]);
      const value = new cv.Mat();
      const table = [['RGB', ...pixel.data]];
      ['HSV', 'L*a*b*', 'YCrCb'].forEach((name, i) => { cv.cvtColor(pixel, value, codes[i + 1]); table.push([name, ...value.data]); });
      pixel.delete();
      value.delete();
      cv.cvtColor(src, dst, codes[v.space]);
      if (v.space > 0 && v.channel === 0) cv.cvtColor(dst, dst, cv.COLOR_RGB2BGR);
      else if (v.space > 0) extractChannel(cv, dst, dst, v.channel - 1);
      let text = say(`Values of the pixel (${x}, ${y}). Click on the input to read another`, `Valores del píxel (${x}, ${y}). Haz clic en la entrada para leer otro`);
      if (v.space === 2) text = `${say('In 8 bits, L* is stored multiplied by 255/100, and a* and b* with 128 added', 'En 8 bits, L* se guarda multiplicado por 255/100, y a* y b* con 128 sumado')}. ${text}`;
      // V is 255 all over the wheel: without a word, the white result looks like a failure
      if (dst.channels() === 1) {
        const { minVal, maxVal } = cv.minMaxLoc(dst);
        if (minVal === 255 && maxVal === 255) text = `${say('The result is entirely white because this channel is 255 at every pixel', 'El resultado sale entero blanco porque este canal vale 255 en todos los píxeles')}. ${text}`;
      }
      return { text, table };
    },
  },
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
  convolution: {
    image: 'starry_night_read.webp', grey: true,
    controls: [
      { id: 'preset', label: say('Mask', 'Máscara'), value: 0, options: say(['Mean', 'Sobel Y (horizontal edges)', 'Sobel X (vertical edges)', 'Sharpen', 'Emboss'], ['Media', 'Sobel Y (bordes horizontales)', 'Sobel X (bordes verticales)', 'Realce', 'Relieve']) },
      { id: 'mask', label: say('Its nine numbers, to edit', 'Sus nueve números, para editarlos'), grid: [1, 1, 1, 1, 1, 1, 1, 1, 1] }],
    linked(id, ui) {
      if (id !== 'preset') return;
      ui.inputs.mask.set([[1, 1, 1, 1, 1, 1, 1, 1, 1], [-1, -2, -1, 0, 0, 0, 1, 2, 1], [-1, 0, 1, -2, 0, 2, -1, 0, 1],
        [0, -1, 0, -1, 5, -1, 0, -1, 0], [-2, -1, 0, -1, 0, 1, 0, 1, 2]][ui.values.preset]);
    },
    run(cv, src, dst, v) {
      const m = scope(cv);
      const sum = v.mask.reduce((a, b) => a + b, 0);
      const flat = Math.abs(sum) < 1e-9;
      const kernel = m.keep(cv.matFromArray(3, 3, cv.CV_32F, v.mask.map((x) => (flat ? x : x / sum))));
      const result = m.mat();
      cv.filter2D(src, result, cv.CV_32F, kernel);
      result.convertTo(dst, cv.CV_8U, flat ? 0.5 : 1, flat ? 127.5 : 0);
      m.free();
      return flat ? say('The mask adds up to 0: flat areas give 0, shown as mid-gray', 'La máscara suma 0: las zonas lisas dan 0, que se muestra en gris medio')
        : say(`The mask adds up to ${number(sum, Number.isInteger(sum) ? 0 : 2)} and is divided by it, to keep the brightness`, `La máscara suma ${number(sum, Number.isInteger(sum) ? 0 : 2)} y se divide por ello, para conservar el brillo`);
    },
  },
  bitwise: {
    corners: [[180, 200], [220, 200]], live: true,
    input: say('Input: circle 1 in red and circle 2 in green. Drag their centers', 'Entrada: círculo 1 en rojo y círculo 2 en verde. Arrastra sus centros'),
    controls: [
      { id: 'op', label: say('Operation', 'Operación'), value: 0, options: say(['AND (intersection)', 'OR (union)', 'XOR (difference)', 'NOT (circle 1 inverted)'], ['AND (intersección)', 'OR (unión)', 'XOR (diferencia)', 'NOT (círculo 1 invertido)']) },
      { id: 'r', label: say('Radius (px)', 'Radio (px)'), value: 100, min: 10, max: 180 }],
    before(cv, src, shown, v, { corners }) {
      const planes = new cv.MatVector();
      for (const c of [...corners, null]) {
        const plane = cv.Mat.zeros(400, 400, cv.CV_8UC1);
        if (c) cv.circle(plane, new cv.Point(Math.round(c[0]), Math.round(c[1])), v.r, new cv.Scalar(255), -1);
        planes.push_back(plane);
        plane.delete();
      }
      cv.merge(planes, shown);
      planes.delete();
    },
    run(cv, src, dst, v, { shown }) {
      const m = scope(cv);
      const [a, b] = [m.mat(), m.mat()];
      extractChannel(cv, shown, a, 0);
      extractChannel(cv, shown, b, 1);
      if (v.op === 3) cv.bitwise_not(a, dst);
      else [cv.bitwise_and, cv.bitwise_or, cv.bitwise_xor][v.op](a, b, dst);
      m.free();
      return say(`White pixels: ${cv.countNonZero(dst)}`, `Píxeles blancos: ${cv.countNonZero(dst)}`);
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
      { id: 'tiles', label: say('CLAHE: tiles per side', 'CLAHE: bloques por lado'), value: 8, min: 2, max: 16 }],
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
        : say('One histogram per tile, with its peaks cut', 'Un histograma por bloque, con los picos recortados');
    },
  },
  filtering: {
    image: 'shapes_read.webp', grey: true,
    controls: [
      { id: 'filter', label: say('Filter', 'Filtro'), value: 0, options: say(['Ideal low-pass', 'Butterworth low-pass', 'Ideal high-pass', 'Butterworth high-pass'], ['Paso bajo ideal', 'Paso bajo de Butterworth', 'Paso alto ideal', 'Paso alto de Butterworth']) },
      { id: 'd0', label: say('Cutoff radius D₀', 'Radio de corte D₀'), value: 30, min: 2, max: 200 },
      { id: 'n', label: say('Order n of Butterworth', 'Orden n de Butterworth'), value: 2, min: 1, max: 10 },
      { id: 'view', label: say('Show', 'Mostrar'), value: 0, options: say(['The filtered image', 'Its spectrum'], ['La imagen filtrada', 'Su espectro']) }],
    enabled: (v) => ({ n: v.filter % 2 === 1 }),
    // 750 × 750 is already a good size for the DFT, and even: no padding
    prepare(cv, src) {
      const spectrum = new cv.Mat();
      const real = new cv.Mat();
      src.convertTo(real, cv.CV_32F);
      cv.dft(real, spectrum, cv.DFT_COMPLEX_OUTPUT);
      real.delete();
      return spectrum;
    },
    run(cv, src, dst, v, { kept }) {
      const m = scope(cv);
      const [rows, cols] = [src.rows, src.cols];
      const product = m.keep(kept.clone());
      const data = product.data32F;
      const logarithm = v.view ? m.mat(rows, cols, cv.CV_32F) : null;
      for (let y = 0, i = 0; y < rows; y++) {
        const dy = Math.min(y, rows - y);
        for (let x = 0; x < cols; x++, i++) {
          const d = Math.hypot(dy, Math.min(x, cols - x));
          let h = v.filter % 2 ? 1 / (1 + (d / v.d0) ** (2 * v.n)) : Number(d <= v.d0);
          if (v.filter > 1) h = 1 - h;
          data[2 * i] *= h;
          data[2 * i + 1] *= h;
          // The frequency (0, 0) is drawn at the center
          if (logarithm) logarithm.data32F[((y + rows / 2) % rows) * cols + ((x + cols / 2) % cols)] = Math.log1p(Math.hypot(data[2 * i], data[2 * i + 1]));
        }
      }
      const filtered = m.mat();
      cv.dft(product, filtered, cv.DFT_INVERSE | cv.DFT_SCALE | cv.DFT_REAL_OUTPUT);
      if (v.view) cv.normalize(logarithm, dst, 0, 255, cv.NORM_MINMAX, cv.CV_8U);
      else filtered.convertTo(dst, cv.CV_8U, 1, v.filter > 1 ? 128 : 0);
      const { minVal, maxVal } = cv.minMaxLoc(filtered);
      const range = `${number(minVal, 1)} … ${number(maxVal, 1)}`;
      m.free();
      return v.filter > 1 ? say(`Gray levels: ${range}, shown with 128 added`, `Niveles de gris: ${range}, mostrados sumando 128`)
        : say(`Gray levels: ${range}. The original goes from 0 to 255`, `Niveles de gris: ${range}. Los de la original van de 0 a 255`);
    },
  },
  dct: {
    image: 'starry_night_read.webp', grey: true,
    controls: [{ id: 'k', label: say('Coefficients kept per side', 'Coeficientes conservados por lado'), value: 64, min: 4, max: 256, step: 4 }],
    // This build of OpenCV lacks cv::dct. The transform is C = A f Bᵀ, with the
    // cosines in the rows of A and B, and only the rows that may be kept are needed
    prepare(cv, src) {
      const [rows, cols] = [src.rows, src.cols + (src.cols % 2)];
      const padded = new cv.Mat();
      cv.copyMakeBorder(src, padded, 0, 0, 0, cols - src.cols, cv.BORDER_REPLICATE);
      const image = new cv.Mat();
      padded.convertTo(image, cv.CV_32F, 1 / 255);
      padded.delete();
      const cosines = (n) => {
        const basis = new cv.Mat(256, n, cv.CV_32F);
        for (let u = 0; u < 256; u++) {
          const scale = Math.sqrt((u ? 2 : 1) / n);
          for (let x = 0; x < n; x++) basis.data32F[u * n + x] = scale * Math.cos(((2 * x + 1) * u * Math.PI) / (2 * n));
        }
        return basis;
      };
      const [a, b, none] = [cosines(rows), cosines(cols), new cv.Mat()];
      const [half, coefficients] = [new cv.Mat(), new cv.Mat()];
      cv.gemm(a, image, 1, none, 0, half, 0);
      cv.gemm(half, b, 1, none, 0, coefficients, cv.GEMM_2_T);
      half.delete();
      return { a, b, none, image, coefficients };
    },
    run(cv, src, dst, v, { kept }) {
      const m = scope(cv);
      const { a, b, none, image, coefficients } = kept;
      const corner = m.keep(coefficients.roi(new cv.Rect(0, 0, v.k, v.k)));
      const [half, back] = [m.mat(), m.mat()];
      cv.gemm(m.keep(a.rowRange(0, v.k)), corner, 1, none, 0, half, cv.GEMM_1_T);
      cv.gemm(half, m.keep(b.rowRange(0, v.k)), 1, none, 0, back, 0);
      back.convertTo(dst, cv.CV_8U, 255);
      cv.subtract(back, image, back);
      const psnr = 10 * Math.log10((image.rows * image.cols) / cv.norm(back, cv.NORM_L2) ** 2);
      m.free();
      const kb = number((100 * v.k * v.k) / (src.rows * src.cols), 3);
      return say(`${v.k} × ${v.k} coefficients: ${kb} % of the data · PSNR ${number(psnr, 2)} dB`, `${v.k} × ${v.k} coeficientes: el ${kb} % de los datos · PSNR ${number(psnr, 2)} dB`);
    },
  },
  gabor: {
    image: 'building_facade_read.webp', grey: true,
    controls: [
      { id: 'theta', label: say('Angle θ (degrees)', 'Ángulo θ (grados)'), value: 0, min: 0, max: 175, step: 5 },
      { id: 'lambda', label: say('Wavelength λ (px)', 'Longitud de onda λ (px)'), value: 10, min: 3, max: 30 },
      { id: 'sigma', label: say('Envelope σ (px)', 'Envolvente σ (px)'), value: 4, min: 1, max: 10, step: 0.5 },
      { id: 'gamma', label: say('Aspect ratio γ', 'Relación de aspecto γ'), value: 0.5, min: 0.1, max: 1, step: 0.1 }],
    prepare: () => ({ largest: {} }),
    run(cv, src, dst, v, { kept }) {
      const m = scope(cv);
      const real = m.mat();
      src.convertTo(real, cv.CV_32F, 1 / 255);
      // cv::getGaborKernel, without its mean and divided by its L1 norm
      const kernelAt = (degrees) => {
        const kernel = m.mat(31, 31, cv.CV_32F);
        const [c, s] = [Math.cos((degrees * Math.PI) / 180), Math.sin((degrees * Math.PI) / 180)];
        for (let y = -15; y <= 15; y++) {
          for (let x = -15; x <= 15; x++) {
            const [xr, yr] = [x * c + y * s, y * c - x * s];
            kernel.data32F[(15 - y) * 31 + 15 - x] = Math.exp(-0.5 * (xr * xr + (v.gamma * yr) ** 2) / v.sigma ** 2) * Math.cos((2 * Math.PI * xr) / v.lambda);
          }
        }
        const mean = cv.mean(kernel)[0];
        kernel.convertTo(kernel, -1, 1, -mean);
        kernel.convertTo(kernel, -1, 1 / cv.norm(kernel, cv.NORM_L1), 0);
        return kernel;
      };
      const respond = (kernel) => { const out = m.mat(); cv.filter2D(real, out, cv.CV_32F, kernel); return out; };
      // As in the example, the largest response of its four angles is white or
      // black, so that the brightness of two angles can be compared
      const bank = [v.lambda, v.sigma, v.gamma].join();
      kept.largest[bank] ??= Math.max(...[0, 45, 90, 135].map((t) => cv.norm(respond(kernelAt(t)), cv.NORM_INF)));
      const kernel = kernelAt(v.theta);
      const response = respond(kernel);
      response.convertTo(dst, cv.CV_8U, 127.5 / kept.largest[bank], 127.5);
      const energy = cv.norm(response, cv.NORM_L1) / (src.rows * src.cols);
      const inset = new cv.Mat();
      cv.normalize(kernel, inset, 0, 255, cv.NORM_MINMAX, cv.CV_8U);
      cv.resize(inset, inset, new cv.Size(124, 124), 0, 0, cv.INTER_NEAREST);
      m.free();
      return { inset, text: say(`It responds to stripes at ${(v.theta + 90) % 180}° · mean absolute response ${number(1000 * energy, 2)} ‰. Below, the mask`,
        `Responde a franjas a ${(v.theta + 90) % 180}° · respuesta media en valor absoluto ${number(1000 * energy, 2)} ‰. Debajo, la máscara`) };
    },
  },
  homomorphic: {
    image: 'building_facade_read.webp', grey: true,
    input: say('Input: the photo under an uneven light', 'Entrada: la foto con una luz desigual'),
    controls: [
      { id: 'low', label: say('Gain of the illumination γ<sub>L</sub>', 'Ganancia de la iluminación γ<sub>L</sub>'), value: 0.25, min: 0, max: 1, step: 0.05 },
      { id: 'high', label: say('Gain of the reflectance γ<sub>H</sub>', 'Ganancia de la reflectancia γ<sub>H</sub>'), value: 1.4, min: 1, max: 3, step: 0.05 },
      { id: 'd0', label: say('Cutoff radius D₀', 'Radio de corte D₀'), value: 8, min: 1, max: 80 }],
    prepare(cv, src) {
      const { rows, cols } = src;
      const observed = new cv.Mat(rows, cols, cv.CV_8U);
      for (let y = 0, i = 0; y < rows; y++) {
        const dy = (y - rows * 0.18) / (rows * 0.75);
        for (let x = 0; x < cols; x++, i++) {
          const dx = (x - cols * 0.78) / (cols * 0.55);
          observed.data[i] = Math.round(src.data[i] * (0.22 + 0.78 * Math.exp(-(dx * dx + dy * dy))));
        }
      }
      const m = scope(cv);
      const [padded, logarithm, spectrum] = [m.mat(), m.mat(), new cv.Mat()];
      const [h, w] = [cv.getOptimalDFTSize(rows), cv.getOptimalDFTSize(cols)];
      cv.copyMakeBorder(observed, padded, 0, h - rows, 0, w - cols, cv.BORDER_REPLICATE);
      padded.convertTo(logarithm, cv.CV_32F, 1, 1);
      cv.log(logarithm, logarithm);
      cv.dft(logarithm, spectrum, cv.DFT_COMPLEX_OUTPUT);
      m.free();
      return { observed, spectrum };
    },
    before(cv, src, shown, v, { kept }) { kept.observed.copyTo(shown); },
    run(cv, src, dst, v, { kept }) {
      const m = scope(cv);
      const product = m.keep(kept.spectrum.clone());
      const [h, w, data] = [product.rows, product.cols, product.data32F];
      for (let y = 0, i = 0; y < h; y++) {
        const dy = Math.min(y, h - y);
        for (let x = 0; x < w; x++, i += 2) {
          const dx = Math.min(x, w - x);
          const gain = (v.high - v.low) * (1 - Math.exp(-(dx * dx + dy * dy) / (v.d0 * v.d0))) + v.low;
          data[i] *= gain;
          data[i + 1] *= gain;
        }
      }
      const filtered = m.mat();
      cv.dft(product, filtered, cv.DFT_INVERSE | cv.DFT_SCALE | cv.DFT_REAL_OUTPUT);
      cv.exp(filtered, filtered);
      // The exponential has no upper limit: 1 % is left out at each end
      const sorted = Float32Array.from(filtered.data32F).sort();
      const cut = Math.trunc(0.01 * sorted.length);
      const [low, high] = [sorted[cut], sorted[sorted.length - 1 - cut]];
      const inside = m.keep(filtered.roi(new cv.Rect(0, 0, src.cols, src.rows)));
      inside.convertTo(dst, cv.CV_8U, 255 / (high - low), (-255 * low) / (high - low));
      const region = (x, y) => new cv.Rect(Math.round(x * src.cols), Math.round(y * src.rows), Math.round(0.29 * src.cols), Math.round(0.31 * src.rows));
      const [shade, lit] = [region(0.04, 0.62), region(0.62, 0.09)];
      const mean = (image, where) => { const part = image.roi(where); const x = cv.mean(part)[0]; part.delete(); return x; };
      const contrast = (image) => {
        const [f, average, squares] = [m.mat(), m.mat(), m.mat()];
        image.convertTo(f, cv.CV_32F);
        cv.blur(f, average, new cv.Size(31, 31));
        cv.multiply(f, f, f);
        cv.blur(f, squares, new cv.Size(31, 31));
        cv.multiply(average, average, average);
        cv.subtract(squares, average, squares);
        cv.threshold(squares, squares, 0, 0, cv.THRESH_TOZERO);
        cv.sqrt(squares, squares);
        return mean(squares, shade);
      };
      const text = say(
        `Contrast in the shade: ${number(contrast(kept.observed), 1)} → ${number(contrast(dst), 1)} · light / shade: ${number(mean(kept.observed, lit) / mean(kept.observed, shade), 2)} → ${number(mean(dst, lit) / mean(dst, shade), 2)}`,
        `Contraste en la sombra: ${number(contrast(kept.observed), 1)} → ${number(contrast(dst), 1)} · luz / sombra: ${number(mean(kept.observed, lit) / mean(kept.observed, shade), 2)} → ${number(mean(dst, lit) / mean(dst, shade), 2)}`);
      m.free();
      return text;
    },
  },
  interpolation: {
    image: 'fruits.webp', corners: [[167, 308]], free: true, frame: 34,
    input: say('Input: click to choose the 34 × 34 crop', 'Entrada: haz clic para elegir el recorte de 34 × 34'),
    controls: [
      { id: 'method', label: say('Interpolation', 'Interpolación'), value: 2, options: ['INTER_NEAREST', 'INTER_LINEAR', 'INTER_CUBIC', 'INTER_LANCZOS4'] },
      { id: 'zoom', label: say('Enlargement', 'Ampliación'), value: 10, min: 2, max: 20 }],
    run(cv, src, dst, v, { corners }) {
      const m = scope(cv);
      const [x, y] = [[corners[0][0], src.cols], [corners[0][1], src.rows]].map(([c, side]) => Math.min(side - 34, Math.max(0, Math.round(c - 17))));
      const [crop, large] = [m.mat(), m.mat()];
      m.keep(src.roi(new cv.Rect(x, y, 34, 34))).convertTo(crop, cv.CV_32F);
      cv.resize(crop, large, new cv.Size(34 * v.zoom, 34 * v.zoom), 0, 0, [cv.INTER_NEAREST, cv.INTER_LINEAR, cv.INTER_CUBIC, cv.INTER_LANCZOS4][v.method]);
      large.convertTo(dst, cv.CV_8U);
      const range = (image) => {
        let [low, high] = [Infinity, -Infinity];
        for (const value of image.data32F) { if (value < low) low = value; if (value > high) high = value; }
        return `${number(low, 1)} … ${number(high, 1)}`;
      };
      const text = say(`Levels of the crop: ${range(crop)} · enlarged: ${range(large)}, before clipping to 0–255`, `Niveles del recorte: ${range(crop)} · ampliado: ${range(large)}, antes de recortar a 0–255`);
      m.free();
      return text;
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
    run(cv, src, dst, v, { corners }) {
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
        const mask = cv.matFromArray(3, 3, cv.CV_32F, [[0, -1, 0, -1, 4, -1, 0, -1, 0], [-1, -1, -1, -1, 8, -1, -1, -1, -1]][v.mask]);
        cv.filter2D(src, d, cv.CV_16S, mask);
        mask.delete();
      } else cv.Laplacian(src, d, cv.CV_16S, v.mask === 2 ? 1 : 3);
      cv.convertScaleAbs(d, dst);
      d.delete();
      return ['0 −1 0 · −1 4 −1 · 0 −1 0', '−1 −1 −1 · −1 8 −1 · −1 −1 −1', say('0 1 0 · 1 −4 1 · 0 1 0: 4 neighbors with the opposite sign', '0 1 0 · 1 −4 1 · 0 1 0: la de 4 vecinos con el signo contrario'), '2 0 2 · 0 −8 0 · 2 0 2'][v.mask];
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
      { id: 'votes', label: say('Votes (param2)', 'Votos (param2)'), value: 30, min: 5, max: 200 }],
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
      { id: 'method', label: say('Method', 'Método'), value: 0, options: ['BINARY', 'BINARY_INV', 'TRUNC', 'TOZERO', 'TOZERO_INV', 'OTSU', 'TRIANGLE', 'ADAPTIVE', 'RIDLER-CALVARD', 'BAYES'] },
      { id: 'thresh', label: say('Threshold', 'Umbral'), value: 127, min: 0, max: 255 },
      { id: 'block', label: say('Window (blockSize)', 'Ventana (blockSize)'), value: 11, min: 3, max: 101, step: 2 },
      { id: 'c', label: say('Constant C', 'Constante C'), value: 2, min: -10, max: 20 }],
    enabled: (v) => ({ thresh: v.method < 5, block: v.method === 7, c: v.method === 7 }),
    run(cv, src, dst, v) {
      if (v.method === 7) {
        cv.adaptiveThreshold(src, dst, 255, cv.ADAPTIVE_THRESH_GAUSSIAN_C, cv.THRESH_BINARY, v.block, v.c);
        return say('One threshold per pixel, from its own window', 'Un umbral por píxel, calculado en su ventana');
      }
      if (v.method > 7) {
        const used = (v.method === 8 ? ridlerCalvard : bayesThreshold)(cv, src);
        if (used === null) { src.copyTo(dst); return say('No threshold: the two normals do not cross', 'Sin umbral: las dos normales no se cruzan'); }
        cv.threshold(src, dst, Math.floor(used), 255, cv.THRESH_BINARY);
        return v.method === 8 ? say(`Midpoint of the two means, when it stops moving: ${number(used, 2)}`, `Punto medio de las dos medias, cuando deja de moverse: ${number(used, 2)}`)
          : say(`Where the normals of the two classes cross: ${number(used, 2)}`, `Donde se cruzan las normales de las dos clases: ${number(used, 2)}`);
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
  hitmiss: {
    image: 'shapes_read.webp', grey: true,
    controls: [
      { id: 'corner', label: say('Corner', 'Esquina'), value: 0, options: say(['Top left', 'Top right', 'Bottom left', 'Bottom right'], ['Superior izquierda', 'Superior derecha', 'Inferior izquierda', 'Inferior derecha']) },
      { id: 'angle', label: say('Rotation (degrees)', 'Giro (grados)'), value: 0, min: 0, max: 45 }],
    run(cv, src, dst, v) {
      const m = scope(cv);
      const [binary, found] = [m.mat(), m.mat()];
      cv.threshold(src, binary, 127, 255, cv.THRESH_BINARY_INV);
      if (v.angle) {
        const rotation = m.keep(cv.getRotationMatrix2D(new cv.Point(src.cols / 2, src.rows / 2), v.angle, 1));
        const straight = m.keep(binary.clone());
        cv.warpAffine(straight, binary, rotation, new cv.Size(src.cols, src.rows), cv.INTER_NEAREST);
      }
      const mask = [[-1, -1, -1, -1, 1, 1, -1, 1, 1], [-1, -1, -1, 1, 1, -1, 1, 1, -1], [-1, 1, 1, -1, 1, 1, -1, -1, -1], [1, 1, -1, 1, 1, -1, -1, -1, -1]][v.corner];
      cv.morphologyEx(binary, found, cv.MORPH_HITMISS, m.keep(cv.matFromArray(3, 3, cv.CV_8S, mask)));
      cv.cvtColor(binary, dst, cv.COLOR_GRAY2RGB);
      let n = 0;
      found.data.forEach((value, i) => {
        if (!value) return;
        n += 1;
        cv.circle(dst, new cv.Point(i % found.cols, Math.floor(i / found.cols)), 12, RED, 2);
      });
      m.free();
      return say(`Matches: ${n}. Rotate the image and the staircases of the edges begin to match`, `Coincidencias: ${n}. Gira la imagen y empezarán a coincidir los escalones de los bordes`);
    },
  },
  flood: {
    image: 'fruits.webp', corners: [[400, 350]], free: true,
    input: say('Input: click to choose the seed', 'Entrada: haz clic para elegir la semilla'),
    controls: [
      { id: 'low', label: say('Lower tolerance', 'Tolerancia inferior'), value: 20, min: 0, max: 255 },
      { id: 'up', label: say('Upper tolerance', 'Tolerancia superior'), value: 20, min: 0, max: 255 },
      { id: 'mode', label: say('Compare with', 'Comparar con'), value: 0, options: say(['The seed (fixed range)', 'The neighbor (floating range)'], ['La semilla (rango fijo)', 'El vecino (rango flotante)']) },
      { id: 'n', label: say('Neighbors', 'Vecinos'), value: 0, options: ['4', '8'] }],
    run(cv, src, dst, v, { corners }) {
      const [x, y] = corners[0].map(Math.floor);
      const mask = cv.Mat.zeros(src.rows + 2, src.cols + 2, cv.CV_8UC1);
      src.copyTo(dst);
      const area = cv.floodFill(dst, mask, new cv.Point(x, y), new cv.Scalar(203, 0, 23), new cv.Rect(0, 0, 0, 0),
        new cv.Scalar(v.low, v.low, v.low), new cv.Scalar(v.up, v.up, v.up), (v.n ? 8 : 4) + (255 << 8) + (v.mode ? 0 : cv.FLOODFILL_FIXED_RANGE));
      mask.delete();
      return say(`Filled ${area} pixels from (${x}, ${y})`, `Rellenados ${area} píxeles desde (${x}, ${y})`);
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
  watershed: {
    image: 'coins_overlap.webp',
    controls: [
      { id: 'fraction', label: say('Threshold of the distance (fraction of the maximum)', 'Umbral de la distancia (fracción del máximo)'), value: 0.5, min: 0.05, max: 0.95, step: 0.05 },
      { id: 'fill', label: say('Fill the holes first', 'Rellenar antes los huecos'), value: 1, options: say(['No', 'Yes'], ['No', 'Sí']) },
      { id: 'view', label: say('Show', 'Mostrar'), value: 0, options: say(['Lines on the photo', 'Regions', 'Distance transform', 'Markers'], ['Líneas sobre la foto', 'Regiones', 'Transformada de distancia', 'Marcadores']) }],
    run(cv, src, dst, v) {
      const m = scope(cv);
      const [grey, clean, background, distance, sure, unknown, markers] = Array.from({ length: 7 }, () => m.mat());
      cv.cvtColor(src, grey, cv.COLOR_RGB2GRAY);
      cv.threshold(grey, clean, 0, 255, cv.THRESH_BINARY_INV | cv.THRESH_OTSU);
      const disk = m.keep(cv.getStructuringElement(cv.MORPH_ELLIPSE, new cv.Size(3, 3)));
      cv.morphologyEx(clean, clean, cv.MORPH_OPEN, disk, new cv.Point(-1, -1), 2);
      let holes = 0;
      if (v.fill) {
        const contours = m.keep(new cv.MatVector());
        const hierarchy = m.mat();
        cv.findContours(clean, contours, hierarchy, cv.RETR_CCOMP, cv.CHAIN_APPROX_SIMPLE);
        for (let i = 0; i < contours.size(); i++) {
          if (hierarchy.data32S[4 * i + 3] === -1) continue;
          cv.drawContours(clean, contours, i, new cv.Scalar(255), -1);
          holes += 1;
        }
      }
      cv.dilate(clean, background, disk, new cv.Point(-1, -1), 3);
      cv.distanceTransform(clean, distance, cv.DIST_L2, 5);
      cv.threshold(distance, sure, v.fraction * cv.minMaxLoc(distance).maxVal, 255, cv.THRESH_BINARY);
      sure.convertTo(sure, cv.CV_8U);
      cv.subtract(background, sure, unknown);
      const n = cv.connectedComponents(sure, markers) - 1;
      for (let i = 0; i < markers.data32S.length; i++) markers.data32S[i] = unknown.data[i] ? 0 : markers.data32S[i] + 1;
      cv.watershed(src, markers);
      if (v.view === 2) cv.normalize(distance, dst, 0, 255, cv.NORM_MINMAX, cv.CV_8U);
      else if (v.view === 3) sure.copyTo(dst);
      else {
        const count = n + 2;
        const palette = m.keep(cv.matFromArray(1, count, cv.CV_8UC3, Array.from({ length: count }, (_, i) => [Math.floor((i * 180) / count), 200, 255]).flat()));
        cv.cvtColor(palette, palette, cv.COLOR_HSV2RGB);
        if (v.view) { dst.create(src.rows, src.cols, cv.CV_8UC3); dst.setTo(new cv.Scalar(0, 0, 0, 0)); } else src.copyTo(dst);
        const [labels, out, colors] = [markers.data32S, dst.data, palette.data];
        for (let i = 0; i < labels.length; i++) {
          if (labels[i] === -1 && !v.view) { out[3 * i] = 255; out[3 * i + 1] = 0; out[3 * i + 2] = 0; }
          if (labels[i] > 1 && v.view) for (let k = 0; k < 3; k++) out[3 * i + k] = colors[3 * labels[i] + k];
        }
      }
      m.free();
      return say(`Objects: ${n} · holes filled: ${holes}`, `Objetos: ${n} · huecos rellenados: ${holes}`);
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
  hu: {
    image: 'shapes_cvt.webp', grey: true,
    controls: [
      { id: 'angle', label: say('Rotation (degrees)', 'Giro (grados)'), value: 90, min: 0, max: 360, step: 5 },
      { id: 'scale', label: say('Scale', 'Escala'), value: 0.25, min: 0.05, max: 1, step: 0.05 }],
    run(cv, src, dst, v) {
      const m = scope(cv);
      const [mass, rotated] = [m.mat(), m.mat()];
      cv.bitwise_not(src, mass);                 // the figures are dark: they must weigh, not the canvas
      const rotation = m.keep(cv.getRotationMatrix2D(new cv.Point(src.cols / 2, src.rows / 2), v.angle, 1));
      cv.warpAffine(mass, rotated, rotation, new cv.Size(src.cols, src.rows));
      cv.resize(rotated, dst, new cv.Size(0, 0), v.scale, v.scale);
      const logs = (image) => {
        const { nu20, nu11, nu02, nu30, nu21, nu12, nu03 } = cv.moments(image, false);
        const [a, b, d] = [nu30 + nu12, nu21 + nu03, nu20 - nu02];
        const [p, q] = [nu30 - 3 * nu12, 3 * nu21 - nu03];
        const [s, t] = [a * (a * a - 3 * b * b), b * (3 * a * a - b * b)];
        return [nu20 + nu02, d * d + 4 * nu11 * nu11, p * p + q * q, a * a + b * b, p * s + q * t, d * (a * a - b * b) + 4 * nu11 * a * b, q * s - p * t]
          .map((h) => number(-Math.sign(h) * Math.log10(Math.abs(h)), 4));
      };
      const table = [['', 'h1', 'h2', 'h3', 'h4', 'h5', 'h6', 'h7'], [say('Original', 'Original'), ...logs(mass)], [say('Transformed', 'Transformada'), ...logs(dst)]];
      const distance = cv.matchShapes(mass, dst, cv.CONTOURS_MATCH_I1, 0);
      m.free();
      return { table, text: say(`cv::matchShapes: ${number(distance, 6)}. The moments, as −sign(h)·log₁₀|h|:`, `cv::matchShapes: ${number(distance, 6)}. Los momentos, como −signo(h)·log₁₀|h|:`) };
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
  ...ALGORITHM_DEMOS,
  segment: SEGMENT_DEMO,
};
