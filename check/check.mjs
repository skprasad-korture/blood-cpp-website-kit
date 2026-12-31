// Opens a built site in Chrome and uses it as a visitor does: real wheel, real finger, real keys.
//   node check/check.mjs cpp/dist        (or a web address)
// It prints PASS or FAIL for each check and saves a picture of every section in check/shots.
import {createServer} from 'node:http';
import {existsSync, mkdirSync, readFileSync, rmSync, statSync} from 'node:fs';
import {dirname, extname, join, normalize} from 'node:path';
import {fileURLToPath} from 'node:url';

const {chromium} = await import('playwright-core').catch(() => {
    console.log('First run: npm install --prefix check');
    process.exit(2);
});
const target = process.argv[2];
if (!target) { console.log('Use: node check/check.mjs <dist folder or web address>'); process.exit(2); }

let url = target, server;
if (!/^https?:/.test(target)) {
    if (!existsSync(join(target, 'index.html'))) { console.log(`No index.html in ${target}. Run ./build.sh first.`); process.exit(2); }
    const types = {'.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm', '.css': 'text/css', '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.webp': 'image/webp'};
    server = createServer((q, r) => {
        let f = join(target, normalize(decodeURIComponent(q.url.split('?')[0])));
        if (existsSync(f) && statSync(f).isDirectory()) f = join(f, 'index.html');
        if (!existsSync(f)) { r.writeHead(404).end(); return; }
        r.writeHead(200, {'content-type': types[extname(f)] || 'application/octet-stream'}).end(readFileSync(f));
    });
    await new Promise(done => server.listen(0, '127.0.0.1', done));
    url = `http://127.0.0.1:${server.address().port}/`;
}

const chrome = process.env.CHROME;
const browser = await chromium.launch({
    ...(chrome ? {executablePath: chrome} : {channel: 'chrome'}),
    args: ['--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'],   // also works on a computer with no graphics chip
}).catch(e => { console.log('Chrome did not start. Install Google Chrome, or set CHROME=/path/to/chrome\n' + e.message); process.exit(2); });

const shots = join(dirname(fileURLToPath(import.meta.url)), 'shots');
rmSync(shots, {recursive: true, force: true});
mkdirSync(shots, {recursive: true});
let passed = 0, failed = 0, looks = 0;
const say = (name, ok, more = '') => { ok ? passed++ : failed++; console.log(`${ok ? 'PASS' : 'FAIL'}  ${name}${!ok && more !== '' ? '  -> ' + more : ''}`); };
const where = p => p.evaluate(() => {
    const s = [...document.querySelectorAll('main>section')];
    return s.findIndex(e => Math.abs(e.getBoundingClientRect().top) < 3);
});

