#pragma once

#include "Drawable.h"

// Estrela em órbita circular ao redor do centro da galáxia,
// descrita no plano do disco (coordenadas locais da galáxia).
struct Star : public Drawable {
    float orbitRadius {};      // distância ao eixo de rotação
    float angle {};            // ângulo atual na órbita (rad)
    float height {};           // altura acima/abaixo do plano do disco
    float angularSpeed {};     // rad/s, vindo da curva de rotação
    float baseRadius {};       // tamanho sem cintilamento
    float twinklePhase {};
    float twinkleFrequency {};
};
