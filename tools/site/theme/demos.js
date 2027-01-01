// The interactive demos of the guides. build_site.py leaves an empty
// <div class="cv-demo" data-demo="..."> in each example that has one, and
// this module fills it with an entry of image_demos.js (an image in, another
// out), of canvas_demos.js (the reader puts the data) or a 3D view.
//
// The 2D demos call the same OpenCV functions as the C++ example, through the
// WebAssembly build of OpenCV (2.4 MB), which is only fetched when the reader
// presses the button. The 3D ones draw the example's own clouds with three.js
// when they scroll into view.

import { ES, asset, buildControls, el, loadOpenCV, say } from './demo_tools.js';
import { IMAGE_DEMOS } from './image_demos.js';
import { CANVAS_DEMOS } from './canvas_demos.js';

// --- 2D: an image in, another out ------------------------------------------------

// Handles over the input image, that the reader drags or moves with the arrow
// keys. With `free`, a click anywhere brings the nearest one. With `frame`, each
// handle shows a square of that side around it.
function dragCorners(stage, [w, h], corners, onChange, { free, frame }) {
  const NS = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(NS, 'svg');
  svg.setAttribute('viewBox', `0 0 ${w} ${h}`);
  const outline = document.createElementNS(NS, 'polygon');
  if (corners.length > 2) svg.append(outline);
  const at = (e) => {
    const box = svg.getBoundingClientRect();
    return [((e.clientX - box.left) * w) / box.width, ((e.clientY - box.top) * h) / box.height];
  };
  const move = (i, x, y) => {
    corners[i][0] = Math.min(w - 1, Math.max(0, x));
    corners[i][1] = Math.min(h - 1, Math.max(0, y));
    place();
    onChange();
  };
  const squares = corners.map(() => {
    if (!frame) return null;
    const square = document.createElementNS(NS, 'rect');
    square.setAttribute('width', frame);
    square.setAttribute('height', frame);
    svg.append(square);
    return square;
  });
  const handles = corners.map((c, i) => {
    const dot = document.createElementNS(NS, 'circle');
    dot.setAttribute('r', Math.max(w, h) / 58);
    dot.setAttribute('tabindex', 0);
    dot.setAttribute('role', 'button');
    dot.setAttribute('aria-label', say(`Point ${i + 1}: arrow keys to move`, `Punto ${i + 1}: flechas para mover`));
    dot.addEventListener('pointerdown', (e) => {
      dot.setPointerCapture(e.pointerId);
      e.preventDefault();
      e.stopPropagation();
      dot.focus({ preventScroll: true });
    });
    dot.addEventListener('pointermove', (e) => { if (dot.hasPointerCapture(e.pointerId)) move(i, ...at(e)); });
    dot.addEventListener('keydown', (e) => {
      const n = Math.max(2, Math.round(Math.max(w, h) / 200));
      const step = { ArrowLeft: [-n, 0], ArrowRight: [n, 0], ArrowUp: [0, -n], ArrowDown: [0, n] }[e.key];
      if (step) { e.preventDefault(); move(i, c[0] + step[0], c[1] + step[1]); }
    });
    svg.append(dot);
    return dot;
  });
  if (free) {
    svg.classList.add('cv-free');
    svg.addEventListener('click', (e) => {
      if (e.target instanceof SVGCircleElement) return;
      const [x, y] = at(e);
      const far = corners.map((c) => Math.hypot(c[0] - x, c[1] - y));
      move(far.indexOf(Math.min(...far)), x, y);
    });
  }
  function place() {
    outline.setAttribute('points', corners.map((c) => c.join(',')).join(' '));
    handles.forEach((dot, i) => {
      dot.setAttribute('cx', corners[i][0]);
      dot.setAttribute('cy', corners[i][1]);
      squares[i]?.setAttribute('x', corners[i][0] - frame / 2);
      squares[i]?.setAttribute('y', corners[i][1] - frame / 2);
    });
  }
  stage.classList.add('cv-corners');
  stage.append(svg);
  place();
  return place;
}

