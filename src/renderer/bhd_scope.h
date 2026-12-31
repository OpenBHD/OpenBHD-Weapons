#pragma once

// Keep the PiP camera and the scene detector in agreement. The square
// lens viewport occupies the right side of the combined color target.
constexpr unsigned bhdLensSize(unsigned height) {
    return height > 2160 ? 1440u : height * 2 / 3;
}
