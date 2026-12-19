/*
 * engine.js - La máquina en el navegador, para las dos páginas: la del
 * emulador (zxv.js) y la de un juego solo (play/play.js, D85). La máquina
 * (zxv-core.js, src/web_main.c) en un canvas, con el sonido por Web Audio, el
 * teclado, el ratón y los mandos del navegador, y la tarjeta SD guardada en el
 * navegador (IndexedDB). Lo de cada página (menús, avisos...) va por los
 * ganchos de ZXV.init.
 *
 * El ritmo: con sonido, se hacen los frames que faltan para tener unos 60 ms
 * en la cola (como zxv y zxv-sdl; más, hasta 150, si el sonido se corta);
 * sin sonido (hasta la primera tecla o el primer clic, que el navegador no
 * deja sonar antes), uno cada 1/60 s.
 */
window.ZXV = (() => {
'use strict';

/* La carpeta de este fichero: zxv-core.js va al lado. Así varias páginas
 * pueden usar el mismo kit desde otra carpeta (mkweb.py --kit-url). */
const HERE = document.currentScript ? new URL('.', document.currentScript.src).href : '';

const W = 640, H = 480, RATE = 48000;     // el cuadro (D81)
const FRAME_HZ = 60;                        // ZXV_FRAME_HZ (D81)
const FRAME_SAMPLES = RATE / FRAME_HZ;      // 800
const AUDIO_AHEAD = 0.06;                   // segundos en la cola
const AUDIO_MAX = 0.15;                     // ... como mucho, si se corta

/* Los ganchos de la página (init). */
let hooks = {};

/* --- El teclado: KeyboardEvent.code a código HID (el de SDL_Scancode) -------- */

const HID = (() => {
    const map = {};
    for (let i = 0; i < 26; i++)
        map['Key' + String.fromCharCode(65 + i)] = 4 + i;
    for (let i = 1; i <= 9; i++)
        map['Digit' + i] = 29 + i;
    map.Digit0 = 39;
    Object.assign(map, {
        Enter: 40, Escape: 41, Backspace: 42, Tab: 43, Space: 44, Minus: 45, Equal: 46,
        BracketLeft: 47, BracketRight: 48, Backslash: 49, Semicolon: 51, Quote: 52, Backquote: 53,
        Comma: 54, Period: 55, Slash: 56, CapsLock: 57, PrintScreen: 70, ScrollLock: 71, Pause: 72,
        Insert: 73, Home: 74, PageUp: 75, Delete: 76, End: 77, PageDown: 78, ArrowRight: 79,
        ArrowLeft: 80, ArrowDown: 81, ArrowUp: 82, NumLock: 83, NumpadDivide: 84, NumpadMultiply: 85,
        NumpadSubtract: 86, NumpadAdd: 87, NumpadEnter: 88, Numpad0: 98, NumpadDecimal: 99,
        IntlBackslash: 100, ContextMenu: 101, IntlRo: 135, IntlYen: 137,
        ControlLeft: 224, ShiftLeft: 225, AltLeft: 226, MetaLeft: 227,
        ControlRight: 228, ShiftRight: 229, AltRight: 230, MetaRight: 231,
    });
    for (let i = 1; i <= 12; i++)
        map['F' + i] = 57 + i;
    for (let i = 1; i <= 9; i++)
        map['Numpad' + i] = 88 + i;
    return map;
})();

/* Los mandos (bits ZXV_JOY_*, spec §6.2). */
const JOY = { RIGHT: 1, LEFT: 2, DOWN: 4, UP: 8, FIRE1: 16, FIRE2: 32, FIRE3: 64, START: 128, SELECT: 256,
              FIRE4: 0x200, L: 0x400, R: 0x800, CONNECTED: 0x8000 };

/* --- El cuadro en el canvas ---------------------------------------------------- */

let canvas = null, keysIn = null;
let gl = null, ctx2d = null;
/* El cuadro entero (640 x 480) en un canvas aparte: con 2D se pinta en él en
 * cada frame; con WebGL, solo cuando hace falta (guardar la imagen, pixel). */
const frameCanvas = document.createElement('canvas');
frameCanvas.width = W;
frameCanvas.height = H;
const frameCtx = frameCanvas.getContext('2d');
let frameStale = false;
const big = document.createElement('canvas');
const bigCtx = big.getContext('2d');
let glTex = null, glProg = null, glSrc = null, glPrescale = null;

/* Como options_border_rect: el cuadro entero (640 x 480), el pequeño y
 * ninguno. */
const BORDER_SIDES = [[64, 48], [32, 24], [0, 0]];

const E = {
    W, H, RATE, FRAME_HZ, HID, JOY, BORDER_SIDES,
    core: null,                 // las funciones de web_main.c
    FS: null,
    border: 0,
    fit: 'proporcion',          // 'proporcion', 'entera' o 'llenar'
    shown: null,                // lo que se ve: x, y, w, h del cuadro; y dónde, en el canvas
    view: 0,                    // el panel de depuración (0: no)
    paused: false,
    muted: false,
    silent: false,              // sin sonido aunque se pueda (la página de un juego, al cargarlo)
    rush: 0,                    // > 0: tantos frames en cada vuelta, sin esperar al reloj
    manual: false,              // las pruebas hacen los frames a mano
    hold: false,                // la página de un juego, quieta hasta que se pulsa jugar
    still: false,               // se enseña una imagen fija (showStill), no la máquina
    pointer: null,              // el ratón del PC, en píxeles del cuadro, o null fuera del canvas
    record: null,               // grabando el sonido: los frames (Int16Array, estéreo)
};

let image = null;
let audio = null, audioNext = 0;
let clockNext = 0;
/* El sonido por AudioWorklet (ver playFrame): el nodo, cómo va ('none',
 * 'loading', 'ready' o 'failed'), las muestras mandadas y las tocadas (lo que
 * dice el nodo), sus cortes y la cola que se pide. */
let worklet = null, workletState = 'none';
let wSent = 0, wPlayed = 0, wUnder = 0, audioAhead = AUDIO_AHEAD;

/* Se pinta con WebGL: el cuadro va a una textura y el escalado lo hace la
 * tarjeta gráfica. Con el canvas 2D (si no hay WebGL), escalar costaba en
 * Firefox unos 5 ms por frame, la cuarta parte de los 20 que hay.
 *
 * El escalado de present() en un solo paso: como ampliar sin suavizar al
 * múltiplo entero de encima (prescale) y reducir suavizando, que deja los
 * píxeles nítidos y todos iguales ("sharp bilinear"). */
function glInit() {
    const sh = (type, src) => {
        const s = gl.createShader(type);
        gl.shaderSource(s, src);
        gl.compileShader(s);
        return s;
    };
    glProg = gl.createProgram();
    gl.attachShader(glProg, sh(gl.VERTEX_SHADER,
        'attribute vec2 p; uniform vec4 src; varying vec2 t;' +
        'void main() { t = src.xy + (p * 0.5 + 0.5) * src.zw; gl_Position = vec4(p.x, -p.y, 0.0, 1.0); }'));
    gl.attachShader(glProg, sh(gl.FRAGMENT_SHADER,
        'precision highp float; uniform sampler2D tex; uniform vec2 size, prescale; varying vec2 t;' +
        'void main() {' +
        '  vec2 c = fract(t) - 0.5, r = 0.5 - 0.5 / prescale;' +
        '  vec2 u = floor(t) + (c - clamp(c, -r, r)) * prescale + 0.5;' +
        '  gl_FragColor = texture2D(tex, u / size); }'));
    gl.linkProgram(glProg);
    gl.useProgram(glProg);
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 1, -1, -1, 1, 1, 1]), gl.STATIC_DRAW);
    const p = gl.getAttribLocation(glProg, 'p');
    gl.enableVertexAttribArray(p);
    gl.vertexAttribPointer(p, 2, gl.FLOAT, false, 0, 0);
    glTex = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, glTex);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, W, H, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
    gl.uniform2f(gl.getUniformLocation(glProg, 'size'), W, H);
    glSrc = gl.getUniformLocation(glProg, 'src');
    glPrescale = gl.getUniformLocation(glProg, 'prescale');
    gl.clearColor(0, 0, 0, 0);
}

