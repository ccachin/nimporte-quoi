#include <cassert>
#include <iostream>
#include <set>
#include "content.h"
#include "button.h"
static void press(Button& b, uint32_t t) {
    assert(b.update(true,t)==Gesture::None);
    assert(b.update(true,t+36)==Gesture::None);
    assert(b.update(false,t+80)==Gesture::None);
}
int main() {
    Generator g(223);
    std::set<std::string> unique;
    std::string last;
    unsigned counts[7] = {};
    for(int i=0;i<12000;++i) {
        auto m=g.draw();
        assert(!m.body.empty() && m.body!=last);
        last=m.body;
        unique.insert(m.body);
        counts[(int)m.category]++;
    }
    for(auto n:counts) assert(n>0);
    assert(unique.size()>190);
    for(int c=0;c<7;++c)
        for(int i=0;i<100;++i)
            assert(static_cast<int>(g.draw(static_cast<Category>(c)).category)==c);
    Button b;
    press(b,100); assert(b.update(false,216)==Gesture::None);
    assert(b.update(false,536)==Gesture::Single);
    press(b,600); assert(b.update(false,716)==Gesture::None);
    press(b,800); assert(b.update(false,916)==Gesture::None);
    assert(b.update(false,1236)==Gesture::Double);
    press(b,1300); assert(b.update(false,1416)==Gesture::None);
    press(b,1500); assert(b.update(false,1616)==Gesture::None);
    press(b,1700); assert(b.update(false,1816)==Gesture::Triple);
    assert(b.update(true,2000)==Gesture::None);
    assert(b.update(true,2036)==Gesture::None);
    assert(b.update(true,2886)==Gesture::Long);
    assert(b.update(true,4000)==Gesture::None);
    assert(b.update(false,4100)==Gesture::None);
    assert(b.update(false,4136)==Gesture::None);
    assert(b.update(false,4500)==Gesture::None);
    b.reset(false,5000);
    assert(b.update(true,5100)==Gesture::None);
    assert(b.update(false,5110)==Gesture::None);
    assert(b.update(false,5500)==Gesture::None);
    // Simulate first press finishing before the ESP32 has booted.
    b.wakePress(false,6000);
    assert(b.update(false,6320)==Gesture::Single);
    b.wakePress(false,7000);
    press(b,7100);
    assert(b.update(false,7216)==Gesture::None);
    assert(b.update(false,7536)==Gesture::Double);
    b.wakePress(true,8000);
    assert(b.update(true,8850)==Gesture::Long);
    assert(b.update(false,8900)==Gesture::None);
    assert(b.update(false,8936)==Gesture::None);
    assert(b.update(false,9300)==Gesture::None);
    std::cout << "OK: " << unique.size() << " unique messages; 12000 draws; all gestures tested.\n";
}
