#pragma once

#include <vector>
#include <cmath>
#include <random>
#include <cstdint>
#include <algorithm>
#include <glm/glm.hpp>
#include <glm/vec3.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Star.h"
#include "Planet.h"

struct Galaxy {
    std::vector<Star> stars;
    std::vector<Planet> planets;
    Point center {};
    glm::mat3 orientation { 1.0f };   // leva o plano do disco (XY local) para o mundo

    // Forma do disco
    float diskScaleLength = 0.035f;   // perfil exponencial de densidade
    float maxRadius = 0.13f;
    float diskThickness = 0.004f;
    float bulgeSize = 0.015f;
    int   armCount = 2;
    float armWinding = 2.0f;          // quanto os braços se enrolam

    // Curva de rotação: v(r) = vMax * r / sqrt(r² + rc²), plana longe do núcleo
    float vMax = 0.016f;
    float coreRadius = 0.02f;

    // Órbita dos planetas: ω = k / r^1.5 (Kepler)
    static constexpr float keplerConstant = 1.06e-3f;

    std::mt19937 rng;

    Galaxy() = default;

    Galaxy(float x, float y, float z, std::uint32_t seed)
        : center(x, y, z)
        , rng(seed)
    {
        const float twoPi = glm::two_pi<float>();

        // Cada galáxia tem uma inclinação e um ângulo de posição próprios.
        const float inclination = std::acos(uniform(-1.0f, 1.0f));
        const float positionAngle = uniform(0.0f, twoPi);
        const glm::mat4 rot =
            glm::rotate(glm::mat4(1.0f), positionAngle, glm::vec3(0.0f, 0.0f, 1.0f)) *
            glm::rotate(glm::mat4(1.0f), inclination, glm::vec3(1.0f, 0.0f, 0.0f));
        orientation = glm::mat3(rot);

        armCount = std::uniform_int_distribution<int>(2, 4)(rng);
        armWinding = uniform(1.5f, 2.6f);
        vMax *= uniform(0.7f, 1.3f);
        // Metade gira no sentido horário.
        if (uniform(0.0f, 1.0f) < 0.5f)
            vMax = -vMax;
    }

    void populate(int starCount, float planetChance, int maxPlanetsPerStar) {
        stars.reserve(starCount);

        for (int i = 0; i < starCount; ++i) {
            const float kind = uniform(0.0f, 1.0f);

            Star star;
            if (kind < 0.2f)
                makeBulgeStar(star);
            else if (kind < 0.8f)
                makeArmStar(star);
            else
                makeDiskStar(star);

            star.angularSpeed = angularSpeedAt(star.orbitRadius);
            star.twinklePhase = uniform(0.0f, glm::two_pi<float>());
            star.twinkleFrequency = uniform(1.0f, 4.0f);
            star.radius = star.baseRadius;

            stars.push_back(star);

            if (uniform(0.0f, 1.0f) < planetChance) {
                const int n = std::uniform_int_distribution<int>(1, maxPlanetsPerStar)(rng);
                for (int k = 0; k < n; ++k)
                    addPlanet(stars.size() - 1);
            }
        }

        update(0.0, 0.0);
    }

    void update(double dt, double time) {
        const float fdt = static_cast<float>(dt);
        const float t = static_cast<float>(time);

        for (auto& star : stars) {
            star.angle += star.angularSpeed * fdt;

            const glm::vec3 local(
                star.orbitRadius * std::cos(star.angle),
                star.orbitRadius * std::sin(star.angle),
                star.height);

            star.location = center + orientation * local;
            star.frequency = 0.85f + 0.15f * std::sin(t * star.twinkleFrequency + star.twinklePhase);
        }

        for (auto& planet : planets) {
            planet.angle += planet.angularSpeed * fdt;

            const float c = std::cos(planet.angle);
            const float s = std::sin(planet.angle);
            const glm::vec3 local(
                planet.orbitRadius * c,
                planet.orbitRadius * s * std::cos(planet.inclination),
                planet.orbitRadius * s * std::sin(planet.inclination));

            planet.location = stars[planet.starIndex].location + orientation * local;
        }
    }