/* Con WebGL, el canvas del cuadro se pone al día solo cuando se lee. */
function frameCanvasNow() {
    if (frameStale && image) {
        frameCtx.putImageData(image, 0, 0);
        frameStale = false;
    }
    return frameCanvas;
}

function cstr(s) {
    const n = Module.lengthBytesUTF8(s) + 1;
    const p = Module._malloc(n);
    Module.stringToUTF8(s, p, n);
    return p;
}

function withStr(s, f) {
    const p = cstr(s);
    try { return f(p); } finally { Module._free(p); }
}

/* Una imagen fija del cuadro (640 x 480, RGBA) en vez de la máquina, con el
 * mismo escalado: la pantalla de carga de la página de un juego. Hasta
 * clearStill, los frames de la máquina no se enseñan. */
function showStill(rgba) {
    E.still = true;
    if (gl) {
        gl.bindTexture(gl.TEXTURE_2D, glTex);
        gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, W, H, gl.RGBA, gl.UNSIGNED_BYTE, rgba);
        frameStale = false;
    }
    frameCtx.putImageData(new ImageData(new Uint8ClampedArray(rgba.buffer, rgba.byteOffset, W * H * 4), W, H), 0, 0);
    present();
}

function clearStill() { E.still = false; }

function draw() {
    if (E.still)
        return;
    const ptr = E.core.screen();
    if (!image || image.data.buffer !== Module.HEAPU8.buffer || image.ptr !== ptr) {
        image = new ImageData(new Uint8ClampedArray(Module.HEAPU8.buffer, ptr, W * H * 4), W, H);
        image.ptr = ptr;
    }
    if (gl) {
        gl.bindTexture(gl.TEXTURE_2D, glTex);
        gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, W, H, gl.RGBA, gl.UNSIGNED_BYTE,
                         new Uint8Array(Module.HEAPU8.buffer, ptr, W * H * 4));
        frameStale = true;
    } else {
        frameCtx.putImageData(image, 0, 0);
    }
    present();
}

