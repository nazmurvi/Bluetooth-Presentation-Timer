#include "pico/stdlib.h"
#include "timer.hpp"
#include "radio.hpp"
#include <cstdio>

static_assert(TIME_LIMIT>10,"Timer must exceed the warning interval");
constexpr unsigned RESET_PIN=15;
class Led {
    unsigned pin;
public:
    explicit Led(unsigned gpio):pin(gpio) {
        gpio_init(pin);
        gpio_set_dir(pin,GPIO_OUT);
        set(false);
    }
    void set(bool on) { gpio_put(pin,on); }
};

int main() {
    stdio_init_all();
    Led green(16), yellow(17), red(18);
    gpio_init(RESET_PIN);
    gpio_set_dir(RESET_PIN,GPIO_IN);
    gpio_pull_up(RESET_PIN);
    Button reset;
    Countdown timer(TIME_LIMIT);
    const bool ble=initializeBluetooth();
    uint64_t nextPrint=0;
    const char* names[]={"IDLE","RUNNING","WARNING","DONE"};
    while (true) {
        if (ble) updateBluetooth();
        Command cmd=Command::None;
        if (ble && messageAvailable()) {
            auto msg=receiveMessage();
            cmd=parseCommand(msg);
            printf("BLE RX (hex):");
            for (unsigned char c:msg) printf(" %02X",unsigned(c));
            printf("\n");
        }
        // Single-character serial diagnostics work even without a phone.
        int ch=getchar_timeout_us(0);
        if (ch=='s'||ch=='S') cmd=Command::Start;
        if (ch=='r'||ch=='R') cmd=Command::Reset;
        auto now=time_us_64()/1000;
        if (reset.pressed(!gpio_get(RESET_PIN),now)) cmd=Command::Reset;
        auto old=timer.mode();
        auto left=timer.left();
        timer.update(now,cmd);
        auto state=timer.mode();
        green.set(state==State::Running);
        yellow.set(state==State::Warning);
        red.set(state==State::Done);
        if (old!=state || left!=timer.left() || now>=nextPrint) {
            printf("PicoTimer_Mohammed | BLE %s | %s | %u s | s=start r=reset\n",
                   ble?radioStatus():"INIT FAILED",names[int(state)],timer.left());
            nextPrint=now+2000;
        }
        sleep_ms(1);
    }
}
