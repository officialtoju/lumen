// Renders the Lumen commercials: node render.cjs <beat.mp3> <bpm> <outDir> [start|auto] [ads...]
// Needs: ffmpeg on PATH, playwright with chromium installed.
const { spawn, spawnSync } = require('child_process');
const path = require('path');
const fs = require('fs');
const { chromium } = require('playwright');

const [beat, bpmArg, outDir, startArg = 'auto', ...adArgs] = process.argv.slice(2);
const bpm = parseFloat(bpmArg);
const ads = adArgs.length ? adArgs : ['new', 'pro'];
const FPS = 30, W = 1080, H = 1920, BEATS = 48;
const duration = (BEATS * 60) / bpm;
const beatLen = 60 / bpm;
fs.mkdirSync(outDir, { recursive: true });

// Find where the beat drops: the biggest rise in loudness (1 s after vs 1 s before).
function findStart() {
  if (startArg !== 'auto') return parseFloat(startArg);
  const r = spawnSync('ffmpeg', ['-v', 'error', '-i', beat, '-ac', '1', '-ar', '8000', '-f', 'f32le', '-'], { maxBuffer: 1 << 29 });
  const s = new Float32Array(r.stdout.buffer, r.stdout.byteOffset, Math.floor(r.stdout.length / 4));
  const win = 800; // 0.1 s
  const rms = [];
  for (let i = 0; i + win <= s.length; i += win) {
    let a = 0;
    for (let j = 0; j < win; j++) a += s[i + j] * s[i + j];
    rms.push(Math.sqrt(a / win));
  }
  const mean = (a, b) => { let t = 0; for (let i = a; i < b; i++) t += rms[i]; return t / Math.max(1, b - a); };
  let best = 0, bestT = 8 * beatLen;
  for (let i = 10; i < rms.length - 20; i++) {
    const rise = mean(i, i + 10) - mean(i - 10, i);
    if (rise > best) { best = rise; bestT = i / 10; }
  }
  // snap the drop to the nearest beat from time 0 is unknown, so just use it; the drop sits at beat 8
  const start = Math.max(0, bestT - 8 * beatLen);
  console.log(`drop at ${bestT.toFixed(2)} s, video starts at ${start.toFixed(2)} s`);
  return start;
}

(async () => {
  const start = findStart();
  const browser = await chromium.launch();
  for (const ad of ads) {
    const page = await browser.newPage({ viewport: { width: W, height: H }, deviceScaleFactor: 1 });
    await page.goto('file://' + path.resolve(__dirname, 'scene.html') + '?ad=' + ad);
    await page.evaluate(() => window.ready);
    const out = path.join(outDir, `Lumen-Commercial-${ad}.mp4`);
    const ff = spawn('ffmpeg', [
      '-loglevel', 'error', '-y',
      '-f', 'image2pipe', '-framerate', String(FPS), '-c:v', 'mjpeg', '-i', '-',
      '-ss', String(start), '-t', String(duration), '-i', beat,
      '-map', '0:v', '-map', '1:a',
      '-c:v', 'libx264', '-preset', 'slow', '-crf', '17', '-pix_fmt', 'yuv420p', '-movflags', '+faststart',
      '-af', `afade=t=in:d=0.05,afade=t=out:st=${(duration - 1.2).toFixed(3)}:d=1.2`,
      '-c:a', 'aac', '-b:a', '256k', '-shortest', out,
    ], { stdio: ['pipe', 'inherit', 'inherit'] });
    const done = new Promise((res) => ff.on('close', res));
    const frames = Math.round(duration * FPS);
    for (let f = 0; f < frames; f++) {
      const b = (f / FPS) / beatLen;
      await page.evaluate((x) => window.draw(x), b);
      const jpg = await page.screenshot({ type: 'jpeg', quality: 95 });
      if (!ff.stdin.write(jpg)) await new Promise((r) => ff.stdin.once('drain', r));
      if (f % 100 === 0) console.log(`${ad}: frame ${f}/${frames}`);
    }
    ff.stdin.end();
    await done;
    // stills to check the result
    const stills = path.join(outDir, 'stills');
    fs.mkdirSync(stills, { recursive: true });
    for (const beatNo of [2, 6, 8.5, 12, 16.5, 20.5, 24.5, 28.5, 33, 37, 42, 46]) {
      await page.evaluate((x) => window.draw(x), beatNo);
      await page.screenshot({ path: path.join(stills, `${ad}-beat${beatNo}.jpg`), type: 'jpeg', quality: 80 });
    }
    await page.close();
    console.log('wrote', out);
  }
  await browser.close();
})();
