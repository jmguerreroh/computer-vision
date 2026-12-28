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

const KERNEL_SHAPES = say(['Rectangle', 'Cross', 'Ellipse'], ['Rectángulo', 'Cruz', 'Elipse']);

const IMAGE_DEMOS = {
  canny: {
    image: 'building_facade.png',
    note: say('The same grey image as the example, reduced to half its size so that it runs smoothly.',
      'La misma imagen en gris del ejemplo, reducida a la mitad para que vaya fluida.'),
    controls: [
      { id: 'low', label: say('Low threshold', 'Umbral bajo'), value: 50, min: 0, max: 300 },
      { id: 'high', label: say('High threshold', 'Umbral alto'), value: 150, min: 0, max: 300 },
      { id: 'blur', label: say('Gaussian blur 5×5, σ = 1.4', 'Suavizado gaussiano 5×5, σ = 1,4'), value: 0,
        options: say(['No', 'Yes'], ['No', 'Sí']) },
    ],
    run(cv, src, dst, v) {
      const input = new cv.Mat();
      if (v.blur) cv.GaussianBlur(src, input, new cv.Size(5, 5), 1.4);
      else src.copyTo(input);
      cv.Canny(input, dst, v.low, v.high, 3, false);
      input.delete();
      const share = ((100 * cv.countNonZero(dst)) / (dst.rows * dst.cols)).toFixed(1);
      return say(`Edge pixels: ${share} % of the image`,
        `Píxeles de borde: ${share.replace('.', ',')} % de la imagen`);
    },
  },
  threshold: {
    image: 'coins.png',
    note: say("The example's image, reduced to half its size: Otsu and Triangle may choose a value slightly different from the one the example prints.",
      'La imagen del ejemplo, reducida a la mitad: Otsu y Triangle pueden elegir un valor algo distinto del que imprime el ejemplo.'),
    controls: [
      { id: 'method', label: say('Method', 'Método'), value: 0,
        options: ['BINARY', 'BINARY_INV', 'TRUNC', 'TOZERO', 'TOZERO_INV', 'OTSU', 'TRIANGLE', 'ADAPTIVE'] },
      { id: 'thresh', label: say('Threshold', 'Umbral'), value: 127, min: 0, max: 255 },
      { id: 'block', label: say('Window (blockSize)', 'Ventana (blockSize)'), value: 11, min: 3, max: 101, step: 2 },
      { id: 'c', label: say('Constant C', 'Constante C'), value: 2, min: -10, max: 20 },
    ],
    // Only the controls the chosen method uses stay enabled
    enabled: (v) => ({ method: true, thresh: v.method < 5, block: v.method === 7, c: v.method === 7 }),
    run(cv, src, dst, v) {
      if (v.method === 7) {
        cv.adaptiveThreshold(src, dst, 255, cv.ADAPTIVE_THRESH_GAUSSIAN_C, cv.THRESH_BINARY, v.block, v.c);
        return say('One threshold per pixel, from its own window', 'Un umbral por píxel, calculado en su ventana');
      }
      const type = [cv.THRESH_BINARY, cv.THRESH_BINARY_INV, cv.THRESH_TRUNC, cv.THRESH_TOZERO,
        cv.THRESH_TOZERO_INV, cv.THRESH_BINARY | cv.THRESH_OTSU, cv.THRESH_BINARY | cv.THRESH_TRIANGLE][v.method];
      const used = cv.threshold(src, dst, v.method < 5 ? v.thresh : 0, 255, type);
      return v.method < 5 ? say(`Fixed threshold: ${used}`, `Umbral fijo: ${used}`)
        : say(`Threshold computed from the histogram: ${used}`, `Umbral calculado a partir del histograma: ${used}`);
    },
  },
  morphology: {
    image: 'horse.png',
    note: say("The example's image and its three sliders.", 'La imagen del ejemplo y sus tres deslizadores.'),
    controls: [
      { id: 'op', label: say('Operator', 'Operador'), value: 0, options: say(['Erode', 'Dilate'], ['Erosión', 'Dilatación']) },
      { id: 'shape', label: say('Structuring element', 'Elemento estructurante'), value: 0, options: KERNEL_SHAPES },
      { id: 'n', label: say('Size n (side 2n + 1)', 'Tamaño n (lado 2n + 1)'), value: 0, min: 0, max: 21 },
    ],
    run(cv, src, dst, v) {
      const side = 2 * v.n + 1;
      const shape = [cv.MORPH_RECT, cv.MORPH_CROSS, cv.MORPH_ELLIPSE][v.shape];
      const element = cv.getStructuringElement(shape, new cv.Size(side, side), new cv.Point(v.n, v.n));
      if (v.op === 0) cv.erode(src, dst, element); else cv.dilate(src, dst, element);
      element.delete();
      return say(`${side} × ${side} element`, `Elemento de ${side} × ${side}`);
    },
  },
};

function imageDemo(root, demo) {
  const picture = el('img', { src: asset(demo.image), alt: say('Input image', 'Imagen de entrada') });
  const canvas = el('canvas', { hidden: true });
  canvas.setAttribute('role', 'img');
  canvas.setAttribute('aria-label', say('Result', 'Resultado'));
  const start = el('button', {
    type: 'button', className: 'cv-start', textContent: say('Run the demo', 'Ejecutar la demo'),
  });
  const right = el('div', { className: 'cv-stage' }, start, canvas);
  const status = el('p', { className: 'cv-status' });
  status.setAttribute('aria-live', 'polite');
  root.append(
    el('div', { className: 'cv-panels' },
      el('figure', {}, el('div', { className: 'cv-stage' }, picture),
        el('figcaption', { textContent: say('Input', 'Entrada') })),
      el('figure', {}, right, el('figcaption', { textContent: say('Result', 'Resultado') }))),
    status, el('p', { className: 'cv-note', textContent: demo.note }));

  start.addEventListener('click', async () => {
    start.disabled = true;
    start.textContent = say('Loading OpenCV…', 'Cargando OpenCV…');
    try {
      const [{ cv }] = await Promise.all([loadOpenCV(), picture.decode()]);
      const scratch = el('canvas', { width: picture.naturalWidth, height: picture.naturalHeight });
      scratch.getContext('2d').drawImage(picture, 0, 0);
      const rgba = cv.imread(scratch);
      const src = new cv.Mat();
      cv.cvtColor(rgba, src, cv.COLOR_RGBA2GRAY);
      rgba.delete();
      const dst = new cv.Mat();
      let queued = false;
      const update = () => {
        if (queued) return;               // one run per frame, however fast the slider moves
        queued = true;
        requestAnimationFrame(() => {
          queued = false;
          status.textContent = demo.run(cv, src, dst, ui.values);
          cv.imshow(canvas, dst);
          if (demo.enabled) {
            for (const [id, on] of Object.entries(demo.enabled(ui.values))) ui.inputs[id].input.disabled = !on;
          }
        });
      };
      const ui = buildControls(demo.controls, update);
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
    // The pose 15_04 prints: no rotation, only this translation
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

for (const root of document.querySelectorAll('.cv-demo')) {
  const name = root.dataset.demo;
  if (IMAGE_DEMOS[name]) imageDemo(root, IMAGE_DEMOS[name]);
  else if (CLOUD_DEMOS[name]) cloudDemo(root, CLOUD_DEMOS[name]);
}