/* La parte del cuadro que se ve: con el panel de depuración, todo. */
function shownRect() {
    if (E.view !== 0)
        return [0, 0, W, H];
    const [sx, sy] = BORDER_SIDES[E.border];
    const w = 512 + 2 * sx, h = 384 + 2 * sy;
    return [(W - w) / 2, (H - h) / 2, w, h];
}

/* El cuadro en el canvas, como en zxv (Ver > Escalado): manteniendo la
 * proporción, en múltiplos enteros o llenándolo. Si no es un múltiplo entero,
 * primero se amplía sin suavizar al múltiplo de encima y luego se reduce
 * suavizando: los píxeles quedan nítidos y todos iguales. */
function present() {
    const dpr = window.devicePixelRatio || 1;
    const cw = Math.max(1, Math.round(canvas.clientWidth * dpr));
    const ch = Math.max(1, Math.round(canvas.clientHeight * dpr));
    if (canvas.width !== cw || canvas.height !== ch) {
        canvas.width = cw;
        canvas.height = ch;
    }
    const [sx, sy, sw, sh] = shownRect();
    let dw = cw, dh = ch;
    if (E.fit === 'entera') {
        const k = Math.max(1, Math.min(Math.floor(cw / sw), Math.floor(ch / sh)));
        dw = sw * k;
        dh = sh * k;
    } else if (E.fit === 'proporcion') {
        const s = Math.min(cw / sw, ch / sh);
        dw = Math.max(1, Math.round(sw * s));
        dh = Math.max(1, Math.round(sh * s));
    }
    const dx = Math.floor((cw - dw) / 2), dy = Math.floor((ch - dh) / 2);
    E.shown = { sx, sy, sw, sh, dx, dy, dw, dh };
    if (gl) {
        gl.viewport(0, 0, cw, ch);
        gl.clear(gl.COLOR_BUFFER_BIT);
        gl.viewport(dx, ch - dy - dh, dw, dh);
        gl.uniform4f(glSrc, sx, sy, sw, sh);
        gl.uniform2f(glPrescale, Math.ceil(dw / sw), Math.ceil(dh / sh));
        gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
        return;
    }
    ctx2d.clearRect(0, 0, cw, ch);
    if (dw % sw === 0 && dh % sh === 0) {
        ctx2d.imageSmoothingEnabled = false;
        ctx2d.drawImage(frameCanvas, sx, sy, sw, sh, dx, dy, dw, dh);
    } else {
        const bw = sw * Math.ceil(dw / sw), bh = sh * Math.ceil(dh / sh);
        if (big.width !== bw || big.height !== bh) {
            big.width = bw;
            big.height = bh;
        }
        bigCtx.imageSmoothingEnabled = false;
        bigCtx.drawImage(frameCanvas, sx, sy, sw, sh, 0, 0, bw, bh);
        ctx2d.imageSmoothingEnabled = true;
        ctx2d.imageSmoothingQuality = 'low';     // bilineal
        ctx2d.drawImage(big, dx, dy, dw, dh);
    }
}