    void appendTo(std::vector<Drawable>& out) const {
        out.insert(out.end(), stars.begin(), stars.end());
        out.insert(out.end(), planets.begin(), planets.end());
    }

private:
    float uniform(float min, float max) {
        return std::uniform_real_distribution<float>(min, max)(rng);
    }

    float gaussian(float sigma) {
        return std::normal_distribution<float>(0.0f, sigma)(rng);
    }

    float angularSpeedAt(float r) const {
        // ω = v / r = vMax / sqrt(r² + rc²): rígido no núcleo, ∝ 1/r nas bordas.
        return vMax / std::sqrt(r * r + coreRadius * coreRadius);
    }

    float sampleDiskRadius() {
        float r;
        do {
            r = -diskScaleLength * std::log(1.0f - uniform(0.0f, 0.999f));
        } while (r > maxRadius || r < 0.004f);
        return r;
    }

    void makeBulgeStar(Star& star) {
        const glm::vec3 p(gaussian(bulgeSize), gaussian(bulgeSize), gaussian(bulgeSize * 0.7f));
        star.orbitRadius = std::max(std::sqrt(p.x * p.x + p.y * p.y), 0.001f);
        star.angle = std::atan2(p.y, p.x);
        star.height = p.z;
        // População velha: estrelas amareladas e avermelhadas.
        star.color = temperatureColor(uniform(0.0f, 0.45f)) * uniform(0.7f, 1.0f);
        star.baseRadius = uniform(0.8f, 2.2f);
    }

    void makeArmStar(Star& star) {
        const float r = sampleDiskRadius();
        const int arm = std::uniform_int_distribution<int>(0, armCount - 1)(rng);
        const float armOffset = arm * glm::two_pi<float>() / armCount;
        // Espiral logarítmica, mais espalhada longe do centro.
        star.orbitRadius = r;
        star.angle = armOffset + armWinding * std::log(r / 0.01f) + gaussian(0.25f);
        star.height = gaussian(diskThickness);
        // População jovem: estrelas brancas e azuladas, algumas bem brilhantes.
        star.color = temperatureColor(uniform(0.45f, 1.0f)) * uniform(0.6f, 1.0f);
        star.baseRadius = uniform(0.0f, 1.0f) < 0.05f ? uniform(2.5f, 4.0f) : uniform(0.8f, 2.0f);
    }

    void makeDiskStar(Star& star) {
        star.orbitRadius = sampleDiskRadius();
        star.angle = uniform(0.0f, glm::two_pi<float>());
        star.height = gaussian(diskThickness * 1.5f);
        star.color = temperatureColor(uniform(0.2f, 0.8f)) * uniform(0.4f, 0.8f);
        star.baseRadius = uniform(0.6f, 1.6f);
    }

    void addPlanet(std::size_t starIndex) {
        Planet planet;
        planet.starIndex = starIndex;
        planet.orbitRadius = uniform(0.003f, 0.01f);
        planet.angle = uniform(0.0f, glm::two_pi<float>());
        planet.angularSpeed = keplerConstant / std::pow(planet.orbitRadius, 1.5f);
        if (vMax < 0.0f)
            planet.angularSpeed = -planet.angularSpeed;
        planet.inclination = gaussian(0.1f);
        planet.color = glm::vec3(uniform(0.3f, 0.7f), uniform(0.3f, 0.7f), uniform(0.3f, 0.7f));
        planet.radius = uniform(0.8f, 1.4f);
        planets.push_back(planet);
    }

    // t = 0: estrela fria (vermelha), t = 1: estrela quente (azul).
    static glm::vec3 temperatureColor(float t) {
        static const glm::vec3 stops[] = {
            { 1.00f, 0.55f, 0.35f },
            { 1.00f, 0.85f, 0.65f },
            { 1.00f, 1.00f, 1.00f },
            { 0.65f, 0.75f, 1.00f },
        };
        const float x = std::clamp(t, 0.0f, 1.0f) * 3.0f;
        const int i = std::min(static_cast<int>(x), 2);
        return glm::mix(stops[i], stops[i + 1], x - i);
    }
};
