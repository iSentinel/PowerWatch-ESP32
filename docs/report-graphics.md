# V5 report graphics foundation

The first independent encoder emits standard noninterlaced four-bit indexed
PNG with 1–16 RGB palette entries, filter 0, and a zlib stream of stored
DEFLATE blocks. Maximum dimensions are 800 x 600. Callers supply one row
of palette indices and a streaming byte sink. Scratch arrays total 1206
bytes (800 indices and a 406-byte block); actual stack use includes
call frames and must be measured on target. No heap or full framebuffer
inside the encoder. Output at maximum dimensions is below 260000 bytes;
stored DEFLATE trades file size for predictable RAM.

PNG chunks carry CRC32, zlib carries Adler-32, odd-width padding is zero.
Row/sink failure returns false and the caller must discard partial output.
Callbacks must honor the provided spans and consume bytes synchronously.
The independent host fixture checks chunk order, CRC, zlib decoding and
exact odd-width pixels, maximum dimensions and failures. Fixtures are
temporary. This is not yet a V5 chart renderer, SD writer or media upload.
