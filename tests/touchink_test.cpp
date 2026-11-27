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
    assert(Embed(png,original)); assert(Extract(png,recovered)); assert(!Embed(png,original));
    assert(recovered[0].rgb==0x123456);
    png[22]^=1; assert(!Extract(png,recovered));
    assert(Hits(original[0],{55,110})); assert(!Hits(original[0],{799,0}));
    assert(Decode(Encode({}),recovered) && recovered.empty());
}