async function visit(name, width, height, density, finger) {
    const context = await browser.newContext({viewport: {width, height}, deviceScaleFactor: density, hasTouch: finger, isMobile: finger});
    const p = await context.newPage(), errors = [];
    p.on('pageerror', e => errors.push(e.message));
    p.on('console', m => { if (m.type() === 'error') errors.push(m.text()); });
    await p.goto(url);
    const alive = await p.waitForSelector('html.live', {timeout: 20000}).then(() => true, () => false);
    say(`${name}: the picture starts`, alive, errors.join(' | ') || 'html.live never came');
    if (!alive) return context.close();
    await p.waitForTimeout(1200);
    const n = await p.locator('main>section').count(), finger1 = await context.newCDPSession(p);

    const tall = await p.evaluate(() => [...document.querySelectorAll('main>section')].filter(s => s.offsetHeight > innerHeight + 1).map(s => s.id));
    say(`${name}: every section fits on the screen`, !tall.length, `too tall: ${tall}`);
    const wide = await p.evaluate(() => [...document.querySelectorAll('main *')].filter(e => { const r = e.getBoundingClientRect(); return r.width && (r.right > innerWidth + 1 || r.left < -1); }).map(e => e.tagName + ' ' + e.textContent.slice(0, 30)));
    say(`${name}: nothing is cut at the sides`, !wide.length, wide.slice(0, 3).join(' | '));
    const small = await p.evaluate(() => [...document.querySelectorAll('main a.button,main button,main input')].filter(e => e.offsetHeight < 44).map(e => e.textContent || e.tagName));
    say(`${name}: buttons are big enough for a thumb`, !small.length, small.join(' | '));
    const sharp = await p.evaluate(() => { const c = document.getElementById('canvas'), d = Math.min(devicePixelRatio, 3); return Math.abs(c.width - c.clientWidth * d) <= 1 && Math.abs(c.height - c.clientHeight * d) <= 1; });
    say(`${name}: the picture has the full sharpness of the screen`, sharp);

    const move = async way => {
        if (finger) {
            const at = k => [{x: width / 2, y: height * (.5 - way * (k / 8 - .5) * .3)}];
            await finger1.send('Input.dispatchTouchEvent', {type: 'touchStart', touchPoints: at(0)});
            for (let k = 1; k <= 8; k++) { await finger1.send('Input.dispatchTouchEvent', {type: 'touchMove', touchPoints: at(k)}); await p.waitForTimeout(16); }
            await finger1.send('Input.dispatchTouchEvent', {type: 'touchEnd', touchPoints: []});
        } else {
            await p.mouse.move(width * .2, height * .5);
            await Promise.all([1, 2, 3, 4].map(() => p.mouse.wheel(0, 100 * way)));
        }
        // Wait until the page has moved and stands still. A slow computer needs more time.
        let last = -1, same = 0;
        for (let k = 0; k < 40 && (same < 5 || k < 9); k++) {
            await p.waitForTimeout(150);
            const y = await p.evaluate(() => scrollY);
            same = y === last ? same + 1 : 0;
            last = y;
        }
        await p.waitForTimeout(500);
    };
    const wrong = [], dead = [], under = [];
    for (let i = 0; i < n; i++) {
        if (i) await move(1);
        if (!tall.length && await where(p) !== i) wrong.push(`${i} (is at ${await where(p)})`);
        const section = p.locator('main>section').nth(i);
        for (const b of await section.locator('[data-click]').all()) { finger ? await b.tap() : await b.click(); await p.waitForTimeout(700); }
        for (const box of await section.locator('[data-input]').all()) {
            await box.click();
            await p.keyboard.type('AB 1', {delay: 40});
            const got = await box.inputValue();
            if (!got.startsWith('A')) dead.push(`typed "AB 1", got "${got}"`);
            await p.waitForTimeout(900);
        }
        await p.screenshot({path: join(shots, `${name}-${i + 1}.png`)});
        const boxes = await section.evaluate(s => [...s.querySelectorAll('h1,h2,p,label')].map(e => { const r = document.createRange(); r.selectNodeContents(e); const b = r.getBoundingClientRect(); return {x: b.x, y: b.y, w: b.width, h: b.height, t: e.textContent.slice(0, 24)}; }));
        await p.evaluate(() => { document.querySelector('main').style.visibility = 'hidden'; });
        const bare = (await p.screenshot()).toString('base64');
        await p.evaluate(() => { document.querySelector('main').style.visibility = ''; });
        under.push(...await p.evaluate(async ([png, boxes, d]) => {   // is there something of the picture behind these words?
            const i = await createImageBitmap(await (await fetch('data:image/png;base64,' + png)).blob());
            const g = new OffscreenCanvas(i.width, i.height).getContext('2d');
            g.drawImage(i, 0, 0);
            return boxes.filter(b => {
                const w = Math.floor(b.w * d), h = Math.floor(b.h * d);
                if (w < 1 || h < 1) return false;
                const a = g.getImageData(b.x * d, b.y * d, w, h).data;
                let far = 0;
                for (let k = 0; k < a.length; k += 4) if (Math.abs(a[k] - a[0]) + Math.abs(a[k + 1] - a[1]) + Math.abs(a[k + 2] - a[2]) > 60) far++;
                return far > a.length / 4 * .005;
            }).map(b => b.t);
        }, [bare, boxes, density]));
    }
    say(`${name}: one flick = one section, forward`, !wrong.length, `wrong at ${wrong}`);
    if (n > 1 && !tall.length) { await move(-1); say(`${name}: one flick = one section, back`, await where(p) === n - 2, `is at ${await where(p)}`); }
    if (under.length) { looks++; console.log(`LOOK  ${name}: the picture is behind these words, can you read them?  -> ${under.join(' | ')}`); }
    if (await p.locator('[data-input]').count()) say(`${name}: text boxes take real key presses`, !dead.length, dead.join(' | '));
    say(`${name}: no errors`, !errors.length, errors.slice(0, 3).join(' | '));
    await context.close();
}

