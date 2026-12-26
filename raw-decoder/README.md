# Raw decoder

`vendor/libraw.js` is [LibRaw 0.22.0](https://github.com/LibRaw/LibRaw/releases/tag/0.22.0), unmodified, compiled to WebAssembly with the small wrapper (`wrap.cpp`) and noise reduction (`denoise.h`) in this folder. LibRaw is used under the GNU LGPL 2.1; it is also offered under the CDDL 1.0. Both licences and LibRaw's copyright notice are here.

To rebuild or replace it: install [Emscripten](https://emscripten.org) (built with 3.1.6), unpack the LibRaw 0.22.0 source into this folder, then run:

```
sh build.sh LibRaw-0.22.0 ../vendor/libraw.js
```