/* Un píxel del cuadro de 640 x 480 (con cualquier borde), en RRGGBB. */
function pixel(x, y) {
    frameCanvasNow();
    const d = frameCtx.getImageData(x, y, 1, 1).data;
    return ((d[0] << 16) | (d[1] << 8) | d[2]).toString(16).padStart(6, '0').toUpperCase();
}

/* Un píxel del canvas (en píxeles del dispositivo). */
function canvasPixel(x, y) {
    let d;
    if (gl) {
        d = new Uint8Array(4);
        gl.readPixels(x, canvas.height - 1 - y, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, d);
    } else {
        d = ctx2d.getImageData(x, y, 1, 1).data;
    }
    return ((d[0] << 16) | (d[1] << 8) | d[2]).toString(16).padStart(6, '0').toUpperCase();
}

/* --- El sonido y el ritmo ------------------------------------------------------ */

/* El sonido va por un AudioWorklet: toca, en el hilo del sonido, de una cola
 * de frames que le manda playFrame por su puerto, y cada 512 muestras dice
 * cuántas ha tocado y cuántas veces se ha quedado sin nada. Cada corte hace
 * la cola un poco más larga (hasta AUDIO_MAX): así aguanta los parones del
 * hilo de la página (un GC, una pestaña ocupada), que con un
 * AudioBufferSourceNode por frame se oían, sobre todo en Firefox. Sin
 * AudioWorklet, como antes: uno por frame, cada uno detrás del anterior. */
const WORKLET_SRC = `
class ZxvOut extends AudioWorkletProcessor {
    constructor() {
        super();
        this.q = []; this.pos = 0; this.played = 0; this.under = 0; this.empty = true; this.n = 0;
        this.port.onmessage = e => {
            this.q.push(e.data);
            while (this.q.length > 30) {               // medio segundo: lo de antes, fuera
                this.played += (this.q[0].length >> 1) - this.pos;
                this.q.shift();
                this.pos = 0;
            }
        };
    }
    process(inputs, outputs) {
        const l = outputs[0][0], r = outputs[0][1] || l;
        let i = 0;
        while (i < l.length && this.q.length) {
            const b = this.q[0], n = Math.min(l.length - i, (b.length >> 1) - this.pos);
            for (let k = 0; k < n; k++) {
                l[i + k] = b[2 * (this.pos + k)];
                r[i + k] = b[2 * (this.pos + k) + 1];
            }
            i += n;
            this.pos += n;
            this.played += n;
            if (this.pos >= b.length >> 1) {
                this.q.shift();
                this.pos = 0;
            }
        }
        if (i < l.length) {
            l.fill(0, i);
            r.fill(0, i);
            if (!this.empty)
                this.under++;
            this.empty = true;
        } else {
            this.empty = false;
        }
        if (++this.n % 4 === 0)
            this.port.postMessage([this.played, this.under]);
        return true;
    }
}
registerProcessor('zxv-out', ZxvOut);
`;

function setupWorklet() {
    if (workletState !== 'none')
        return;
    if (!audio.audioWorklet || typeof AudioWorkletNode === 'undefined') {
        workletState = 'failed';
        return;
    }
    workletState = 'loading';
    const url = URL.createObjectURL(new Blob([WORKLET_SRC], { type: 'application/javascript' }));
    audio.audioWorklet.addModule(url).then(() => {
        const node = new AudioWorkletNode(audio, 'zxv-out', { numberOfInputs: 0, outputChannelCount: [2] });
        node.port.onmessage = e => {
            wPlayed = e.data[0];
            if (e.data[1] > wUnder) {
                wUnder = e.data[1];
                if (audioPaced())               // no los de callarlo o pararlo
                    audioAhead = Math.min(AUDIO_MAX, audioAhead + 0.02);
            }
        };
        node.connect(audio.destination);
        worklet = node;
        workletState = 'ready';
    }).catch(() => {
        workletState = 'failed';
    }).finally(() => URL.revokeObjectURL(url));
}