async function without() {
    const plain = await browser.newContext({javaScriptEnabled: false}), p = await plain.newPage();
    await p.goto(url);
    const heads = await p.locator('main h1, main h2').count(), count = await p.locator('main>section').count();
    say('the words are there without JavaScript', heads >= count && count > 0 && await p.locator('h1').first().isVisible(), `${heads} headings, ${count} sections`);
    say('exactly one h1, a title and a description', await p.locator('h1').count() === 1 && !!(await p.title()) && !!(await p.locator('meta[name=description]').getAttribute('content')));
    await plain.close();

    const calm = await browser.newContext({reducedMotion: 'reduce', viewport: {width: 1000, height: 700}}), q = await calm.newPage();
    await q.goto(url);
    await q.waitForSelector('html.live', {timeout: 20000}).catch(() => {});
    let still = true;
    for (let i = 0; i < await q.locator('main>section').count(); i++) {
        await q.evaluate(k => document.querySelectorAll('main>section')[k].scrollIntoView({behavior: 'instant'}), i);
        await q.waitForTimeout(500);
        const a = await q.screenshot();
        await q.waitForTimeout(400);
        if (!a.equals(await q.screenshot())) still = false;
    }
    say('the picture stands still for people who ask for less motion', still);
    await calm.close();
}

// A visitor whose browser cannot draw: from the start, and in the middle of a visit.
async function noGraphics() {
    const blind = await chromium.launch({...(chrome ? {executablePath: chrome} : {channel: 'chrome'}), args: ['--disable-3d-apis']});
    const note = p => p.locator('#kit-note');
    for (const [name, width, height] of [['laptop', 1440, 900], ['small-phone', 375, 667], ['sideways', 844, 390]]) {
        const p = await blind.newPage({viewport: {width, height}}), errors = [];
        p.on('pageerror', e => errors.push(e.message));
        await p.goto(url);
        await p.waitForSelector('html.live', {timeout: 20000}).catch(() => {});
        say(`${name}, no graphics: a note says so`, await note(p).isVisible().catch(() => false));
        await p.screenshot({path: join(shots, `no-graphics-${name}.png`)});
        const dead = [];
        for (const b of await p.locator('main button, main a, main input').all()) {
            await b.scrollIntoViewIfNeeded();
            await p.waitForTimeout(700);
            // Playwright refuses to click something that is hidden or has the note on top of it.
            await b.click({trial: true, timeout: 3000}).catch(() => dead.push(''));
            if (dead.at(-1) === '') { dead.pop(); dead.push(await b.textContent()); continue; }
            if (await b.getAttribute('data-click') !== null) await b.click();
            if (await b.getAttribute('data-input') !== null) { await b.click(); await p.keyboard.type('AB 1', {delay: 30}); if (!(await b.inputValue()).startsWith('A')) dead.push('text box'); }
        }
        say(`${name}, no graphics: buttons, links and text boxes still work`, !dead.length && !errors.length, [...dead, ...errors].join(' | '));
        const on = await p.evaluate(() => {
            const a = document.getElementById('kit-note'), n = a.getBoundingClientRect(), out = [];
            for (const s of document.querySelectorAll('main>section')) {
                if (s.offsetHeight > innerHeight + 1) continue;
                const top = s.getBoundingClientRect().top;
                for (const e of s.children) {
                    const range = document.createRange(); range.selectNodeContents(e);
                    const r = range.getBoundingClientRect();
                    if (r.left < n.right && r.right > n.left && r.top - top < n.bottom && r.bottom - top > n.top) out.push(e.textContent.slice(0, 24));
                }
            }
            return out;
        });
        say(`${name}, no graphics: the note is not on top of the words`, !on.length, on.join(' | '));
        await note(p).locator('button').click();
        say(`${name}, no graphics: the note can be closed`, !await note(p).isVisible());
        await p.close();
    }
    await blind.close();

    const p = await browser.newPage({viewport: {width: 1000, height: 700}}), errors = [];
    p.on('pageerror', e => errors.push(e.message));
    await p.goto(url);
    await p.waitForSelector('html.live', {timeout: 20000}).catch(() => {});
    await p.waitForTimeout(800);
    const quiet = !await note(p).isVisible();
    const lose = await p.evaluateHandle(() => { const c = document.getElementById('canvas'); return (c.getContext('webgl2') || c.getContext('webgl')).getExtension('WEBGL_lose_context'); });
    await lose.evaluate(e => e.loseContext());
    await p.waitForTimeout(2500);
    say('graphics stop in the middle: the note comes, and not before', quiet && await note(p).isVisible());
    await lose.evaluate(e => e.restoreContext());
    await p.waitForTimeout(1500);
    const colors = await p.evaluate(async png => {   // is there a picture again?
        const i = await createImageBitmap(await (await fetch('data:image/png;base64,' + png)).blob()), g = new OffscreenCanvas(i.width, i.height).getContext('2d');
        g.drawImage(i, 0, 0);
        const a = new Uint32Array(g.getImageData(0, 0, i.width, i.height).data.buffer);
        return new Set(a).size;
    }, (await p.addStyleTag({content: 'main{visibility:hidden}'}).then(() => p.screenshot())).toString('base64'));
    say('graphics come back: the note goes and the picture is there', !await note(p).isVisible() && colors > 1 && !errors.length, `${colors} colours, ${errors.join(' | ')}`);
    await p.close();
}

