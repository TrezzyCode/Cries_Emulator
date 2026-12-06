import React, { Fragment } from 'react';
const dispersion=[5,4,3];

// Rounded-box distance and its analytic gradient, in CSS pixels. The two maps
// share one bevel so the reflected light follows the same curvature as the lens.
export function makeLens(width, height, radius) {
  const vector = document.createElement('canvas');
  const light = document.createElement('canvas');
  for (const canvas of [vector, light]) {
    canvas.width = width;
    canvas.height = height;
  }
  const vectors = vector.getContext('2d');
  const lights = light.getContext('2d');
  if (!vectors || !lights) return null;
  const map = vectors.createImageData(width, height);
  const rim = lights.createImageData(width, height);
  const bevel = Math.min(14, radius);
  for (let y = 0; y < height; y++) {
    for (let x = 0; x < width; x++) {
      const dx = x + .5 - width / 2;
      const dy = y + .5 - height / 2;
      const qx = Math.abs(dx) - width / 2 + radius;
      const qy = Math.abs(dy) - height / 2 + radius;
      const cx = Math.max(qx, 0);
      const cy = Math.max(qy, 0);
      const corner = Math.hypot(cx, cy);
      const depth = radius - corner - Math.min(Math.max(qx, qy), 0);
      const nx = Math.sign(dx) * (corner ? cx / corner : Number(qx > qy));
      const ny = Math.sign(dy) * (corner ? cy / corner : Number(qy >= qx));
      const t = Math.max(0, 1 - Math.max(0, depth) / bevel);
      const slope = t * t * (3 - 2 * t);
      const i = (y * width + x) * 4;
      map.data[i] = 128 - 127 * nx * slope;
      map.data[i + 1] = 128 - 127 * ny * slope;
      map.data[i + 3] = 255;
      if (depth < 0 || !slope) continue;
      const incidence = nx * -.56 + ny * -.83;
      const glint = Math.max(0, incidence) ** 4 + .66 * Math.max(0, -incidence) ** 7;
      const lip = Math.exp(-((depth - 1.35) ** 2) / 1.15);
      const fringe = Math.exp(-((depth - 3) ** 2) / 4);
      rim.data[i] = 233 + (incidence < 0 ? 21 : -68) * fringe;
      rim.data[i + 1] = 241 - 46 * fringe;
      rim.data[i + 2] = 255;
      rim.data[i + 3] = 255 * glint * (.76 * lip + .24 * slope);
    }
  }
  vectors.putImageData(map, 0, 0);
  lights.putImageData(rim, 0, 0);
  return { normal: vector.toDataURL(), light: light.toDataURL(), width, height };
}

export function LensFilter({ lens, id, scales = dispersion }) {
  return <svg className="header-lens-optics" width="100%" height="100%" viewBox={'0 0 ' + lens.width + ' ' + lens.height} preserveAspectRatio="none">
      <defs><filter id={id} x="0" y="0" width={lens.width} height={lens.height} colorInterpolationFilters="sRGB" filterUnits="userSpaceOnUse">
        <feImage href={lens.normal} width={lens.width} height={lens.height} preserveAspectRatio="none" result="normal" />
        {scales.map((scale, channel) => <Fragment key={scale}>
          <feDisplacementMap in="SourceGraphic" in2="normal" scale={scale} xChannelSelector="R" yChannelSelector="G" />
          <feColorMatrix type="matrix" result={'channel' + channel} values={[
            channel === 0 ? '1 0 0 0 0' : '0 0 0 0 0',
            channel === 1 ? '0 1 0 0 0' : '0 0 0 0 0',
            channel === 2 ? '0 0 1 0 0' : '0 0 0 0 0', '0 0 0 1 0'
          ].join(' ')} />
        </Fragment>)}
        <feBlend in="channel0" in2="channel1" mode="screen" />
        <feBlend in2="channel2" mode="screen" />
      </filter></defs>

    </svg>;
}
