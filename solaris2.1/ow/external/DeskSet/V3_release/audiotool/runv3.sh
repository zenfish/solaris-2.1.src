#!/bin/sh
LD_LIBRARY_PATH=/import/nmw/src/audio/tools/libdeskset:/net/beerbust/export/openwin/3.0-sparc/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH

$*
