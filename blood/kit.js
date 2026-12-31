// Everything between the browser and Blood. You do not have to change this file.
// Blood has no window and no graphics of its own in a browser, so this file gives it both.
(async () => {
const file = document.currentScript.dataset.wasm;
const canvas = document.getElementById('canvas');
const gl = canvas.getContext('webgl2', {antialias: true, alpha: false});
const {instance} = await WebAssembly.instantiateStreaming(fetch(file), {});
const blood = instance.exports;

// ---- the graphics chip: triangles with one colour per corner
const shader = (type, code) => {
    const s = gl.createShader(type);
    gl.shaderSource(s, code);
    gl.compileShader(s);
    return s;
};
let program, drawing = false;
const prepare = () => {
    program = gl.createProgram();
    gl.attachShader(program, shader(gl.VERTEX_SHADER, `#version 300 es
uniform vec2 size; in vec2 at; in vec4 color; out vec4 c;
void main() { c = color; gl_Position = vec4(at.x / size.x * 2. - 1., 1. - at.y / size.y * 2., 0., 1.); }`));
    gl.attachShader(program, shader(gl.FRAGMENT_SHADER, `#version 300 es
precision mediump float; in vec4 c; out vec4 o; void main() { o = c; }`));
    gl.bindAttribLocation(program, 0, 'at');
    gl.bindAttribLocation(program, 1, 'color');
    gl.linkProgram(program);
    gl.useProgram(program);
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
    gl.enableVertexAttribArray(0);
    gl.enableVertexAttribArray(1);
    gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 12, 0);
    gl.vertexAttribPointer(1, 4, gl.UNSIGNED_BYTE, true, 12, 8);
    const ground = getComputedStyle(document.documentElement).backgroundColor.match(/[\d.]+/g).map(v => v / 255);
    gl.clearColor(ground[0], ground[1], ground[2], 1);
    drawing = true;
};

// ---- memory that JavaScript and Blood share
const MAX = 600000;   // numbers in one frame: 200,000 corners
blood.__wasm_call_ctors?.();
const room = n => blood.blood_alloc(n, 16) >>> 0;
const frameAt = room(44), outAt = room(MAX * 4), textAt = room(4096);
const live = blood.kit_start();
const bytes = s => {
    const b = new TextEncoder().encode(s), p = room(b.length || 1);
    new Uint8Array(blood.memory.buffer).set(b, p);
    return [p, b.length];
};

// ---- buttons and text boxes
document.addEventListener('click', e => {
    const b = e.target.closest('[data-click]');
    if (!b) return;
    const [p, n] = bytes(b.dataset.click), size = blood.kit_click(live, p, n, textAt, 4096) >>> 0;
    const changes = new TextDecoder().decode(new Uint8Array(blood.memory.buffer, textAt, size));
    for (const line of changes.split('\n')) {
        const [id, text] = line.split('\t'), el = id && document.getElementById(id);
        if (el) el.textContent = text;
    }
    blood.blood_free(p, n || 1);
});
document.addEventListener('input', e => {
    if (e.target.dataset.input === undefined) return;
    const [p, n] = bytes(e.target.dataset.input), [q, m] = bytes(e.target.value);
    blood.kit_type(live, p, n, q, m);
    blood.blood_free(p, n || 1);
    blood.blood_free(q, m || 1);
});

// ---- the pointer
let x = -1, y = -1;
const at = e => { x = e.clientX; y = e.clientY; }, away = () => { x = y = -1; };
addEventListener('pointermove', at, {passive: true});
addEventListener('pointerdown', at, {passive: true});
addEventListener('pointerup', e => { if (e.pointerType !== 'mouse') away(); });
addEventListener('pointercancel', away);
document.documentElement.addEventListener('pointerleave', away);

// ---- scrolling
const s = [...document.querySelectorAll('main>section')];
const here = () => {   // 1.5 = halfway between the second and the third section
    let i = 0;
    while (i < s.length - 1 && s[i + 1].offsetTop <= scrollY) i++;
    return Math.max(0, Math.min(s.length - 1, i + (scrollY - s[i].offsetTop) / (s[i].offsetHeight || 1)));
};
// One flick of the wheel, one swipe or one arrow key = one section. The page itself does the scrolling.
// When a section is taller than the screen, all of this steps aside.
const fits = () => s.every(e => e.offsetHeight <= innerHeight + 1);
const typing = () => /^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName);
const still = matchMedia('(prefers-reduced-motion:reduce)');
let home = Math.round(here()), lastWheel = -1e9, timer = 0, finger = false;
const go = i => {
    home = Math.max(0, Math.min(s.length - 1, i));
    scrollTo({top: s[home].offsetTop, behavior: still.matches ? 'instant' : 'smooth'});
};
addEventListener('wheel', e => {
    if (e.ctrlKey || !e.deltaY || Math.abs(e.deltaX) > Math.abs(e.deltaY) || !fits()) return;
    e.preventDefault();
    if (e.timeStamp - lastWheel > 200) go(Math.round(here()) + Math.sign(e.deltaY));
    lastWheel = e.timeStamp;   // a trackpad keeps sending for a while: that is still the same flick
}, {passive: false});
const settle = () => {
    const moved = here() - home;
    if (finger || !fits() || Math.abs(moved) < .01) return;
    if (typing() && keyboard()) return;
    go(Math.abs(moved) < .08 ? home : moved > 0 ? Math.ceil(here() - .02) : Math.floor(here() + .02));
};
// An open phone keyboard makes the visible part smaller. Do not move the page then.
const keyboard = () => window.visualViewport && visualViewport.height < innerHeight * .85;
addEventListener('scroll', () => { clearTimeout(timer); timer = setTimeout(settle, 110); }, {passive: true});
addEventListener('touchstart', () => { finger = true; }, {passive: true});
for (const n of ['touchend', 'touchcancel']) addEventListener(n, e => {
    finger = e.touches.length > 0;
    clearTimeout(timer);
    timer = setTimeout(settle, 110);
}, {passive: true});
// Turn the phone, or change the window: stay in the same section. (Browser bars change only the height.)
let wide = innerWidth;
addEventListener('resize', () => {
    if (innerWidth !== wide) scrollTo({top: s[home].offsetTop, behavior: 'instant'});
    wide = innerWidth;
});


