#pragma once
#include <cstdint>
#include <string>

enum class Command { None, Start, Reset };
enum class State { Idle, Running, Warning, Done };

// MicroBlue sends SOH, ID, STX, value, ETX. Ignore releases and unknown IDs.
inline Command parseCommand(const std::string& s) {
    if (s=="START" || s=="start") return Command::Start;
    if (s=="RESET" || s=="reset") return Command::Reset;
    if (s.size()<6 || s.front()!=1 || s.back()!=3) return Command::None;
    const auto sep=s.find(char(2));
    if (sep==std::string::npos || s.substr(sep+1,s.size()-sep-2)!="1")
        return Command::None;
    auto id=s.substr(1,sep-1);
    if (id=="b0" || id=="start") return Command::Start;
    if (id=="b1" || id=="reset") return Command::Reset;
    return Command::None;
}

class Countdown {
    const unsigned limit;
    uint64_t started=0;
    State state=State::Idle;
    unsigned remaining;
public:
    explicit Countdown(unsigned seconds):limit(seconds),remaining(seconds){}
    State mode() const { return state; }
    unsigned left() const { return remaining; }
    void update(uint64_t nowMs, Command command=Command::None) {
        if (command==Command::Reset) {
            state=State::Idle;
            remaining=limit;
            return;
        }
        if (state==State::Idle && command==Command::Start) {
            started=nowMs;
            state=State::Running;
        }
        if (state==State::Idle || state==State::Done) return;
        // Absolute elapsed time avoids accumulating loop delays.
        auto elapsed=(nowMs-started)/1000;
        remaining=elapsed>=limit ? 0 : limit-unsigned(elapsed);
        state=remaining==0 ? State::Done : remaining<=10 ? State::Warning : State::Running;
    }
};

class Button {
    bool raw=false, stable=false;
    uint64_t changed=0;
public:
    bool pressed(bool down,uint64_t now) {
        if (raw!=down) {raw=down; changed=now;}
        if (raw==stable || now-changed<30) return false;
        stable=raw;
        return stable;
    }
};
