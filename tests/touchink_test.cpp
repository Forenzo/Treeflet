#include "../src/touchink.h"
#include <cassert>
int main() {
    using namespace touchink;
    Drawing original{{0x123456, 3, {{10,20},{100,200}}},{0, 8, {{799,499}}}};
    Drawing recovered;
    assert(Decode(Encode(original), recovered));
    assert(recovered.size()==2 && recovered[0].points[1].y==200 && recovered[1].thickness==8);
    auto broken=Encode(original); broken.pop_back(); assert(!Decode(broken,recovered));
    Bytes png(signature.begin(),signature.end());
    Put32(png,0); png.insert(png.end(),end_type.begin(),end_type.end());
    Put32(png,Crc(png,12,4));
    assert(!ContainsInkChunk(png));
    assert(Embed(png,original)); assert(ContainsInkChunk(png));
    assert(Extract(png,recovered)); assert(!Embed(png,original));
    assert(recovered[0].rgb==0x123456);
    png[22]^=1; assert(!Extract(png,recovered)); assert(ContainsInkChunk(png));
    auto invalid=original; invalid[0].points[0].x=width;
    assert(Encode(invalid).empty());
    invalid=original; invalid[0].thickness=0;
    assert(Encode(invalid).empty());
    auto excessive=Encode(original); excessive[4]=255;
    assert(!Decode(excessive,recovered));
    for (size_t n=0;n<8;++n) assert(!ContainsInkChunk(Bytes(n,0)));
    assert(Hits(original[0],{55,110})); assert(!Hits(original[0],{799,0}));
    assert(Decode(Encode({}),recovered) && recovered.empty());
    assert(Get32(Encode(original),0)==1);
    auto larger=original;
    assert(ResizePaper(larger,800,1000));
    assert(larger[0].points[1].y==200);
    larger.push_back({0,3,{{20,950}}});
    auto v2=Encode(larger);
    assert(Get32(v2,0)==2 && Decode(v2,recovered));
    assert(recovered.paper_width==800 && recovered.paper_height==1000);
    assert(recovered.back().points[0].y==950);
    assert(!ResizePaper(larger,800,500));
    assert(larger.paper_height==1000);
    assert(!ResizePaper(larger,1600,1600));
    auto badsize=v2; badsize[8]=255; assert(!Decode(badsize,recovered));
    auto truncated=v2; truncated.resize(12); assert(!Decode(truncated,recovered));
    assert(Decode(Encode(original),recovered));
    assert(recovered.paper_width==800 && recovered.paper_height==500);
}