/* Los segundos de sonido que quedan por tocar. */
function audioQueued() {
    return worklet ? Math.max(0, wSent - wPlayed) / RATE : audioNext - audio.currentTime;
}

/* Para las pruebas: cómo va el sonido. */
function audioStats() {
    return { mode: worklet ? 'worklet' : workletState === 'failed' ? 'buffers' : workletState,
             under: wUnder, ahead: audioAhead, queued: audio ? audioQueued() : 0 };
}

function playFrame() {
    if (!audio || audio.state !== 'running' || E.muted || E.silent)
        return;
    const pcm = new Int16Array(Module.HEAPU8.buffer, E.core.audio(), FRAME_SAMPLES * 2);
    if (worklet) {
        const f = new Float32Array(FRAME_SAMPLES * 2);
        for (let i = 0; i < FRAME_SAMPLES * 2; i++)
            f[i] = pcm[i] / 32768;
        worklet.port.postMessage(f, [f.buffer]);
        wSent += FRAME_SAMPLES;
        return;
    }
    const buf = audio.createBuffer(2, FRAME_SAMPLES, RATE);
    const l = buf.getChannelData(0), r = buf.getChannelData(1);
    for (let i = 0; i < FRAME_SAMPLES; i++) {
        l[i] = pcm[i * 2] / 32768;
        r[i] = pcm[i * 2 + 1] / 32768;
    }
    const src = audio.createBufferSource();
    src.buffer = buf;
    src.connect(audio.destination);
    if (audioNext < audio.currentTime)
        audioNext = audio.currentTime + 0.02;
    src.start(audioNext);
    audioNext += FRAME_SAMPLES / RATE;
}

/* Un frame: los mandos, la máquina, la imagen y el sonido. */
function frame() {
    pollPads();
    if (hooks.beforeFrame)
        hooks.beforeFrame();
    const r = E.core.frame();
    if (r & 1) {
        playFrame();
        if (E.record)                   /* grabando el sonido (zxv.js) */
            E.record.push(new Int16Array(Module.HEAPU8.buffer, E.core.audio(), FRAME_SAMPLES * 2).slice());
    }
    if (r & 3)
        draw();
    if (!!(r & 2) !== E.paused) {
        E.paused = !!(r & 2);
        if (hooks.onPaused)
            hooks.onPaused(E.paused);
    }
    if (hooks.afterFrame)
        hooks.afterFrame(r);
    return r;
}

function audioPaced() {
    return audio && audio.state === 'running' && !E.muted && !E.silent && workletState !== 'loading';
}

function tick() {
    if (!E.paused && !E.manual && !E.hold) {
        if (E.rush > 0) {
            for (let i = 0; i < E.rush && E.rush > 0; i++)
                frame();
            clockNext = performance.now();
        } else if (audioPaced()) {
            for (let i = 0; i < 4 && audioQueued() < audioAhead; i++)
                frame();
            clockNext = performance.now();
        } else {
            const now = performance.now();
            if (now - clockNext > 200)
                clockNext = now;                // muy atrasados: no recuperar
            for (let i = 0; i < 4 && now >= clockNext; i++) {
                frame();
                clockNext += 1000 / FRAME_HZ;
            }
        }
    }
    if (hooks.onTick)
        hooks.onTick();
    requestAnimationFrame(tick);
}

function startAudio() {
    if (!audio) {
        try {
            audio = new AudioContext({ sampleRate: RATE, latencyHint: 'interactive' });
        } catch (e) {
            return;
        }
        setupWorklet();
    }
    if (audio.state === 'suspended')
        audio.resume();
}

/* --- La tarjeta ------------------------------------------------------------------ */

let syncing = false, syncAgain = false;

/* Guarda la tarjeta en IndexedDB (sin solaparse). */
function syncCard() {
    if (syncing) {
        syncAgain = true;
        return;
    }
    syncing = true;
    E.FS.syncfs(false, () => {
        syncing = false;
        if (syncAgain) {
            syncAgain = false;
            syncCard();
        }
    });
}

function isDir(path) {
    try { return E.FS.isDir(E.FS.stat(path).mode); } catch (e) { return false; }
}

