#include "../timer.hpp"
#include <cassert>
#include <cstdio>
int main(){
    for(unsigned duration:{30u,180u}){
        Countdown t(duration);
        assert(t.mode()==State::Idle);
        t.update(123,Command::Start);
        assert(t.mode()==State::Running);
        auto end=123+duration*1000;
        t.update(end-10001,Command::Start);
        assert(t.left()==11 && t.mode()==State::Running);
        t.update(end-10000);
        assert(t.left()==10 && t.mode()==State::Warning);
        t.update(end-1);
        assert(t.left()==1 && t.mode()==State::Warning);
        t.update(end);
        assert(t.left()==0 && t.mode()==State::Done);
        t.update(end+1000,Command::Start);
        assert(t.mode()==State::Done);
        t.update(end+2000,Command::Reset);
        assert(t.mode()==State::Idle && t.left()==duration);
        t.update(end+3000,Command::Start);
        assert(t.mode()==State::Running);
        t.update(end+4000,Command::Reset);
        assert(t.mode()==State::Idle);
    }
    assert(parseCommand("\1b0\2" "1\3")==Command::Start);
    assert(parseCommand("\1b1\2" "1\3")==Command::Reset);
    assert(parseCommand("\1b0\2" "0\3")==Command::None);
    assert(parseCommand("START")==Command::Start);
    assert(parseCommand("RESET")==Command::Reset);
    assert(parseCommand("junk")==Command::None);
    Button b;
    assert(!b.pressed(true,10) && !b.pressed(false,15));
    assert(!b.pressed(true,20) && !b.pressed(true,49));
    assert(b.pressed(true,50) && !b.pressed(true,51));
    puts("PASS: 30s, 180s, resets, BLE decoding and debounce");
}
