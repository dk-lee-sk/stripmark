# Stripmark

Quick picks and edits for photographers.

Sort, edit and export Canon raw photos in your browser. Free, with nothing to install, and your photos stay on your computer.

**[Open the tool](https://dk-lee-sk.github.io/stripmark/)**

![Stripmark](social.jpg)

## What it does

- **Picks:** groups copies and bursts, suggests the sharpest and best-exposed frame, and flags blur and possible closed eyes. You can change every pick.
- **Edits in batches:** select many photos and change exposure, contrast, colour, vignette, grain and more in one go. Includes automatic exposure, 46 presets and your own saved looks.
- **Raw data, when you need it:** tick Use raw data to edit the sensor data instead of the camera's JPEG. It recovers highlights the JPEG lost, lifts shadows and corrects colour casts, starting from a close match to the camera's own colours.
- **Checks:** 100% zoom, side-by-side compare, clipping and focus marks, and star ratings.
- **Exports:** JPEGs in a zip, with resizing, Instagram shapes, borders, renaming and watermarks.

Works with Canon CR2 and CR3 files, and JPEGs from any camera. Use a current version of Chrome, Edge, Firefox or Safari, ideally on a computer.

## Limits

- By default it edits the full-size JPEG that the camera stores inside each raw file, which is fast. Use raw data is slower: expect a few seconds per photo.
- With raw data on, distortion from wide lenses isn't corrected. Areas where the sensor itself was full stay white.
- There are no brushes, masks, spot removal or layers.
- Raw editing has been tested with files from the EOS 40D, 5D Mark II and M50. Other Canon models should work but haven't been checked.
- Raw files shot in HDR PQ mode and older CRW files don't load. Some early Canon DSLRs store only a small JPEG, so exports from them are small.
- Blur and closed-eye checks are estimates. Look over photos of people yourself.
- Very large batches depend on your computer's memory. It has been tested with 60 raw files of 24 megapixels.

## Privacy

Photos are processed on your device and never uploaded. The page has no accounts, cookies, ads or analytics, and its security policy blocks it from sending data to other sites. Picks, edits and settings are stored in your browser. GitHub hosts the page and can see visitors' IP addresses.

## Run it yourself

There is no build step for the page. The raw decoder is already compiled; see `raw-decoder` to rebuild it. Serve the folder with any web server:

```
python3 -m http.server 8000
```

Then open http://localhost:8000. Opening `index.html` directly from disk doesn't fully work, because browsers block it from loading the sample photos and face models.

## Problems and ideas

[Open an issue](https://github.com/dk-lee-sk/stripmark/issues) with your camera model and browser. Please don't attach photos you wouldn't want to be public.

See [THIRD-PARTY.md](THIRD-PARTY.md) for credits and licences.