function exists(path) {
    try { E.FS.stat(path); return true; } catch (e) { return false; }
}

/* --- Entrada ---------------------------------------------------------------------- */

/* El teclado llega a un campo de texto invisible (keysIn), con el foco
 * cuando se juega. Las teclas, por su posición (KeyboardEvent.code, el código
 * HID), van a core.key al pulsarlas y soltarlas; el carácter que dan con la
 * distribución del PC, a core.text, como el texto de SDL. El carácter no se
 * saca de keydown sino de lo que escribe el campo (input y compositionend):
 * así llega ya compuesto, también con las teclas muertas (" y espacio da "),
 * la tecla Compose de Linux, los métodos de entrada y los teclados táctiles.
 * Las teclas que no dan texto (Intro, cursores, F1...) y las combinaciones
 * con Ctrl, Alt o Cmd no llegan al campo: preventDefault. */
function focusKeys() {
    keysIn.focus({ preventScroll: true });
}

/* Si la tecla puede escribir algo en el campo (sola, con Mayús o con AltGr). */
function writesText(e) {
    const altGr = e.getModifierState && e.getModifierState('AltGraph');
    if (!altGr && (e.ctrlKey || e.metaKey || e.altKey))
        return false;
    return [...e.key].length === 1 || e.key === 'Dead' || e.key === 'Process' || e.isComposing ||
        e.keyCode === 229;
}

function onKey(e, down) {
    if (down)
        startAudio();
    if (hooks.shortcut && hooks.shortcut(e, down)) {
        e.preventDefault();
        return;
    }
    if (!down || !writesText(e))
        e.preventDefault();
    const hid = HID[e.code];
    if (hid !== undefined)
        E.core.key(hid, down ? 1 : 0);
}

function sendText(s) {
    for (const ch of s)
        E.core.text(ch.codePointAt(0));
}

/* El ratón, en píxeles del cuadro de 640 x 480. Fuera de la imagen, el de la
 * máquina se queda en su borde; E.pointer (para las coordenadas) no. */
function mouseXY(e) {
    const r = canvas.getBoundingClientRect();
    const px = (e.clientX - r.left) * canvas.width / r.width, py = (e.clientY - r.top) * canvas.height / r.height;
    const s = E.shown;
    const x = s.sx + Math.floor((px - s.dx) * s.sw / s.dw);
    const y = s.sy + Math.floor((py - s.dy) * s.sh / s.dh);
    E.pointer = [x, y];
    return [Math.min(W - 1, Math.max(0, x)), Math.min(H - 1, Math.max(0, y))];
}

/* A qué punto de la página señala el ratón, como se teclea en un programa
 * («AT 10,5 · x,y 43,85 · PLOT 43,90»), o '' fuera del área de dibujo. */
function pointerText() {
    return E.pointer && E.core.mousePos ? E.core.mousePos(E.pointer[0], E.pointer[1]) : '';
}

let buttonsDown = 0;                    // los que ve la máquina

function mouseButtons(e) {
    /* Bits 0-2: izquierdo, derecho y central (spec §6.1). */
    buttonsDown = e.buttons & 7;
    E.core.mouseButtons(buttonsDown);
}

function mouseMove(e) {
    const [x, y] = mouseXY(e);
    E.core.mouseMove(x, y);
}

/* Al volver a la imagen: donde entra el puntero, y sin los botones que se
 * han soltado fuera (aquí no llega su mouseup). */
function mouseEnter(e) {
    E.core.mouseEnter();
    if (buttonsDown & ~e.buttons) {
        buttonsDown &= e.buttons;
        E.core.mouseButtons(buttonsDown);
    }
    mouseMove(e);
}

/* La rueda, en 120 por paso y hacia arriba positivo (mousefollow.h): lo que
 * dan todos los navegadores en wheelDeltaY; deltaY cambia con cada uno, con
 * el zoom y con deltaMode. Con deltaY a 0 (la rueda inclinada, un panel
 * táctil de lado) no gira. */
function mouseWheel(e) {
    const d = e.wheelDeltaY !== undefined ? e.wheelDeltaY : -e.deltaY * [1.2, 40, 120][e.deltaMode];
    if (e.deltaY && d)
        E.core.mouseWheel(Math.trunc(d) || Math.sign(d));
    e.preventDefault();
}

