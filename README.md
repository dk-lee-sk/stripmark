# Stripmark

Drop in a shoot, say how many photos to keep, and save finished JPEGs.

Works with Canon, Nikon, Sony and Fujifilm raw files, and JPEGs from any camera. Free, with nothing to install, and your photos stay on your computer.

**[Open the tool](https://dk-lee-sk.github.io/stripmark/)**

![Stripmark](social.jpg)

## What it does

- **Keep my best:** type a number and it picks that many across the whole shoot, by focus, exposure, open eyes and variety. It shows what just missed. On auto it keeps the best of each group of similar shots.
- **Compare faces:** lines up each person across similar frames, marks closed eyes and soft focus, and keeps the frame you choose.
- **Learns from you:** after five changes inside groups, picks shift towards what you prefer. This stays in your browser, and you can switch it off or make it forget.
- **One finish for the set:** evens out brightness between neighbouring photos and applies one look. Change a single photo whenever you like. There are 46 looks, and you can save your own.
- **Raw data when it helps:** small corrections use the camera's JPEG, which is fast. Blown highlights, dark shadows and big changes use the sensor data, starting from a close match to the camera's own colours and lens straightening.
- **Exports:** JPEGs in a zip, with resizing, Instagram shapes, borders, renaming and watermarks.

The start page has two sets of sample photos: nine small JPEGs, and three Canon raw files (67 MB). The raw samples had their GPS location and serial numbers removed.

Reads CR2, CR3, NEF, ARW, RAF and JPEG. Use a current version of Chrome, Edge, Firefox or Safari, ideally on a computer.

## Limits

- Picks are suggestions. It can't judge the moment or the expression, and sunglasses, profiles and squinting can fool the eye check. Look over photos of people yourself.
- There are no brushes, masks, spot removal or layers.
- Raw data takes several seconds per photo. Many Sony and older Fujifilm cameras store only a small JPEG, so all their exports use it.
- Above ISO 6400 the camera's own JPEG is usually cleaner, so it is used unless you choose raw or the JPEG is small.
- Lens straightening is measured from the camera's JPEG. In very plain or dark photos it can't be measured and is left out.
- Areas where the sensor itself was full stay white.
- Raw files the decoder can't read, such as Nikon's High Efficiency format, fall back to the camera's JPEG. Canon HDR PQ and older CRW files don't load.
- Very large batches depend on your computer's memory. It has been tested with 60 raw files of 24 megapixels.

Tested in Chrome and in WebKit, the engine behind Safari. Firefox hasn't been checked yet.

Raw editing has been tested with at least one file from each of these: Canon 40D, 5D Mark II, 7D Mark II, M50, R3 and R8; Nikon D90, D300, D3S, D4, D800E, D810 and D5100; Sony NEX-5N, NEX-7, A5000, A7 III and A7 IV; Fujifilm X-E1 and X-E2. Others may work but haven't been checked.

## Privacy

Photos are processed on your device and never uploaded. The page has no accounts, cookies, ads or analytics, and its security policy blocks it from sending data to other sites. Picks, edits, settings and what it learns from your changes are stored in your browser. GitHub hosts the page and can see visitors' IP addresses.

## Run it yourself

There is no build step for the page. The raw decoder is already compiled; see `raw-decoder` to rebuild it. Serve the folder with any web server:

```
python3 -m http.server 8000
```

Then open http://localhost:8000. Opening `index.html` directly from disk doesn't fully work, because browsers block it from loading the sample photos and face models.

## Problems and ideas

[Open an issue](https://github.com/dk-lee-sk/stripmark/issues) with your camera model and browser. Please don't attach photos you wouldn't want to be public.

See [THIRD-PARTY.md](THIRD-PARTY.md) for credits and licences.
