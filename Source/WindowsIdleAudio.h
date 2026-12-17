#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace scbridge {

class WindowsIdleAudio {
public:
    void reset(double sampleRate) {
        *this = {};
        quietFramesRequired = static_cast<uint64_t>(std::max(1.0, sampleRate * quietSeconds));
    }

    bool shouldRender(bool activity) noexcept {
        if (activity) quietFrames = 0;
        return quietFrames < quietFramesRequired;
    }

    void observeMidi(const uint8_t* data, unsigned size) noexcept {
        if (size != 3 || data[1] > 127 || data[2] > 127) return;
        const auto channel = data[0] & 0x0f;
        const auto type = data[0] & 0xf0;
        if (type == 0x80 || type == 0x90) {
            auto& count = notes[channel][data[1]];
            if (type == 0x90 && data[2] != 0) {
                if (count < 255) { ++count; ++held; }
            } else if (count) { --count; --held; }
            return;
        }
        if (type != 0xb0) return;
        const auto mask = static_cast<uint16_t>(1u << channel);
        switch (data[1]) {
            case 64: setPedal(sustain, mask, data[2]); break;
            case 66: setPedal(sostenuto, mask, data[2]); break;
            case 69: setPedal(hold, mask, data[2]); break;
            case 121: sustain &= ~mask; sostenuto &= ~mask; hold &= ~mask; break;
            case 120: case 123: case 124: case 125: case 126: case 127:
                for (auto& count : notes[channel]) { held -= count; count = 0; }
                break;
            default: break;
        }
    }

    void rendered(uint32_t frames, float peak, bool complete) noexcept {
        if (!complete || !(peak <= silencePeak) || held || sustain || sostenuto || hold) {
            quietFrames = 0;
            return;
        }
        quietFrames = std::min(quietFramesRequired, quietFrames + frames);
    }

private:
    // Leave enough uninterrupted silence for gaps between effect repeats.
    static constexpr double quietSeconds = 10.0;
    // The Roland core outputs approximately one 16-bit step even with no voices.
    static constexpr float silencePeak = 2.0f / 32768.0f;

    static void setPedal(uint16_t& channels, uint16_t channel, uint8_t value) noexcept {
        if (value >= 64) channels |= channel;
        else channels &= ~channel;
    }

    std::array<std::array<uint8_t, 128>, 16> notes {};
    uint32_t held = 0;
    uint16_t sustain = 0, sostenuto = 0, hold = 0;
    uint64_t quietFrames = 0;
    uint64_t quietFramesRequired = 1;
};

}
