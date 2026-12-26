# vendor/opus

The voice codec: Opus 1.6.1 (<https://opus-codec.org>), BSD licence in `opus/COPYING`. Unchanged, but only the files the game needs: `celt`, `silk` with its floating point half, `src`, `include`, without the neural parts (`dnn`) and code for single processors.

From `opus-1.6.1.tar.gz` of <https://downloads.xiph.org/releases/opus/>, SHA-256 `6ffcb593207be92584df15b32466ed64bbec99109f007c82205f0194572411a1`. `scripts/opus.sh` builds it. For a newer one take the same files; `cc -MM` names them.
