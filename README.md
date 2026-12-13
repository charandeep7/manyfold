# Manyfold

[Open the studio](https://manyfold.charandeep.net) and choose **Use example**, or select two photos. Manyfold turns the first face into exactly 10,000 cutouts shaped and shaded by the second portrait. Drag the magnifier over the mosaic to inspect individual faces.

- **Image** creates a 10,800 × 10,800 JPEG.
- **Video** creates a 15-second H.264 MP4 with an AAC soundtrack. It renders 900 frames at 60 fps, targeting 2160 × 2160. If the browser reports support only for 1080 × 1080, the studio displays the reduced resolution. Video requires a browser with WebCodecs and an H.264 encoder.
- **Inputs** can be JPG, PNG or WebP up to 20 MiB and 85 megapixels each. Use a clear front-facing source. Crop lets you choose a face and fine-tune its framing. If automatic detection fails, center the face manually in the oval.

Use a current desktop browser with WebAssembly SIMD, module workers and OffscreenCanvas. Rendering speed depends on the device. Keep the tab open until the download is ready. A large export can exhaust memory on a phone.

## Privacy and hosting

Cloudflare Workers Static Assets serves the contents of `dist/`. The static site has no photo upload endpoint, accounts, database or server renderer. The browser loads the models and the app from the same origin. Selected photos, masks, landmarks and exports stay in browser memory. Start over discards the current job and revokes its object URLs. Downloaded files stay on the user's device.

The two example faces are fictional AI-generated portraits. The cutout, preview, placement table and demonstration movie come from this pair. The demonstration movie is a smaller 1080p encode for streaming. All sounds and music are synthesized in `src/score.cjs`. Run it with Node to generate a 48 kHz stereo float32 mix in `work/`.

The build clears `dist/`, copies an explicit file list and verifies SHA-256 hashes for demo and model assets. Keep personal photos and exports outside the repository. Review the actual images, movie frames and metadata before approving any change to `approved.sha256`. The root Git ignore rules also exclude unrelated files.

## Development

Use Node.js 22.12 or newer and npm.

```sh
npm ci
npm run dev
```

Open [localhost on port 8787](http://localhost:8787). The dev command builds once before starting Wrangler. Run `npm run build` and refresh after edits.

The repository includes the compiled renderer in `engine/`. After changing C++ in `native/`, use Emscripten (tested with 5.0.7) and run `npm run compile` before building. The first compilation downloads the libjpeg port.

## Rendering

1. MediaPipe finds facial landmarks and estimates a person mask. The editor supplies normalized pixel buffers to a dedicated browser worker.
2. The C++ WebAssembly module in that worker trims the mask, samples target color and contrast, and relaxes a weighted layout of 10,000 faces. It varies the rotation, scale and depth of the copies and reduces overlap near facial features. The target supplies measurements only. The renderer paints the cutouts onto a solid background.
3. The still renderer streams bands into libjpeg. For video, the C++ timeline drives a simulated design session with Canvas 2D overlays, instanced WebGL 2 cutouts and a Canvas 2D fallback. WebCodecs and Mediabunny encode and mux the result in memory. The camera pulls back during seconds 10–13 and holds for two seconds.

## Release

The configured custom domain is `manyfold.charandeep.net`. Use a Cloudflare account with access to its zone. If adapting the app for another site, edit the Worker name and domain in `wrangler.jsonc` first.

```sh
npx wrangler whoami
npm run check
npm run deploy
```

For a smoke test, open the live page in a fresh tab, try both downloads with **Use example**, inspect the preview at high magnification and play the video. Check the network panel for same-origin asset reads only. Use ffprobe to check the MP4 frame count, duration, dimensions and audio.

## Components

The self-hosted models are Google's [Face Landmarker](https://storage.googleapis.com/mediapipe-models/face_landmarker/face_landmarker/float16/1/face_landmarker.task) and [Selfie Segmenter](https://storage.googleapis.com/mediapipe-models/image_segmenter/selfie_segmenter/float16/1/selfie_segmenter.tflite). See [software credits](src/credits.txt) for package notices. This software is based in part on the work of the Independent JPEG Group.