// The free space: beside the words on a wide screen, above them on a tall one. The same in every section.
const space = () => {
    const w = canvas.clientWidth, h = canvas.clientHeight;
    if (w > h) {
        const words = Math.max(...s.map(e => e.offsetLeft + e.offsetWidth));
        return [(words + w) / 2, innerHeight / 2, Math.min((w - words) / 2 * .88, innerHeight * .42)];
    }
    const words = Math.min(...s.map(e => e.firstElementChild ? e.firstElementChild.offsetTop - e.offsetTop : h));
    return [w / 2, words * .5, Math.max(20, Math.min(w * .43, words * .45))];
};

// ---- 60 times a second (the browser stops this when the tab is hidden)
let first = 0, last = 0;
const frame = now => {
    requestAnimationFrame(frame);
    now /= 1000;
    if (!first) first = last = now;
    const d = Math.min(devicePixelRatio || 1, 3);
    const w = Math.round(canvas.clientWidth * d), h = Math.round(canvas.clientHeight * d);
    if (!w || !h) return;
    if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
    new Float32Array(blood.memory.buffer, frameAt, 11).set([w, h, now - first, Math.min(now - last, .05), here(),
        x < 0 ? -1 : x * d, y < 0 ? -1 : y * d, still.matches ? 1 : 0, ...space().map(v => v * d)]);
    last = now;
    const n = blood.kit_frame(live, frameAt, 11, outAt, MAX) >>> 0;
    if (!drawing) return;   // Blood goes on without the picture
    gl.viewport(0, 0, w, h);
    gl.uniform2f(gl.getUniformLocation(program, 'size'), w, h);
    gl.clear(gl.COLOR_BUFFER_BIT);
    gl.bufferData(gl.ARRAY_BUFFER, new Uint8Array(blood.memory.buffer, outAt, n * 4), gl.STREAM_DRAW);
    gl.drawArrays(gl.TRIANGLES, 0, n / 3);
};

// ---- no graphics
// The graphics can be off from the start, or stop in the middle of a visit. Then the note comes, and the rest goes on.
const note = document.getElementById('kit-note');
note.querySelector('button').addEventListener('click', () => { note.hidden = true; });
const picture = on => {
    canvas.style.visibility = on ? 'visible' : 'hidden';
    const chrome = /Chrome[/]/.test(navigator.userAgent) && !/Mobile|Android/.test(navigator.userAgent);
    note.querySelector('[data-chrome]').hidden = !chrome;
    note.querySelector('[data-other]').hidden = chrome;
    note.hidden = on;
};
if (gl) prepare(); else picture(false);
let wait = 0;
canvas.addEventListener('webglcontextlost', e => {
    e.preventDefault();   // ask the browser to give the graphics back
    drawing = false;
    wait = setTimeout(picture, 1500, false);   // often they are back at once
});
canvas.addEventListener('webglcontextrestored', () => {
    clearTimeout(wait);
    prepare();
    picture(true);
});

requestAnimationFrame(frame);
document.documentElement.classList.add('live');
})();
