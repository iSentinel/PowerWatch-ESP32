#include "indexed_png.hpp"
#include <array>

namespace powerwatch::graphics {
namespace {
void be32(std::uint8_t* out,std::uint32_t v) {
    for (unsigned i=0;i<4;++i) out[i]=static_cast<std::uint8_t>(v>>(24-8*i));
}
std::uint32_t crc_update(std::uint32_t crc,const std::uint8_t* data,std::size_t n) {
    for (std::size_t i=0;i<n;++i) {
        crc^=data[i];
        for (unsigned b=0;b<8;++b) crc=(crc>>1)^(0xedb88320U&(0U-(crc&1U)));
    }
    return crc;
}
struct Writer {
    ByteSink sink;
    void* context;
    bool chunk(const char* type,const std::uint8_t* data,std::size_t n) {
        std::uint8_t prefix[8]{},tail[4]{};
        be32(prefix,static_cast<std::uint32_t>(n));
        for (unsigned i=0;i<4;++i) prefix[4+i]=static_cast<std::uint8_t>(type[i]);
        auto crc=crc_update(0xffffffffU,prefix+4,4);
        be32(tail,~crc_update(crc,data,n));
        return sink(context,prefix,8) && (!n || sink(context,data,n)) &&
               sink(context,tail,4);
    }
};
struct Adler {
    std::uint32_t a=1,b=0;
    void update(const std::uint8_t* data,std::size_t n) {
        for (std::size_t i=0;i<n;++i) {
            a=(a+data[i])%65521U; b=(b+a)%65521U;
        }
    }
};
bool header(Writer& out,unsigned w,unsigned h,const Rgb* palette,unsigned colors) {
    const std::uint8_t signature[]{137,80,78,71,13,10,26,10};
    std::uint8_t ihdr[13]{};
    be32(ihdr,w); be32(ihdr+4,h); ihdr[8]=4; ihdr[9]=3;
    std::uint8_t plte[48]{};
    for (unsigned i=0;i<colors;++i) {
        plte[3*i]=palette[i].r; plte[3*i+1]=palette[i].g; plte[3*i+2]=palette[i].b;
    }
    const std::uint8_t zlib[]{0x78,0x01};
    return out.sink(out.context,signature,8) && out.chunk("IHDR",ihdr,13) &&
           out.chunk("PLTE",plte,3*colors) && out.chunk("IDAT",zlib,2);
}
bool rows(Writer& out,unsigned w,unsigned h,unsigned colors,
          RowSource row,void* ctx) {
    std::array<std::uint8_t,png_max_width> pixels{};
    std::array<std::uint8_t,6+(png_max_width+1)/2> block{};
    Adler adler;
    const unsigned len=1+(w+1)/2;
    for (unsigned y=0;y<h;++y) {
        pixels.fill(0xff);
        if (!row(ctx,y,pixels.data(),w)) return false;
        block.fill(0);
        block[0]=y==h-1?1:0;
        block[1]=static_cast<std::uint8_t>(len);
        block[2]=static_cast<std::uint8_t>(len>>8);
        block[3]=static_cast<std::uint8_t>(~len);
        block[4]=static_cast<std::uint8_t>((~len)>>8);
        for (unsigned x=0;x<w;++x) {
            if (pixels[x]>=colors) return false;
            block[6+x/2]|=static_cast<std::uint8_t>(pixels[x]<<(x%2?0:4));
        }
        adler.update(block.data()+5,len);
        if (!out.chunk("IDAT",block.data(),5+len)) return false;
    }
    std::uint8_t tail[4]{};
    be32(tail,(adler.b<<16)|adler.a);
    return out.chunk("IDAT",tail,4) && out.chunk("IEND",nullptr,0);
}
}
bool indexed_png(unsigned width,unsigned height,const Rgb* palette,
                 unsigned colors,RowSource row,void* row_ctx,
                 ByteSink sink,void* sink_ctx) {
    if (!width || width>png_max_width || !height || height>png_max_height ||
        !palette || !colors || colors>16 || !row || !sink) return false;
    Writer writer{sink,sink_ctx};
    return header(writer,width,height,palette,colors) &&
           rows(writer,width,height,colors,row,row_ctx);
}
}
