#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <string>
#include <vector>
#include <random>
#include <chrono>
#include <ranges>
#include <utility>
#include <algorithm>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Galaxy.h"

constexpr const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"layout (location = 2) in float aPointSize;\n"
"layout (location = 3) in float aFrequency;\n"
"out vec3 ourColor;\n"
"uniform mat4 model;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"   gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
"   ourColor = aColor;\n"
"   gl_PointSize = aPointSize * aFrequency;\n"
"}\0";

constexpr const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec3 ourColor;\n"
"void main()\n"
"{\n"
"    vec2 p = gl_PointCoord * 2.0 - 1.0;\n"
"    float d = length(p);\n"
"\n"
"    float alpha = 1.0 - smoothstep(0.3, 1.0, d);\n"
"\n"
"    if (alpha <= 0.0)\n"
"        discard;\n"
"    FragColor = vec4(ourColor, alpha);\n"
"}\n\0";

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

int main() {

    constexpr int WIDTH = 800;
    constexpr int HEIGHT = 600;

    unsigned int VAO, VBO;
    int  success;
    char infoLog[512];

    if (!glfwInit()) {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    auto window = glfwCreateWindow(
        WIDTH, HEIGHT,
        "Ceu estrelado",
        nullptr,
        nullptr
    );

    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_PROGRAM_POINT_SIZE);

    auto vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);

    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
        return -1;
    }

    auto fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);

    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
        return -1;
    }

    auto shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);

    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
        return -1;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

	double startTime = glfwGetTime();

	std::vector<Galaxy> galaxies;

    std::mt19937 rng(std::chrono::system_clock::now().time_since_epoch().count());

    constexpr int NUMBER_OF_GALAXIES = 30;
	constexpr int NUMBER_OF_STARS_PER_GALAXY = 2000;
	constexpr float PLANET_CHANCE = 0.05f;
	constexpr int MAX_PLANETS_PER_STAR = 3;

    auto uniform = [&rng](float min, float max) {
        return std::uniform_real_distribution<float>(min, max)(rng);
	};  


    const float step = 2.0f / NUMBER_OF_GALAXIES;

    std::vector<std::pair<float, float>> xRanges, yRanges, zRanges;

    for (int i = 0; i < NUMBER_OF_GALAXIES; ++i) {
        xRanges.emplace_back(-1.0f + step * i, -1.0f + step * (i + 1));
        yRanges.emplace_back(-1.0f + step * i, -1.0f + step * (i + 1));
        zRanges.emplace_back(-1.0f + step * i, -1.0f + step * (i + 1));
    }

    std::shuffle(xRanges.begin(), xRanges.end(), rng);
    std::shuffle(yRanges.begin(), yRanges.end(), rng);
    std::shuffle(zRanges.begin(), zRanges.end(), rng);

    for (const auto&& [xRange, yRange, zRange] : std::views::zip(xRanges, yRanges, zRanges)) {
        const auto [xL, xR] = xRange;
        const auto [yL, yR] = yRange;
        const auto [zL, zR] = zRange;

        // Margem para o disco não sair do volume de recorte [-1, 1].
        const float x = uniform(xL, xR) * 0.85f;
        const float y = uniform(yL, yR) * 0.85f;
        const float z = uniform(zL, zR) * 0.85f;

        galaxies.emplace_back(x, y, z, static_cast<std::uint32_t>(rng()));
        galaxies.back().populate(NUMBER_OF_STARS_PER_GALAXY, PLANET_CHANCE, MAX_PLANETS_PER_STAR);
    }

    std::vector<Drawable> drawables;
    drawables.reserve(NUMBER_OF_GALAXIES * NUMBER_OF_STARS_PER_GALAXY * (1 + MAX_PLANETS_PER_STAR));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);   // brilho aditivo

	glm::mat4 model = glm::mat4(1.0f);
	glm::mat4 view = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);

    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(0.08f, 0.04f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        const int modelLoc = glGetUniformLocation(shaderProgram, "model");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

        const int viewLoc = glGetUniformLocation(shaderProgram, "view");
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

        const int projectionLoc = glGetUniformLocation(shaderProgram, "projection");
        glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(VAO);

		const double currentTime = glfwGetTime();
		const double deltaTime = currentTime - startTime;

        startTime = currentTime;

        drawables.clear();

        std::ranges::for_each(galaxies, [&](Galaxy& galaxy) {
            galaxy.update(deltaTime, currentTime);
            galaxy.appendTo(drawables);
        });

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(Drawable) * drawables.size(), drawables.data(), GL_DYNAMIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);

		glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(7 * sizeof(float)));
        glEnableVertexAttribArray(3);

        glUseProgram(shaderProgram);
        glDrawArrays(GL_POINTS, 0, drawables.size());

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}