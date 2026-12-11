#pragma once

#include <cstddef>

#include "Drawable.h"

// Planeta em órbita kepleriana ao redor da sua estrela.
struct Planet : public Drawable {
    std::size_t starIndex {};  // índice em Galaxy::stars
    float orbitRadius {};
    float angle {};
    float angularSpeed {};     // rad/s, ω ∝ r^-1.5
    float inclination {};      // inclinação da órbita em relação ao disco
};
