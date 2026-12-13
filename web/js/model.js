// Clippy 3D lab. Every mesh is built from data/dims.json (1 unit = 1 mm),
// the same file tools/check_dims.py proves. The shirt gets nothing: a back plate
// sits under the fabric, the pod presses on from above and twists to lock.
// World: Y up, the fabric's top face is the XZ plane at y = 0.
// (c) 2026 the Clippy crew. Apache-2.0.
import * as THREE from 'three';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { RoomEnvironment } from 'three/addons/environments/RoomEnvironment.js';

export async function mountLab(el, ui) {
  const D = await (await fetch('data/dims.json')).json();
  const P = D.pod, BP = D.back_plate, BY = P.bayonet;
  const T = D.fabric.examples['180 gsm tee'];            // fabric shown: a regular tee
  const layer = id => P.stack.find(l => l.id === id);

  // ---------- renderer, scene, camera ----------
  const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: false });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  renderer.outputColorSpace = THREE.SRGBColorSpace;
  renderer.toneMapping = THREE.ACESFilmicToneMapping;
  renderer.toneMappingExposure = 1.05;
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = THREE.PCFSoftShadowMap;
  el.appendChild(renderer.domElement);

  const scene = new THREE.Scene();
  scene.background = new THREE.Color(0xf3f3f1);
  const pmrem = new THREE.PMREMGenerator(renderer);
  scene.environment = pmrem.fromScene(new RoomEnvironment(), 0.03).texture;

  const camera = new THREE.PerspectiveCamera(30, 1, 0.5, 2000);
  camera.position.set(78, 86, 118);
  const controls = new OrbitControls(camera, renderer.domElement);
  controls.target.set(2, 5, 6);
  controls.enableDamping = true;
  controls.minDistance = 35;
  controls.maxDistance = 320;
  controls.maxPolarAngle = Math.PI * 0.49;

  const key = new THREE.DirectionalLight(0xffffff, 2.2);
  key.position.set(-60, 120, 40);
  key.castShadow = true;
  key.shadow.mapSize.set(2048, 2048);
  Object.assign(key.shadow.camera, { left: -70, right: 70, top: 70, bottom: -70, near: 10, far: 300 });
  key.shadow.bias = -0.0004;
  scene.add(key, new THREE.HemisphereLight(0xdfe6ff, 0x20140c, 0.35));
  const rim = new THREE.DirectionalLight(0xff8a3d, 1.1);
  rim.position.set(80, 30, -90);
  scene.add(rim);

  // ---------- procedural textures ----------
  function canvasTex(w, h, draw, srgb = true, rep = [1, 1]) {
    const c = document.createElement('canvas');
    c.width = w; c.height = h;
    draw(c.getContext('2d'), w, h);
    const t = new THREE.CanvasTexture(c);
    t.wrapS = t.wrapT = THREE.RepeatWrapping;
    t.repeat.set(...rep);
    t.anisotropy = renderer.capabilities.getMaxAnisotropy();
    if (srgb) t.colorSpace = THREE.SRGBColorSpace;
    return t;
  }
  // Single-jersey knit: rows of V loops. Used as bump + roughness detail.
  const knit = canvasTex(256, 256, (g, w, h) => {
    g.fillStyle = '#808080'; g.fillRect(0, 0, w, h);
    const cols = 16, rows = 22;
    for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) {
      const x = c * w / cols, y = r * h / rows, cw = w / cols, rh = h / rows;
      const grad = g.createLinearGradient(x, y, x + cw / 2, y + rh);
      grad.addColorStop(0, '#5a5a5a'); grad.addColorStop(0.5, '#d0d0d0'); grad.addColorStop(1, '#5a5a5a');
      g.fillStyle = grad;
      g.beginPath(); g.ellipse(x + cw * 0.3, y + rh / 2, cw * 0.22, rh * 0.62, 0.45, 0, 7); g.fill();
      g.beginPath(); g.ellipse(x + cw * 0.7, y + rh / 2, cw * 0.22, rh * 0.62, -0.45, 0, 7); g.fill();
    }
  }, false, [26, 26]);
  // ---------- materials ----------
  const fabricMat = new THREE.MeshStandardMaterial({ color: 0x1f3fbf, roughness: 0.92, bumpMap: knit, bumpScale: 0.35, roughnessMap: knit, envMapIntensity: 0.3, side: THREE.DoubleSide, transparent: true });
  const nylon = new THREE.MeshStandardMaterial({ color: 0x1a1b1f, roughness: 0.62 });
  const tpuSoft = new THREE.MeshStandardMaterial({ color: 0x2a2c33, roughness: 0.9 });
  const pom = new THREE.MeshStandardMaterial({ color: 0xe9e6df, roughness: 0.5 });
  const nickel = new THREE.MeshStandardMaterial({ color: 0xd2d4d8, metalness: 1, roughness: 0.18 });
  const gold = new THREE.MeshStandardMaterial({ color: 0xe0b04a, metalness: 1, roughness: 0.22 });
  const copper = new THREE.MeshStandardMaterial({ color: 0xc87533, metalness: 1, roughness: 0.3 });
  const fr4 = new THREE.MeshStandardMaterial({ color: 0x0f3b26, roughness: 0.55 });
  const chip = new THREE.MeshStandardMaterial({ color: 0x1b1b1d, roughness: 0.45 });
  const pouch = new THREE.MeshStandardMaterial({ color: 0xc8cdd4, metalness: 0.75, roughness: 0.42 });
  const glass = new THREE.MeshPhysicalMaterial({ color: 0x050507, roughness: 0.06, clearcoat: 1 });
  const FINISHES = {
    frosted:  { shell: [0xe9ebee, 0.55, 0], cap: { color: 0xffffff, transmission: 0.92, roughness: 0.42, thickness: 1.4 } },
    smoked:   { shell: [0x24262c, 0.3, 0],  cap: { color: 0x8a90a0, transmission: 0.75, roughness: 0.12, thickness: 1.4 } },
    ceramic:  { shell: [0xf3f1ec, 0.22, 0], cap: { color: 0xf6f4ef, transmission: 0, roughness: 0.25, thickness: 0 } },
    aluminium:{ shell: [0xc4c7cc, 0.34, 1], cap: { color: 0xcfd3d8, transmission: 0.6, roughness: 0.3, thickness: 1.4 } },
    orange:   { shell: [0xff6a13, 0.35, 0], cap: { color: 0xff8a40, transmission: 0.85, roughness: 0.3, thickness: 1.4 } },
  };
  const shellMat = new THREE.MeshPhysicalMaterial({ clearcoat: 0.4 });
  const capMat = new THREE.MeshPhysicalMaterial({ ior: 1.585, clearcoat: 0.6, clearcoatRoughness: 0.2 });

  // ---------- geometry helpers ----------
  const V2 = (x, y) => new THREE.Vector2(x, y);
  const lathe = (pts, seg = 160) => new THREE.LatheGeometry(pts, seg);
  const ringGeo = (r0, r1, y0, y1, seg) => lathe([V2(r0, y0), V2(r1, y0), V2(r1, y1), V2(r0, y1), V2(r0, y0)], seg);
  function filletProfile(r, y0, y1, f, top, bottom, r0 = 0) {
    const pts = [V2(r0, y0)];
    const arc = (cx, cy, a0, a1) => { for (let i = 0; i <= 10; i++) { const a = a0 + (a1 - a0) * i / 10; pts.push(V2(cx + f * Math.cos(a), cy + f * Math.sin(a))); } };
    if (bottom) arc(r - f, y0 + f, -Math.PI / 2, 0); else pts.push(V2(r, y0));
    if (top) arc(r - f, y1 - f, 0, Math.PI / 2); else pts.push(V2(r, y1));
    pts.push(V2(r0, y1));
    return pts;
  }
  const mesh = (g, m, cast = true) => { const o = new THREE.Mesh(g, m); o.castShadow = cast; o.receiveShadow = true; return o; };
  const R = P.diameter / 2, f = P.edge_fillet, capL = layer('top_cap'), cupTop = BY.cup_ceiling_z;

  // ---------- the shirt: plain fabric, tented over the plate's boss ----------
  // The fabric is flat out past 22 mm; inside, a lathe "tent" follows the boss + lugs
  // (fabric on top of them), so the drape flattens as the plate drops away in the explode.
  const garment = new THREE.Group();
  scene.add(garment);
  const flat = mesh(new THREE.RingGeometry(22, 150, 96, 1).rotateX(-Math.PI / 2), fabricMat, false);
  garment.add(flat);
  const H = BP.boss_height;                                   // fabric top over the boss, above the flat cloth
  // Polar grid: high over the boss, and over each lug out to its tip (fabric draped over it), then down to the cloth.
  const tentGeo = (() => {
    const nr = 72, na = 216, Rt = 22, drop = 1.6, pos = [], idx = [], uv = [];
    const smooth = (e0, e1, x) => { const t = Math.min(1, Math.max(0, (x - e0) / (e1 - e0))); return t * t * (3 - 2 * t); };
    for (let i = 0; i <= nr; i++) for (let j = 0; j <= na; j++) {
      const r = Rt * i / nr, phi = j / na * Math.PI * 2;
      let d = Math.PI;                                       // angular distance to the nearest lug centre
      for (let k = 0; k < BY.lugs; k++) { const dd = Math.abs(((phi - k * Math.PI * 2 / BY.lugs) % (Math.PI * 2) + Math.PI * 3) % (Math.PI * 2) - Math.PI); d = Math.min(d, dd); }
      const half = (BP.lug_width / 2 + T + 0.4) / Math.max(r, 1);
      const w = 1 - smooth(half * 0.85, half * 1.25, d);
      const edge = BP.boss_radius + T + w * (BP.lug_outer_radius - BP.boss_radius);
      const h = H * (1 - smooth(edge, edge + drop, r));
      pos.push(r * Math.cos(phi), h, -r * Math.sin(phi));
      uv.push(r * Math.cos(phi) / 300 + 0.5, r * Math.sin(phi) / 300 + 0.5);   // same mapping as the flat ring
    }
    for (let i = 0; i < nr; i++) for (let j = 0; j < na; j++) {
      const a0 = i * (na + 1) + j, b0 = a0 + na + 1;
      idx.push(a0, b0, a0 + 1, a0 + 1, b0, b0 + 1);
    }
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
    g.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
    g.setIndex(idx);
    g.computeVertexNormals();
    return g;
  })();
  const tent = mesh(tentGeo, fabricMat, false);
  tent.userData.info = ['The shirt', `Any shirt, untouched. Under the 15 N clamp a ${T} mm tee drapes over the plate's boss; the lugs pinch it against the pod's ramp. Works from ${D.fabric.min_thickness} mm silk to ${D.fabric.max_thickness} mm fleece.`];
  garment.add(tent);
  flat.userData.info = tent.userData.info;

  // ---------- back plate (inside the shirt) ----------
  const plate = new THREE.Group();
  scene.add(plate);
  const yTop = -T;                                            // disc top meets the fabric's underside
  const disc = mesh(lathe(filletProfile(BP.diameter / 2, yTop - BP.disc_thickness, yTop, 0.6, true, true), 128), tpuSoft);
  disc.userData.info = ['Back plate', `${BP.material}. Ø${BP.diameter} x ${BP.disc_thickness} mm disc, ${BP.edge}. Sits against the body.`];
  const boss = mesh(lathe(filletProfile(BP.boss_radius, yTop, yTop + BP.boss_height, 0.5, true, false), 96), nylon);
  boss.userData.info = ['Boss', `Ø${BP.boss_radius * 2} mm, ${BP.boss_height} mm tall. Pushes the fabric up into the pod's cup; clears the Ø${BY.ledge_radius * 2} mm ledge by ${(BY.ledge_radius - BP.boss_radius - D.fabric.max_thickness).toFixed(1)} mm even through fleece.`];
  plate.add(disc, boss);
  const lugs = [];
  for (let k = 0; k < BY.lugs; k++) {
    const len = BP.lug_outer_radius - BP.boss_radius + 0.4;
    const lug = mesh(new THREE.BoxGeometry(len, BP.lug_thickness, BP.lug_width), tpuSoft);
    const a = k * Math.PI * 2 / BY.lugs;
    lug.position.set((BP.boss_radius - 0.4 + len / 2) * Math.cos(a), yTop + BP.boss_height - BP.lug_thickness / 2, -(BP.boss_radius - 0.4 + len / 2) * Math.sin(a));
    lug.rotation.y = a;
    lug.userData.info = ['Lug', `One of ${BY.lugs}: ${BP.lug_width} mm wide, reaches r ${BP.lug_outer_radius} mm, TPU-capped. Enters a ${BY.entry_slot_width} mm slot, slides ${BY.lead_in_deg}° under the ledge, then rides the ${BY.ramp_deg}° ramp until the fabric is pinched.`];
    plate.add(lug);
    lugs.push(lug);
  }
  const plateMag = mesh(new THREE.CylinderGeometry(BP.magnet.d / 2, BP.magnet.d / 2, BP.magnet.t, 48), nickel);
  plateMag.position.y = yTop + BP.boss_height - BP.magnet.t / 2 - 0.3;
  plateMag.userData.info = ['Magnet', `${BP.magnet.grade}, Ø${BP.magnet.d} x ${BP.magnet.t} mm. Only reaches the pod's Hall switch (>${P.hall.threshold_mT} mT) once it's locked.`];
  boss.add(plateMag);

  // ---------- the pod ----------
  const pod = new THREE.Group();
  scene.add(pod);
  const parts = {};
  function addPart(id, obj, info, order) {
    obj.userData.info = info;
    const g = new THREE.Group();
    g.add(obj);
    pod.add(g);
    parts[id] = { obj: g, order };
    return obj;
  }
  // Shell with the bayonet cup cut into its floor: ledge ring (r ledge..undercut), undercut above it, ceiling.
  const ledgeTop = BY.ramp_start_z + BY.ramp_lift / 2;
  const shellPts = [V2(BY.ledge_radius, 0)];
  for (let i = 0; i <= 10; i++) { const a = -Math.PI / 2 + Math.PI / 2 * i / 10; shellPts.push(V2(R - f + f * Math.cos(a), f + f * Math.sin(a))); }
  shellPts.push(V2(R, capL.z[0]), V2(0, capL.z[0]), V2(0, cupTop), V2(BY.undercut_radius, cupTop), V2(BY.undercut_radius, ledgeTop), V2(BY.ledge_radius, ledgeTop), V2(BY.ledge_radius, 0));
  const shell = mesh(lathe(shellPts), shellMat);
  addPart('shell', shell, ['Shell + bayonet cup', `${P.materials.shell}. The cup: Ø${BY.ledge_radius * 2} mm ledge, Ø${BY.undercut_radius * 2} mm undercut, ${BY.lugs} slots, ratchet every ${BY.ratchet_pitch_deg}°.`], 0);
  // Ledge, drawn in POM with the three entry slots as dark gaps.
  for (let k = 0; k < BY.lugs; k++) {
    const slot = BY.entry_slot_width / BY.ledge_radius;      // radians
    const a0 = k * Math.PI * 2 / BY.lugs + slot / 2, len = Math.PI * 2 / BY.lugs - slot;
    const seg = mesh(new THREE.RingGeometry(BY.ledge_radius, BY.undercut_radius, 48, 1, a0, len).rotateX(Math.PI / 2), pom, false);
    seg.position.y = -0.01;
    shell.add(seg);
  }
  const usb = mesh(new THREE.BoxGeometry(8.9, 3.2, 1.2), new THREE.MeshStandardMaterial({ color: 0x0a0a0b, roughness: 0.5 }), false);
  usb.position.set(0, P.usb_c.z_center, R - 0.45);
  shell.add(usb);
  const bat = layer('battery');
  addPart('battery', mesh(lathe(filletProfile(bat.d / 2, bat.z[0], bat.z[1], 0.8, true, true), 96), pouch), ['Battery', `${bat.what}. ${P.battery.capacity_mah} mAh at ${P.battery.nominal_v} V.`], 1);
  const pcbL = layer('pcb');
  const pcbObj = mesh(new THREE.CylinderGeometry(pcbL.d / 2, pcbL.d / 2, pcbL.z[1] - pcbL.z[0], 96), fr4);
  pcbObj.position.y = (pcbL.z[0] + pcbL.z[1]) / 2;
  const top = (pcbL.z[1] - pcbL.z[0]) / 2;
  const chipAt = (w, d, h, x, z, m = chip) => { const c = mesh(new THREE.BoxGeometry(w, h, d), m); c.position.set(x, top + h / 2, z); pcbObj.add(c); return c; };
  chipAt(7, 7, 0.85, -3.5, 1.5);                       // ESP32-S3R8 QFN56 7x7
  chipAt(6, 5, 0.75, 5.5, 4.5);                        // W25Q128 WSON 6x5
  chipAt(3, 3, 0.75, 5.8, -3.5);                       // ES8311 QFN20
  chipAt(2, 2, 0.55, 2.2, -7.5);                       // NS4150B
  chipAt(3.5, 2.6, 1.0, -9.5, 8.6, new THREE.MeshStandardMaterial({ color: 0xbfc3c9, metalness: 1, roughness: 0.3 })); // MEMS mic
  chipAt(3.2, 2.5, 0.8, -6, -8.5);                     // crystal
  const ant = mesh(new THREE.BoxGeometry(10, 0.04, 0.5), gold, false);
  ant.position.set(6, top + 0.02, -12.4);
  pcbObj.add(ant);
  const ring = mesh(ringGeo(P.touch_ring.r_inner, P.touch_ring.r_outer, top, top + 0.04, 128), copper, false);
  ring.userData.info = ['Touch ring', `${P.touch_ring.what}. Tap, double tap or hold the cap's rim.`];
  pcbObj.add(ring);
  const hall = mesh(new THREE.BoxGeometry(2.9, 1.1, 1.6), chip);
  hall.position.y = -top - 0.55;
  hall.userData.info = ['Hall switch', `${P.hall.part}, on axis under the PCB. ${P.hall.what}.`];
  pcbObj.add(hall);
  addPart('pcb', pcbObj, ['Main PCB', `${pcbL.what}. Ø${pcbL.d} mm, inverted-F antenna on the edge.`], 2);
  // Display (FACE) or light-guide disc (LITE): the screen draws the garment being worn.
  const dispL = layer('display');
  const screenTex = canvasTex(512, 512, () => {}, true);
  function drawScreen(pass) {
    const g = screenTex.image.getContext('2d'), w = 512;
    g.fillStyle = '#0c0d12'; g.fillRect(0, 0, w, w);
    g.lineCap = 'round';
    g.lineWidth = 30; g.strokeStyle = '#22242e';
    g.beginPath(); g.arc(256, 256, 220, 0, Math.PI * 2); g.stroke();
    g.strokeStyle = '#ff6a13';
    g.beginPath(); g.arc(256, 256, 220, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * pass.frac); g.stroke();
    g.fillStyle = '#ede9e0'; g.textAlign = 'center';
    g.font = '700 44px Inter, system-ui, sans-serif'; g.fillText(pass.brand, 256, 222);
    g.font = '600 38px Inter, system-ui, sans-serif'; g.fillText(pass.piece, 256, 272);
    g.fillStyle = '#ff6a13'; g.font = '600 32px Inter, system-ui, sans-serif'; g.fillText(pass.line, 256, 330);
    screenTex.needsUpdate = true;
  }
  drawScreen({ brand: 'Bluorng', piece: 'Racing Club Tee', line: '#142 of 500', frac: 142 / 500 });
  const screenMat = new THREE.MeshPhysicalMaterial({ color: 0x000000, emissive: 0xffffff, emissiveMap: screenTex, emissiveIntensity: 1.25, roughness: 0.05, clearcoat: 1 });
  const disp = new THREE.Group();
  const dispBody = mesh(new THREE.CylinderGeometry(dispL.d / 2, dispL.d / 2, dispL.z[1] - dispL.z[0], 96), glass);
  const active = mesh(new THREE.CircleGeometry(P.display.active_diameter / 2, 96).rotateX(-Math.PI / 2), screenMat, false);
  active.position.y = (dispL.z[1] - dispL.z[0]) / 2 + 0.01;
  dispBody.add(active);
  dispBody.position.y = (dispL.z[0] + dispL.z[1]) / 2;
  disp.add(dispBody);
  addPart('display', disp, ['Display', `${P.display.type}, ${P.display.resolution_px} px, ${P.display.active_diameter} mm active. Shows the garment you said you're wearing (sample shown).`], 3);
  const cap = mesh(lathe(filletProfile(R, capL.z[0], capL.z[1], f, true, false)), capMat);
  const ringMat = new THREE.MeshStandardMaterial({ color: 0x000000, emissive: 0xffffff, emissiveIntensity: 0 });
  const lightRing = mesh(ringGeo(P.light_pipe.r_inner, P.light_pipe.r_outer, capL.z[1] - 0.4, capL.z[1] + 0.005, 128), ringMat, false);
  cap.add(lightRing);
  addPart('top_cap', cap, ['Top cap', `${capL.what}. Light pipe ${P.light_pipe.r_inner * 2}-${P.light_pipe.r_outer * 2} mm.`], 4);

  // ---------- state + interaction ----------
  // locked = 1 (seated, turned home), 0 = lifted 26 mm and turned back to the slots.
  const state = { explode: 0, lock: 1, lockTarget: 1, xray: false, face: true, status: 'idle', t: 0, flash: 0 };
  const TWIST = BY.twist_deg * Math.PI / 180, LIFT = 26;
  function setFinish(name) {
    const F = FINISHES[name];
    shellMat.color.setHex(F.shell[0]); shellMat.roughness = F.shell[1]; shellMat.metalness = F.shell[2];
    state.finish = name;
    // FACE pods get a polished window over the display; LITE keeps the finish's own diffusion
    const clear = state.face && F.cap.transmission > 0;
    Object.assign(capMat, { transmission: clear ? Math.max(F.cap.transmission, 0.94) : F.cap.transmission,
      roughness: clear ? Math.min(F.cap.roughness, 0.06) : F.cap.roughness, thickness: F.cap.thickness });
    capMat.color.setHex(clear ? 0xffffff : F.cap.color);
    capMat.needsUpdate = true;
  }
  function setFabric(hex) { fabricMat.color.setHex(hex).multiplyScalar(0.5); } // dyed cotton reads darker than its swatch under the studio key
  setFabric(0x1f3fbf);
  function setFace(on) {
    state.face = on;
    screenMat.emissiveIntensity = on ? 1.25 : 0;
    setFinish(state.finish);
  }
  function setStatus(s) { state.status = s; }
  function setExplode(v) { state.explode = v; }
  function setXray(on) { state.xray = on; for (const m of [shellMat, capMat]) { m.transparent = on; m.opacity = on ? 0.18 : 1; m.depthWrite = !on; m.needsUpdate = true; } }
  function snap() { state.lockTarget = state.lockTarget > 0.5 ? 0 : 1; return state.lockTarget === 1; }
  const locked = () => state.lock > 0.999;
  function setPassport(p) { drawScreen(p); }
  setFinish('frosted');

  const ray = new THREE.Raycaster(), ndc = new THREE.Vector2();
  renderer.domElement.addEventListener('pointermove', e => {
    const r = renderer.domElement.getBoundingClientRect();
    ndc.set(((e.clientX - r.left) / r.width) * 2 - 1, -((e.clientY - r.top) / r.height) * 2 + 1);
    ray.setFromCamera(ndc, camera);
    const hit = ray.intersectObjects([pod, garment, plate], true).find(h => {
      let o = h.object; while (o && !o.userData.info) o = o.parent; return o;
    });
    let o = hit && hit.object; while (o && !o.userData.info) o = o.parent;
    ui.onHover(o ? o.userData.info : null);
  });

  function resize() {
    const w = el.clientWidth, h = el.clientHeight;
    renderer.setSize(w, h, false);
    camera.aspect = w / h;
    camera.updateProjectionMatrix();
  }
  const ro = new ResizeObserver(resize);
  ro.observe(el);
  resize();

  const STATUS = { idle: [0xffffff, 0.25, 0], listening: [0x35d6ff, 1.0, 0], thinking: [0xff6a13, 1.0, 1], speaking: [0x4d7dff, 1.0, 2] };
  const reduce = matchMedia('(prefers-reduced-motion: reduce)').matches;
  const clock = new THREE.Clock();
  renderer.setAnimationLoop(() => {
    const dt = Math.min(clock.getDelta(), 0.05);
    state.t += dt;
    // twist-lock: the first 55% of the travel is the press (straight down, slots over the lugs),
    // the rest is the turn. Reduced motion jumps straight to the end state.
    const was = state.lock;
    if (reduce) state.lock = state.lockTarget;
    else state.lock += Math.sign(state.lockTarget - state.lock) * Math.min(Math.abs(state.lockTarget - state.lock), dt / 1.5);
    const press = Math.min(1, state.lock / 0.55), turn = Math.max(0, (state.lock - 0.55) / 0.45);
    const ease = x => x * x * (3 - 2 * x);
    pod.position.y = LIFT * (1 - ease(press)) + state.explode * 4;
    pod.rotation.y = -TWIST * (1 - ease(turn));
    if (was < 1 && state.lock >= 1) { state.flash = 1; ui.onLock && ui.onLock(true); }
    if (was >= 1 && state.lock < 1) ui.onLock && ui.onLock(false);
    state.flash = Math.max(0, state.flash - dt * 1.6);
    // explode: pod parts rise by their order, the plate drops out from under the shirt, the drape relaxes
    for (const id in parts) parts[id].obj.position.y = state.explode * parts[id].order * 7;
    plate.position.y = -state.explode * 16;
    tent.scale.y = Math.max(0.02, 1 - state.explode * 1.4);
    fabricMat.opacity = state.xray ? 0.35 : 1 - state.explode * 0.72;
    fabricMat.depthWrite = fabricMat.opacity > 0.99;
    // light ring follows Muse status
    const [col, base, mode] = STATUS[state.status];
    ringMat.emissive.setHex(state.flash > 0 ? 0xff6a13 : col);
    const t = reduce ? 0 : state.t;
    ringMat.emissiveIntensity = state.flash > 0 ? 3 * state.flash : state.face ? 0.25 * base : base * (mode === 2 ? 0.6 + 0.4 * Math.sin(t * 6) : mode === 1 ? 0.7 + 0.3 * Math.sin(t * 9) : 0.75 + 0.25 * Math.sin(t * 1.6)) * 2.2;
    controls.update();
    renderer.render(scene, camera);
  });

  // one frame to a JPEG data URL (used to make the no-WebGL fallback still)
  function snapshot(q = 0.86) { renderer.render(scene, camera); return renderer.domElement.toDataURL('image/jpeg', q); }
  return { snapshot, setFinish, setFabric, setFace, setStatus, setExplode, setXray, snap, locked, setPassport, dims: D, camera, controls };
}
