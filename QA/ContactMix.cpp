#include "ContactMix.h"
#include <cassert>
#include <cstdio>

int main(){
    using namespace sillage::mix;
    Gate shared{};
    const float left=.158f-4.f/60;
    assert(shared.admits(left,true));
    assert(!shared.admits(left,false));
    shared.personal=true;
    assert(!shared.admits(left,true) && !shared.admits(left,false));
    assert(shared.admits(0,true) && shared.admits(0,false));
    assert(!room(false,5,12,0,true) && room(false,4,12,0,true));
    assert(!room(false,3,19,0,false) && !room(false,3,17,2,false));
    assert(room(true,5,19,2,true) && room(true,6,20,2,false));
    assert(!room(true,7,20,0,true) && !room(true,6,21,0,false));
    std::puts("PASS partner first, listener first, repeats, release, contact and warning headroom");
}
