# Star Nursery

A gas cloud collapses under its own gravity into a group of stars, in your browser. Physics in C, compiled to WebAssembly; drawing in JavaScript on a canvas.

## Screenshots

| Gas cloud | Collapse into stars |
| --- | --- |
| ![Gas cloud](docs/images/1-cloud.png) | ![Collapse into stars](docs/images/2-collapse.png) |

| Following a small red star | Following a massive blue star |
| --- | --- |
| ![Following a small red star](docs/images/3-small-star.png) | ![Following a massive blue star](docs/images/4-massive-star.png) |

| Planet run, red star | Planet run, blue star |
| --- | --- |
| ![Planet run, red star](docs/images/5-disk-red.png) | ![Planet run, blue star](docs/images/6-disk-blue.png) |

## Run

Open `index.html`. It is a single file with no server or install.

## Controls

| Action | Effect |
| --- | --- |
| Drag | Turn the view |
| Pinch or scroll | Zoom |
| Tap a star | Follow it and see its mass, temperature, brightness and lifetime |
| **Watch its planets** | Start a planet run around the selected star |
| **New cloud** | Start again with a new random cloud |
| **Pause**, **Speed** | Stop time, or cycle from 0.25x to 4x |

## How it works

- **Gas:** 1,500 SPH particles with pressure, viscosity and direct-sum self-gravity.
- **Stars:** dense, isolated gas becomes a star, which then accretes bound gas nearby.
- **Planets:** 320 small bodies in a ring that merge when they touch.

## Limits

This is a demo with simplified physics. There is no heating, cooling or radiation. The planet run starts from a set-up disk, body sizes are exaggerated, and it does not depend on the selected star's mass.

## Build

```sh
pip install ziglang
python tools/build.py
node test/compare.js
```

The test runs the C physics and the original JavaScript from the same starting cloud and prints the difference.

## Layout

```
src/nursery.c   physics
web/page.html   page and drawing code
web/glue.js     loads the WebAssembly
tools/build.py  builds index.html
test/           comparison with the original JavaScript
index.html      prebuilt page
docs/images/    screenshots
```
