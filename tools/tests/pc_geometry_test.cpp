#include <gpu/geometry_prepare.h>
#include <array>
#include <cstdio>
int main() {
    std::array<unsigned char,1100> src{}, actual{}, expected{};
    for(size_t i=0;i<src.size();++i) src[i]=(i*83+i/11+9)&255;
    unsigned cases=0;
    for(unsigned mode=0;mode<4;++mode) for(unsigned off=0;off<32;++off)
        for(unsigned n=0;n<=256;++n){
            actual.fill(0x5a); expected.fill(0x5a);
            unsigned dest=31-off;
            unsigned flip[]={0,1,3,2};
            for(unsigned i=0;i<n*4;++i) expected[dest+i]=src[off+(i^flip[mode])];
            gpu::geometry_prepare::CopyDwordsSwapped(actual.data()+dest,src.data()+off,n,mode);
            if(actual!=expected) {std::printf("Mismatch mode=%u offset=%u n=%u\n",mode,off,n);return 1;}
            ++cases;
        }
    std::printf("%u geometry copy and guard-byte checks passed\n",cases);
}