// Runs an entry of image_demos.js: the input on the left, the result on the right
function imageDemo(root, demo) {
  const canvas = el('canvas', { hidden: true });
  canvas.setAttribute('role', 'img');
  canvas.setAttribute('aria-label', say('Result', 'Resultado'));
  const start = el('button', {
    type: 'button', className: 'cv-start', textContent: say('Run the demo', 'Ejecutar la demo'),
  });
  const right = el('div', { className: 'cv-stage' }, start, canvas);
  const status = el('p', { className: 'cv-status' });
  status.setAttribute('aria-live', 'polite');
  const table = el('table', { className: 'cv-table', hidden: true });
  const inset = el('canvas', { className: 'cv-inset', hidden: true });
  const loading = el('span', { className: 'cv-loading' });
  let picture = el('span');
  if (demo.image) {
    // The page shows a light version. The exact one, lossless and up to 3 MB,
    // is only downloaded to run the demo.
    const light = asset(demo.image.replace('.webp', '_small.webp'));
    picture = el('img', { alt: say('Input image', 'Imagen de entrada'), loading: 'lazy' });
    loading.textContent = say('Loading the image…', 'Cargando la imagen…');
    const retry = () => {
      loading.textContent = say('Loading the image…', 'Cargando la imagen…');
      picture.loading = 'eager';
      picture.src = `${light}?retry=${Date.now()}`;
    };
    picture.addEventListener('load', () => loading.remove());
    picture.addEventListener('error', () => {
      loading.textContent = say('The image could not be loaded. ', 'No se ha podido cargar la imagen. ');
      const again = el('button', { type: 'button', textContent: say('Try again', 'Reintentar') });
      again.addEventListener('click', retry);
      loading.append(again);
    });
    picture.src = light;
  } else {
    loading.textContent = say('The demo generates its input', 'La demo genera su propia entrada');
  }
  const left = el('div', { className: 'cv-stage' }, picture, loading);
  root.append(
    el('div', { className: 'cv-panels' },
      el('figure', {}, left,
        el('figcaption', { textContent: demo.input ?? say('Input', 'Entrada') })),
      el('figure', {}, right, el('figcaption', { textContent: say('Result', 'Resultado') }))),
    status, table, inset, el('p', { className: 'cv-note',
      textContent: demo.note ?? (demo.image
        ? say("The example's own image, functions and initial values, computed in your browser.",
          'La imagen, las funciones y los valores iniciales del propio ejemplo, calculados en tu navegador.')
        : say("The example's own data, functions and initial values, computed in your browser.",
          'Los datos, las funciones y los valores iniciales del propio ejemplo, calculados en tu navegador.')) }));

  let exact;
  const loadExact = () => new Promise((resolve, reject) => {
    if (!demo.image) { resolve(); return; }
    exact = el('img', { alt: picture.alt });
    exact.onload = resolve;
    exact.onerror = () => reject(new Error(demo.image));
    exact.src = asset(demo.image);
  });

  start.addEventListener('click', async () => {
    start.disabled = true;
    start.textContent = demo.load ? say('Loading the network…', 'Cargando la red…') : say('Loading OpenCV…', 'Cargando OpenCV…');
    try {
      const [{ cv, engine }] = await Promise.all([demo.load ? demo.load() : loadOpenCV(), loadExact()]);
      loading.remove();
      if (demo.load) start.textContent = say('Computing…', 'Calculando…');
      const corners = demo.corners?.map((c) => [...c]);
      const initial = Object.fromEntries(demo.controls.map((c) => [c.id, c.grid ?? c.value]));
      let input = exact;                  // what the left side shows
      let run;
      if (cv) {
        const src = new cv.Mat();
        if (exact) {
          const scratch = el('canvas', { width: exact.naturalWidth, height: exact.naturalHeight });
          scratch.getContext('2d').drawImage(exact, 0, 0);
          const rgba = cv.imread(scratch);
          cv.cvtColor(rgba, src, demo.grey ? cv.COLOR_RGBA2GRAY : cv.COLOR_RGBA2RGB);
          rgba.delete();
        }
        const dst = new cv.Mat();
        // What does not depend on the controls is computed once
        const kept = demo.prepare?.(cv, src);
        // Some examples degrade the image, or generate it: the left side shows that
        const shown = demo.before && new cv.Mat();
        if (demo.before) {
          input = el('canvas');
          demo.before(cv, src, shown, initial, { corners, kept });
          cv.imshow(input, shown);
        }
        run = (v) => {
          if (demo.before && demo.live) { demo.before(cv, src, shown, v, { corners, kept }); cv.imshow(input, shown); }
          const reply = demo.run(cv, src, dst, v, { corners, kept, shown });
          cv.imshow(canvas, dst);
          return reply;
        };
      } else run = (v) => demo.run(engine, exact, canvas, v, { corners });
      picture.replaceWith(input);
      let queued = false;
      let stale = false;
      const update = () => {
        stale = true;
        if (queued) return;               // one run per frame, however fast the slider moves
        queued = true;
        root.dataset.busy = 'yes';
        requestAnimationFrame(async () => {
          while (stale) {
            stale = false;
            let reply;
            try {
              reply = run(ui.values);
              if (reply instanceof Promise) reply = await reply;
            } catch (error) {
              console.error(error);
              reply = say('It could not be computed with these values', 'No se ha podido calcular con estos valores');
            }
            if (typeof reply === 'string') reply = { text: reply };
            status.textContent = reply.text;
            table.hidden = !reply.table;
            table.textContent = '';
            for (const [i, row] of (reply.table ?? []).entries()) {
              table.append(el('tr', {}, ...row.map((x, k) => el(i && k ? 'td' : 'th', { textContent: x }))));
            }
            inset.hidden = !reply.inset;
            if (reply.inset) { cv.imshow(inset, reply.inset); reply.inset.delete(); }
          }
          queued = false;
          delete root.dataset.busy;
          if (demo.enabled) {
            for (const [id, on] of Object.entries(demo.enabled(ui.values))) ui.inputs[id].input.disabled = !on;
          }
        });
      };
      let place = null;
      const ui = buildControls(demo.controls, (values, id) => {
        if (id === null && corners) { corners.forEach((c, i) => { [c[0], c[1]] = demo.corners[i]; }); place(); }
        demo.linked?.(id, ui);
        update();
      });
      if (corners) {
        const size = [input.naturalWidth || input.width, input.naturalHeight || input.height];
        place = dragCorners(left, size, corners, update, demo);
      }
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
      'En rojo, la nube origen; en verde, la de destino. El deslizador aplica la transformación que calcula el ejemplo. Arrastra para girar, y usa la rueda o pellizca para acercar.'),
  },
  head: {
    clouds: [{ file: 'head.bin', color: null }],
    size: 0.6,
    note: say('100 000 points, colored by height. Drag to rotate, wheel or pinch to zoom.',
      '100 000 puntos, coloreados por altura. Arrastra para girar, y usa la rueda o pellizca para acercar.'),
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
    'Arrastra para girar, usa la rueda o pellizca para acercar, y arrastra con el botón derecho para desplazar.') }));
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

for (const root of document.querySelectorAll('.cv-demo')) {
  const name = root.dataset.demo;
  if (name === 'scene') { sceneDemo(root, root.dataset.scene); continue; }
  if (CANVAS_DEMOS[name]) CANVAS_DEMOS[name](root);
  else if (IMAGE_DEMOS[name]) imageDemo(root, IMAGE_DEMOS[name]);
  else if (CLOUD_DEMOS[name]) cloudDemo(root, CLOUD_DEMOS[name]);
}
