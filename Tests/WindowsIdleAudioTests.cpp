#include "../Source/WindowsIdleAudio.h"
#include <cstdlib>
#include <iostream>

using scbridge::WindowsIdleAudio;

static void require(bool passed, const char* message) {
    if (!passed) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

int main() {
    WindowsIdleAudio idle;
    idle.reset(48000.0);
    require(idle.shouldRender(false), "A fresh engine went idle before processing");
    idle.rendered(479999, 0.f, true);
    require(idle.shouldRender(false), "The complete quiet interval was shortened");
    idle.rendered(1, 0.f, true);
    require(!idle.shouldRender(false), "The bridge kept rendering after the complete quiet interval");
    require(idle.shouldRender(true), "MIDI or control activity did not wake the first block");
    require(idle.shouldRender(false), "The wake did not start a new quiet interval");

    idle.rendered(479999, 0.f, true);
    idle.rendered(1, .01f, true);
    require(idle.shouldRender(false), "An audible tail was cut short");
    idle.rendered(479999, 0.f, true);
    idle.rendered(1, 0.f, false);
    require(idle.shouldRender(false), "A dropped block counted as silence");

    const uint8_t keyDown[] {0x92, 60, 90};
    const uint8_t keyUp[] {0x92, 60, 0};
    const uint8_t otherChannelOff[] {0x81, 60, 0};
    const uint8_t pedalDown[] {0xb2, 64, 127};
    const uint8_t resetControllers[] {0xb2, 121, 0};
    idle.observeMidi(keyDown, sizeof(keyDown));
    idle.observeMidi(keyDown, sizeof(keyDown));
    idle.observeMidi(otherChannelOff, sizeof(otherChannelOff));
    idle.observeMidi(keyUp, sizeof(keyUp));
    idle.rendered(480000, 0.f, true);
    require(idle.shouldRender(false), "A repeated note or another channel's note-off put the engine to sleep");

    idle.observeMidi(pedalDown, sizeof(pedalDown));
    idle.observeMidi(keyUp, sizeof(keyUp));
    idle.rendered(480000, 0.f, true);
    require(idle.shouldRender(false), "A held sustain pedal put the engine to sleep");
    idle.observeMidi(resetControllers, sizeof(resetControllers));
    idle.rendered(480000, 0.f, true);
    require(!idle.shouldRender(false), "Released keys and reset controllers prevented idle");

    idle.reset(44100.0);
    idle.rendered(440999, 0.f, true);
    require(idle.shouldRender(false), "The interval did not follow the render sample rate");
    idle.rendered(1, 0.f, true);
    require(!idle.shouldRender(false), "44.1 kHz idle never started");

    idle.reset(48000.0);
    idle.rendered(480000, 2.98e-5f, true);
    require(!idle.shouldRender(false), "The Roland engine noise floor prevented idle");
    idle.shouldRender(true);
    idle.rendered(480000, 7.0e-5f, true);
    require(idle.shouldRender(false), "Audio above the engine floor counted as silence");
}
