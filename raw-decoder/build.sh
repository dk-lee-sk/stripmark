#!/bin/sh
# Builds libraw.js (single file, no threads) from LibRaw 0.22.0. Needs Emscripten.
set -e
SRC=${1:-LibRaw-0.22.0}
OUT=${2:-libraw.js}
FILES=$(find $SRC/src -name '*.cpp' ! -name '*_ph.cpp' ! -path '*/integration/*')
mkdir -p obj
for f in $FILES wrap.cpp; do o=obj/$(echo $f | tr '/' '_').o; [ $o -nt $f ] && [ $o -nt denoise.h -o "$f" != wrap.cpp ] || echo "$f $o"; done | xargs -P 2 -L 1 sh -c 'emcc -O3 -ffast-math -msimd128 -fexceptions -w -DNO_JASPER -DNO_JPEG -DNO_LCMS -DLIBRAW_NOTHREADS -DUSE_X3FTOOLS_NO -I'$SRC' -c $0 -o $1'
emcc -O3 -msimd128 -fexceptions obj/*.o -o $OUT -s MODULARIZE=1 -s EXPORT_NAME=LibRawModule -s SINGLE_FILE=1 -s ALLOW_MEMORY_GROWTH=1 -s MAXIMUM_MEMORY=4GB -s INITIAL_MEMORY=64MB -s ENVIRONMENT=worker,web,node -s DYNAMIC_EXECUTION=0 -s FILESYSTEM=0 -s EXPORTED_FUNCTIONS=_malloc,_free -s EXPORTED_RUNTIME_METHODS=UTF8ToString,HEAPU8,HEAPU16,HEAP32