/* Los mandos (la disposición estándar de la Gamepad API), más lo que ponga la
 * página en extraJoy (los controles táctiles de la de un juego). */
const PADS = 4;                         /* JOY0 a JOY3 (D122) */
const lastPads = [0, 0, 0, 0];
const extraJoy = [0, 0, 0, 0];
function pollPads() {
    const pads = navigator.getGamepads ? navigator.getGamepads() : [];
    const bits = [0, 0, 0, 0];
    let n = 0;
    for (const p of pads) {
        if (!p || n >= PADS)
            continue;
        const b = i => p.buttons[i] && p.buttons[i].pressed;
        const ax = p.axes[0] || 0, ay = p.axes[1] || 0, dead = 0.37;
        let v = JOY.CONNECTED;
        if (b(15) || ax > dead) v |= JOY.RIGHT;
        if (b(14) || ax < -dead) v |= JOY.LEFT;
        if (b(13) || ay > dead) v |= JOY.DOWN;
        if (b(12) || ay < -dead) v |= JOY.UP;
        if (b(0)) v |= JOY.FIRE1;
        if (b(1)) v |= JOY.FIRE2;
        if (b(2)) v |= JOY.FIRE3;
        if (b(3)) v |= JOY.FIRE4;
        if (b(4)) v |= JOY.L;
        if (b(5)) v |= JOY.R;
        if (b(9)) v |= JOY.START;
        if (b(8)) v |= JOY.SELECT;
        bits[n++] = v;
    }
    for (n = 0; n < PADS; n++) {
        const v = bits[n] | extraJoy[n];
        if (v !== lastPads[n]) {
            E.core.joy(n, v);
            lastPads[n] = v;
        }
    }
}

/* El teclado (campo keysIn) y el ratón (sobre el canvas). */
function bindInput() {
    keysIn.addEventListener('keydown', e => onKey(e, true));
    keysIn.addEventListener('keyup', e => onKey(e, false));
    keysIn.addEventListener('blur', () => {
        if (hooks.onBlur)
            hooks.onBlur();
        E.core.releaseAll();
    });
    /* El texto: lo tecleado (insertText) y, al acabar, lo compuesto (con una
     * tecla muerta o un método de entrada; Firefox manda después un input de
     * insertCompositionText, que no cuenta). El campo se vacía cada vez. */
    keysIn.addEventListener('input', e => {
        if (e.inputType === 'insertText' && e.data && !e.isComposing)
            sendText(e.data);
        if (!e.isComposing)
            keysIn.value = '';
    });
    keysIn.addEventListener('compositionend', e => {
        if (e.data)
            sendText(e.data);
        keysIn.value = '';
    });
    canvas.addEventListener('focus', focusKeys);        /* llegar con Tab */
    canvas.addEventListener('mousedown', e => { startAudio(); focusKeys(); mouseButtons(e); e.preventDefault(); });
    canvas.addEventListener('mouseup', mouseButtons);
    canvas.addEventListener('contextmenu', e => e.preventDefault());
    canvas.addEventListener('mouseenter', mouseEnter);
    canvas.addEventListener('mousemove', mouseMove);
    canvas.addEventListener('mouseleave', () => { E.pointer = null; });
    canvas.addEventListener('wheel', mouseWheel, { passive: false });
    /* El tamaño del sitio cambia: con la ventana, la pantalla completa... */
    new ResizeObserver(() => present()).observe(canvas);
}

/* --- El arranque ------------------------------------------------------------------ */

function langCode(s) { return s.charCodeAt(0) | s.charCodeAt(1) << 8; }

/* Prepara la página: el canvas, el campo del teclado y los ganchos:
 *   card          la carpeta de la tarjeta (se guarda en IndexedDB)
 *   prepare()     antes de leer la tarjeta (poner ficheros: /romdisk.bin...)
 *   loaded(err)   con la tarjeta leída, antes de arrancar; devuelve los
 *                 idiomas [máquina, mensajes] ('es', 'en'...) y, si
 *                 quiere, las preferencias de la máquina (spec §7.11)
 *   started()     la máquina en marcha
 *   onLog(texto), onLang(código), onPrefs(n), onPaused(sí), shortcut(e, pulsada),
 *   onBlur(), beforeFrame(), afterFrame(r), onTick() */
