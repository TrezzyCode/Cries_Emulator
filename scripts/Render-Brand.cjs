const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const project = path.resolve(__dirname, '..');
let sharp;
for (const candidate of [process.env.CRIES_SHARP_MODULE, path.join(project,'.tools','node_modules','sharp'), path.join(os.homedir(),'.cache','codex-runtimes','codex-primary-runtime','dependencies','node','node_modules','sharp'), 'sharp'].filter(Boolean)) {
  try { sharp = require(candidate); break; } catch (error) { if (error.code !== 'MODULE_NOT_FOUND') throw error; }
}
if (!sharp) throw new Error('sharp is required. Set CRIES_SHARP_MODULE to its installed module directory.');
const brand = path.join(project,'assets','brand');
const wordmark = fs.readFileSync(path.join(brand,'cries-wordmark-c-v1.svg'));
const icon = fs.readFileSync(path.join(brand,'cries-app-icon-v1.svg'));
async function run() {
  const wordmarkOutput = path.join(brand,'cries-wordmark-c-vector-v1.png');
  if (!fs.existsSync(wordmarkOutput)) await sharp(wordmark,{density:144}).png().toFile(wordmarkOutput);
  const sizes = [16,24,32,48,64,128,256,512];
  const frames = await Promise.all(sizes.map(async size => {
    const png = await sharp(icon,{density:144}).resize(size,size).png().toBuffer();
    fs.writeFileSync(path.join(brand,`cries-icon-${size}.png`),png);
    return {size,png};
  }));
  const icoFrames = frames.filter(frame => frame.size <= 256);
  const directory = Buffer.alloc(6 + 16 * icoFrames.length);
  directory.writeUInt16LE(1,2);
  directory.writeUInt16LE(icoFrames.length,4);
  let offset = directory.length;
  icoFrames.forEach(({size,png},index) => {
    const entry = 6 + index * 16;
    directory[entry] = directory[entry+1] = size === 256 ? 0 : size;
    directory.writeUInt16LE(1,entry+4);
    directory.writeUInt16LE(32,entry+6);
    directory.writeUInt32LE(png.length,entry+8);
    directory.writeUInt32LE(offset,entry+12);
    offset += png.length;
  });
  fs.writeFileSync(path.join(brand,'cries-app-v1.ico'),Buffer.concat([directory,...icoFrames.map(frame => frame.png)]));
  console.log(JSON.stringify({pngSizes:sizes,icoSizes:icoFrames.map(frame => frame.size),source:'native SVG paths',output:brand}));
}
run().catch(error => { console.error(error); process.exitCode=1; });