// A real phone changes while you use it: the browser bars come and go, you reload, you turn it. After each change the
// picture must be the same as on a phone that was like that from the start. "Less motion" makes the picture stand still,
// so two pictures can be compared.
async function phoneChanges(name, width, height, density) {
    const bars = 56, context = await browser.newContext({viewport: {width, height}, deviceScaleFactor: density, isMobile: true, hasTouch: true, reducedMotion: 'reduce'});
    const errors = [];
    // The canvas is as high as the screen without the bars. The test browser has no bars, so give it that height here.
    const shape = async (p, w, h, full) => {
        await p.setViewportSize({width: w, height: h});
        await p.evaluate(full => { (document.getElementById('test-bars') || document.head.appendChild(Object.assign(document.createElement('style'), {id: 'test-bars'}))).textContent = `#canvas{height:${full}px!important}`; }, full);
        await p.waitForTimeout(900);
    };
    const start = async p => { await p.waitForSelector('html.live', {timeout: 20000}).catch(() => {}); };
    const open = async () => { const p = await context.newPage(); p.on('pageerror', e => errors.push(e.message)); await p.goto(url); await start(p); return p; };
    const look = async p => {
        const size = await p.evaluate(() => { const c = document.getElementById('canvas'); document.querySelector('main').style.visibility = 'hidden'; return `${c.width} x ${c.height}`; });
        const png = (await p.screenshot()).toString('base64');
        await p.evaluate(() => { document.querySelector('main').style.visibility = ''; });
        return {size, png};
    };
    const used = await open(), bad = [];
    const same = async (what, w, h, full) => {
        await shape(used, w, h, full);
        const fresh = await open();
        await shape(fresh, w, h, full);
        await fresh.reload();
        await start(fresh);
        await shape(fresh, w, h, full);
        const a = await look(used), b = await look(fresh);
        const off = await fresh.evaluate(async pngs => {   // how much of the screen is different, in percent
            const [a, b] = await Promise.all(pngs.map(async png => {
                const i = await createImageBitmap(await (await fetch('data:image/png;base64,' + png)).blob()), g = new OffscreenCanvas(i.width, i.height).getContext('2d');
                g.drawImage(i, 0, 0);
                return g.getImageData(0, 0, i.width, i.height).data;
            }));
            let n = 0;
            for (let k = 0; k < a.length; k += 4) if (Math.abs(a[k] - b[k]) + Math.abs(a[k + 1] - b[k + 1]) + Math.abs(a[k + 2] - b[k + 2]) > 60) n++;
            return n / a.length * 400;
        }, [a.png, b.png]);
        if (a.size !== b.size || off > 1) bad.push(`${what}: ${a.size}, not ${b.size}, ${off.toFixed(1)}% of the screen is wrong`);
        await fresh.close();
    };
    await shape(used, width, height - bars, height);
    await same('bars gone', width, height, height);
    await used.screenshot({path: join(shots, `${name}-bars-gone.png`)});
    await same('bars back', width, height - bars, height);
    await same('turned', height, width, width);
    await same('turned back', width, height, height);
    say(`${name}: the picture stays right when the browser bars move and the phone turns`, !bad.length && !errors.length, [...bad, ...errors].join(' | '));
    await context.close();
}

await Promise.all([noGraphics(), visit('laptop', 1440, 900, 1, false), visit('phone', 390, 844, 2, true), visit('small-phone', 375, 667, 2, true), visit('sideways', 844, 390, 2, true), without()]);
await Promise.all([phoneChanges('iphone', 393, 852, 3), phoneChanges('android', 411, 836, 3.5)]);
await browser.close();
server?.close();
console.log(`\n${passed} passed, ${failed} failed, ${looks} to look at. Now look at the pictures in check/shots: a program cannot see if a page is ugly.`);
process.exit(failed ? 1 : 0);