function init(opts) {
    hooks = opts;
    canvas = opts.canvas;
    keysIn = opts.keysIn;
    gl = canvas.getContext('webgl', { alpha: true, antialias: false, preserveDrawingBuffer: true });
    ctx2d = gl ? null : canvas.getContext('2d');
    if (gl)
        glInit();
    const Module = window.Module = {
        locateFile: path => path,
        print: text => console.log(text),
        printErr: text => console.warn(text),
        onLog: text => { console.log(text); if (hooks.onLog) hooks.onLog(text); },
        onLang: code => { if (hooks.onLang) hooks.onLang(code); },
        onPrefs: prefs => { if (hooks.onPrefs) hooks.onPrefs(prefs); },
        onRuntimeInitialized: () => {
            const FS = E.FS = Module.FS;
            const c = (name, ret, args) => Module.cwrap('web_' + name, ret, args);
            E.core = {
                start: c('start', 'number', ['number', 'number', 'number']),
                reset: c('reset', 'number', []),
                ctrlAltDel: c('ctrl_alt_del', null, []),
                frame: c('frame', 'number', []),
                screen: c('screen', 'number', []),
                audio: c('audio', 'number', []),
                frames: c('frames', 'number', []),
                warnings: c('warnings', 'number', []),
                editor: c('editor', 'number', []),
                key: c('key', null, ['number', 'number']),
                text: c('text', null, ['number']),
                releaseAll: c('release_all', null, []),
                mouseEnter: c('mouse_enter', null, []),
                mouseMove: c('mouse_move', null, ['number', 'number']),
                mouseButtons: c('mouse_buttons', null, ['number']),
                mouseWheel: c('mouse_wheel', null, ['number']),
                // Las coordenadas del ratón: desde la 1.1.
                mousePos: Module._web_mouse_pos ? c('mouse_pos', 'string', ['number', 'number']) : null,
                joy: c('joy', null, ['number', 'number']),
                paste: c('paste', null, ['number', 'number']),
                type: c('type', null, ['number', 'number']),
                saveSnapshot: c('save_snapshot', 'number', ['number']),
                loadSnapshot: c('load_snapshot', 'number', ['number']),
                setStrict: c('set_strict', null, ['number']),
                setTurbo: c('set_turbo', null, ['number']),
                setLang: c('set_lang', null, ['number']),
                // Las preferencias: no las tienen los núcleos anteriores a la 0.9.
                setPrefs: Module._web_set_prefs ? c('set_prefs', null, ['number']) : null,
                setMsgLang: c('set_msg_lang', null, ['number']),
                view: c('view', 'number', ['number']),
                paused: c('paused', 'number', []),
                pause: c('pause', null, ['number']),
                step: c('step', null, []),
                // El buzón del depurador del BASIC (spec §8.2); no lo tienen
                // los núcleos anteriores a la 0.7.
                dbgRead: c('dbg_read', 'number', ['number', 'number']),
                dbgWrite: c('dbg_write', null, ['number', 'number', 'number']),
                // La unidad EXT: y la versión: desde la 0.10.
                setExt: Module._web_set_ext ? c('set_ext', 'number', ['number']) : null,
                version: Module._web_version ? c('version', 'string', []) : () => '',
            };
            FS.mkdir(opts.card);
            FS.mount(FS.filesystems.IDBFS, {}, opts.card);
            if (opts.prepare)
                opts.prepare();
            FS.syncfs(true, err => {
                const [lang, msgLang, prefs] = opts.loaded(err);
                withStr(opts.card, p => E.core.start(langCode(lang), langCode(msgLang), p));
                if (prefs && E.core.setPrefs)
                    E.core.setPrefs(prefs);
                bindInput();
                draw();
                if (opts.started)
                    opts.started();
                requestAnimationFrame(tick);
            });
        },
    };
    const script = document.createElement('script');
    script.src = HERE + 'zxv-core.js';
    document.body.append(script);
}

Object.assign(E, {
    init, langCode, withStr, draw, present, shownRect, pointerText, frame, frameCanvasNow, pixel, canvasPixel,
    showStill, clearStill, startAudio, audioPaced, audioStats, syncCard, isDir, exists, focusKeys, extraJoy,
});
return E;
})();
