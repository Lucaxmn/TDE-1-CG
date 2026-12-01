#include "TDE1Scene.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace
{
    namespace fs = std::filesystem;

    std::string FindResourceRoot()
    {
        const fs::path candidates[] = {
            "Scenes/TDE1", "../../Scenes/TDE1", "../../../Scenes/TDE1"
        };
        for (const fs::path& candidate : candidates)
        {
            if (fs::exists(candidate / "Scene.vert") && fs::exists(candidate / "Assets/Casa.txt"))
                return candidate.string();
        }
        throw std::runtime_error("Scenes/TDE1 resources not found. Run from the project or bin/Debug folder.");
    }

    bool ReadNumbers(const std::string& line, float* values, int count)
    {
        std::string cleaned = line;
        std::replace(cleaned.begin(), cleaned.end(), ',', ' ');
        std::istringstream stream(cleaned);
        for (int i = 0; i < count; ++i)
        {
            if (!(stream >> values[i]))
                return false;
        }
        float extra;
        return !(stream >> extra);
    }

    glm::mat4 Model(const glm::vec3& position, const glm::vec3& scale)
    {
        return glm::scale(glm::translate(glm::mat4(1.0f), position), scale);
    }
}

TDE1Scene::TDE1Scene(unsigned int exercise)
    : exercise_(exercise), random_(std::random_device{}())
{
    resourceRoot_ = FindResourceRoot();
    SetInitialCamera();

    cube_.generateCube();
    sphere_.generateSphere(1.0f, 32, 20);
    cylinder_.generateCylinder();
    cone_.generateCone();
    plane_.generatePlane(1.0f, 1.0f);
    cube_.setupBuffers();
    sphere_.setupBuffers();
    cylinder_.setupBuffers();
    cone_.setupBuffers();
    plane_.setupBuffers();

    const fs::path root(resourceRoot_);
    shader_.LoadShader("TDE1", (root / "Scene.vert").string().c_str(),
        (root / "Scene.frag").string().c_str());
    textures_.LoadTextureMipMap(0, (root / "Assets/CasaAtlas.jpg").string().c_str());
    textures_.LoadTextureMipMap(1, (root / "Assets/CRATE.BMP").string().c_str());
    textures_.LoadTextureMipMap(2, (root / "Assets/grama.bmp").string().c_str());
    textures_.LoadTextureMipMap(3, (root / "Assets/CasaTex.jpg").string().c_str());

    ResetPiles();
    if (!LoadHouse((root / "Assets/Casa.txt").string()))
        std::cerr << loadError_ << std::endl;
    BuildGables();
}

TDE1Scene::~TDE1Scene()
{
    if (houseVAO_) glDeleteVertexArrays(1, &houseVAO_);
    if (houseVBO_) glDeleteBuffers(1, &houseVBO_);
    if (gableVAO_) glDeleteVertexArrays(1, &gableVAO_);
    if (gableVBO_) glDeleteBuffers(1, &gableVBO_);
}

void TDE1Scene::SetInitialCamera()
{
    switch (exercise_)
    {
    case 1: camera_ = CCamera(glm::vec3(0.0f, 4.2f, 15.0f), glm::vec3(0, 1, 0), -90.0f, -11.0f); break;
    case 2: camera_ = CCamera(glm::vec3(0.0f, 6.8f, 22.0f), glm::vec3(0, 1, 0), -90.0f, -10.0f); break;
    case 3: camera_ = CCamera(glm::vec3(7.0f, 5.5f, 12.0f), glm::vec3(0, 1, 0), -120.0f, -13.0f); break;
    default: camera_ = CCamera(glm::vec3(10.0f, 6.0f, 16.0f), glm::vec3(0, 1, 0), -120.0f, -10.0f); break;
    }
    camera_.MovementSpeed = 8.0f;
}

void TDE1Scene::DrawPrimitive(CPrimitives& primitive, const glm::mat4& model,
    const glm::vec3& color, int texture, const glm::vec2& uvOffset, const glm::vec2& uvScale)
{
    shader_.SetMat4("uModel", model);
    shader_.SetVec3("uColor", color);
    shader_.SetBool("uUseTexture", texture >= 0);
    shader_.SetVec2("uUVOffset", uvOffset);
    shader_.SetVec2("uUVScale", uvScale);
    if (texture >= 0)
    {
        glActiveTexture(GL_TEXTURE0);
        textures_.ApplyTexture(static_cast<unsigned int>(texture));
    }
    primitive.render();
}

void TDE1Scene::DrawCube(const glm::vec3& position, const glm::vec3& scale,
    const glm::vec3& color, int texture, const glm::vec2& uvOffset,
    const glm::vec2& uvScale, float rotationX)
{
    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, glm::radians(rotationX), glm::vec3(1, 0, 0));
    model = glm::scale(model, scale);
    DrawPrimitive(cube_, model, color, texture, uvOffset, uvScale);
}

void TDE1Scene::DrawSphere(const glm::vec3& position, const glm::vec3& scale,
    const glm::vec3& color)
{
    DrawPrimitive(sphere_, Model(position, scale), color);
}

void TDE1Scene::DrawTree(const glm::vec3& position, const glm::vec3& scale)
{
    glm::mat4 tree = glm::scale(glm::translate(glm::mat4(1.0f), position), scale);
    DrawPrimitive(cylinder_, tree * Model(glm::vec3(0, 0.62f, 0), glm::vec3(0.18f, 0.62f, 0.18f)),
        glm::vec3(0.48f, 0.22f, 0.07f));
    DrawPrimitive(cone_, tree * Model(glm::vec3(0, 1.35f, 0), glm::vec3(1.0f, 0.75f, 1.0f)),
        glm::vec3(0.05f, 0.43f, 0.10f));
    DrawPrimitive(cone_, tree * Model(glm::vec3(0, 2.05f, 0), glm::vec3(0.82f, 0.70f, 0.82f)),
        glm::vec3(0.06f, 0.58f, 0.12f));
    DrawPrimitive(cone_, tree * Model(glm::vec3(0, 2.67f, 0), glm::vec3(0.61f, 0.62f, 0.61f)),
        glm::vec3(0.09f, 0.72f, 0.15f));
}

void TDE1Scene::DrawSnowman(const glm::vec3& position)
{
    // The lower snowball stays on the ground while the figure sways around its center.
    glm::mat4 pivot = glm::translate(glm::mat4(1.0f), position + glm::vec3(0, 0.87f, 0));
    pivot = glm::rotate(pivot, glm::radians(45.0f * std::sin(elapsed_ * 1.35f)), glm::vec3(0, 0, 1));
    pivot = glm::translate(pivot, glm::vec3(0, -0.87f, 0));
    const glm::vec3 snow(0.96f, 0.98f, 1.0f);
    const glm::vec3 coal(0.02f, 0.025f, 0.04f);
    DrawPrimitive(sphere_, pivot * Model(glm::vec3(0, 0.87f, 0), glm::vec3(0.87f)), snow);
    DrawPrimitive(sphere_, pivot * Model(glm::vec3(0, 2.02f, 0), glm::vec3(0.63f)), snow);
    DrawPrimitive(sphere_, pivot * Model(glm::vec3(0, 2.91f, 0), glm::vec3(0.47f)), snow);
    DrawPrimitive(cylinder_, pivot * Model(glm::vec3(0, 3.39f, 0), glm::vec3(0.67f, 0.06f, 0.67f)),
        glm::vec3(0.05f, 0.10f, 0.78f));
    DrawPrimitive(cylinder_, pivot * Model(glm::vec3(0, 3.65f, 0), glm::vec3(0.42f, 0.27f, 0.42f)),
        glm::vec3(0.08f, 0.15f, 0.90f));
    for (float x : { -0.17f, 0.17f })
        DrawPrimitive(sphere_, pivot * Model(glm::vec3(x, 3.03f, 0.44f), glm::vec3(0.055f)), coal);
    for (float y : { 1.86f, 2.13f, 2.40f })
        DrawPrimitive(sphere_, pivot * Model(glm::vec3(0, y, 0.62f), glm::vec3(0.068f)),
            glm::vec3(0.90f, 0.05f, 0.04f));
    glm::mat4 nose = glm::translate(pivot, glm::vec3(0, 2.87f, 0.53f));
    nose = glm::rotate(nose, glm::radians(90.0f), glm::vec3(1, 0, 0));
    DrawPrimitive(cone_, glm::scale(nose, glm::vec3(0.11f, 0.29f, 0.11f)),
        glm::vec3(1.0f, 0.32f, 0.02f));
}

void TDE1Scene::DrawExercise1()
{
    DrawPrimitive(plane_, Model(glm::vec3(0, -0.03f, 0), glm::vec3(34, 1, 34)),
        glm::vec3(0.92f, 0.90f, 0.96f));
    DrawTree(glm::vec3(-4.5f, 0, -2.0f), glm::vec3(1.45f));
    DrawTree(glm::vec3(-7.7f, 0, 2.6f), glm::vec3(1.1f));
    DrawTree(glm::vec3(4.3f, 0, -3.2f), glm::vec3(1.25f));
    DrawTree(glm::vec3(7.2f, 0, 0.8f), glm::vec3(0.95f));
    DrawTree(glm::vec3(0.6f, 0, -7.0f), glm::vec3(0.9f));
    DrawSnowman(glm::vec3(0.0f, 0, 1.1f));
    // Small snowflakes use the same sphere primitive as the snowman.
    for (int i = 0; i < 55; ++i)
    {
        float x = std::sin(i * 29.13f) * 12.0f;
        float z = std::cos(i * 17.43f) * 11.0f;
        float y = 0.5f + std::fmod(i * 1.71f - elapsed_ * (0.35f + (i % 4) * 0.08f) + 1000.0f, 8.0f);
        DrawSphere(glm::vec3(x, y, z), glm::vec3(0.035f + (i % 3) * 0.01f),
            glm::vec3(0.96f, 0.98f, 1.0f));
    }
}

void TDE1Scene::ResetPiles()
{
    pileCounts_.fill(0);
    falling_ = FallingCube{};
    spawnClock_ = 0.0f;
    restartClock_ = 0.0f;
    allFull_ = false;
}

void TDE1Scene::SpawnCube()
{
    std::vector<int> available;
    for (int pile = 0; pile < 5; ++pile)
        if (pileCounts_[pile] < 10) available.push_back(pile);
    if (available.empty()) return;

    std::uniform_int_distribution<size_t> choose(0, available.size() - 1);
    std::uniform_real_distribution<float> channel(0.25f, 1.0f);
    falling_.active = true;
    falling_.pile = available[choose(random_)];
    falling_.level = pileCounts_[falling_.pile];
    falling_.y = 12.0f;
    falling_.color = glm::vec3(channel(random_), channel(random_), channel(random_));
}

void TDE1Scene::UpdatePiles(float deltaTime)
{
    if (allFull_)
    {
        restartClock_ += deltaTime;
        if (restartClock_ >= 1.0f) ResetPiles();
        return;
    }

    if (falling_.active)
    {
        const float targetY = 0.5f + static_cast<float>(falling_.level);
        falling_.y = std::max(targetY, falling_.y - 18.0f * deltaTime);
        if (falling_.y <= targetY)
        {
            pileColors_[falling_.pile][falling_.level] = falling_.color;
            ++pileCounts_[falling_.pile];
            falling_.active = false;
            allFull_ = std::all_of(pileCounts_.begin(), pileCounts_.end(),
                [](int count) { return count == 10; });
        }
    }

    spawnClock_ += deltaTime;
    if (spawnClock_ >= 1.0f && !falling_.active && !allFull_)
    {
        spawnClock_ -= 1.0f;
        SpawnCube();
    }
}

void TDE1Scene::DrawExercise2()
{
    const glm::vec3 metal(0.55f, 0.61f, 0.68f);
    DrawCube(glm::vec3(0, -0.17f, 0), glm::vec3(14.5f, 0.34f, 2.0f), metal);
    DrawCube(glm::vec3(-7.15f, 5.0f, 0), glm::vec3(0.32f, 10.4f, 2.0f), metal);
    DrawCube(glm::vec3(7.15f, 5.0f, 0), glm::vec3(0.32f, 10.4f, 2.0f), metal);
    for (int pile = 0; pile < 5; ++pile)
    {
        const float x = (pile - 2) * 2.65f;
        for (int level = 0; level < pileCounts_[pile]; ++level)
            DrawCube(glm::vec3(x, 0.5f + level, 0), glm::vec3(1.0f), pileColors_[pile][level]);
    }
    if (falling_.active)
        DrawCube(glm::vec3((falling_.pile - 2) * 2.65f, falling_.y, 0),
            glm::vec3(1.0f), falling_.color);
}

void TDE1Scene::DrawExercise3()
{
    const glm::vec3 white(1.0f);
    DrawPrimitive(plane_, Model(glm::vec3(0, -0.04f, 0), glm::vec3(40, 1, 40)),
        white, 2, glm::vec2(0), glm::vec2(18));

    // House wall, door and shutters use different regions of the supplied atlas.
    DrawCube(glm::vec3(0, 1.50f, 0), glm::vec3(5.4f, 3.0f, 3.8f),
        white, 0, glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.5f));
    DrawCube(glm::vec3(0.95f, 1.03f, 1.93f), glm::vec3(0.90f, 1.80f, 0.04f),
        white, 0, glm::vec2(0.193f, 0.502f), glm::vec2(0.160f, 0.285f));
    DrawCube(glm::vec3(-1.28f, 1.78f, 1.93f), glm::vec3(1.17f, 1.30f, 0.04f),
        white, 0, glm::vec2(0.650f, 0.165f), glm::vec2(0.220f, 0.235f));
    // Fill the triangular wall sections between the flat walls and sloped roof.
    shader_.SetMat4("uModel", glm::mat4(1.0f));
    shader_.SetVec3("uColor", white);
    shader_.SetBool("uUseTexture", true);
    shader_.SetVec2("uUVOffset", glm::vec2(0));
    shader_.SetVec2("uUVScale", glm::vec2(0.5f));
    glActiveTexture(GL_TEXTURE0);
    textures_.ApplyTexture(0);
    glBindVertexArray(gableVAO_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    DrawCube(glm::vec3(0, 3.44f, -1.05f), glm::vec3(6.0f, 0.12f, 2.5f),
        white, 0, glm::vec2(0.5f, 0.5f), glm::vec2(0.5f, 0.5f), -21.0f);
    DrawCube(glm::vec3(0, 3.44f, 1.05f), glm::vec3(6.0f, 0.12f, 2.5f),
        white, 0, glm::vec2(0.5f, 0.5f), glm::vec2(0.5f, 0.5f), 21.0f);

    DrawCube(glm::vec3(4.5f, 0.5f, 1.2f), glm::vec3(1.0f), white, 1);
    DrawCube(glm::vec3(5.55f, 0.5f, 1.2f), glm::vec3(1.0f), white, 1);
    DrawCube(glm::vec3(5.05f, 1.5f, 1.2f), glm::vec3(1.0f), white, 1);
}

void TDE1Scene::BuildGables()
{
    const HouseVertex vertices[] = {
        { glm::vec3(-2.71f, 3.0f, -1.9f), glm::vec3(-1, 0, 0), glm::vec2(0, 0) },
        { glm::vec3(-2.71f, 3.0f,  1.9f), glm::vec3(-1, 0, 0), glm::vec2(1, 0) },
        { glm::vec3(-2.71f, 3.91f, 0.0f), glm::vec3(-1, 0, 0), glm::vec2(0.5f, 1) },
        { glm::vec3( 2.71f, 3.0f,  1.9f), glm::vec3( 1, 0, 0), glm::vec2(0, 0) },
        { glm::vec3( 2.71f, 3.0f, -1.9f), glm::vec3( 1, 0, 0), glm::vec2(1, 0) },
        { glm::vec3( 2.71f, 3.91f, 0.0f), glm::vec3( 1, 0, 0), glm::vec2(0.5f, 1) }
    };
    glGenVertexArrays(1, &gableVAO_);
    glGenBuffers(1, &gableVBO_);
    glBindVertexArray(gableVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, gableVBO_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(HouseVertex),
        reinterpret_cast<void*>(offsetof(HouseVertex, position)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(HouseVertex),
        reinterpret_cast<void*>(offsetof(HouseVertex, normal)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(HouseVertex),
        reinterpret_cast<void*>(offsetof(HouseVertex, uv)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

bool TDE1Scene::LoadHouse(const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file)
    {
        loadError_ = "Could not open Casa.txt: " + filePath;
        return false;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line))
        if (line.find_first_not_of(" \t\r\n") != std::string::npos) lines.push_back(line);

    if (lines.size() % 6 != 0)
    {
        loadError_ = "Casa.txt must contain three position/UV pairs per triangle.";
        return false;
    }

    std::vector<HouseVertex> vertices;
    vertices.reserve(lines.size() / 2);
    for (size_t i = 0; i < lines.size(); i += 2)
    {
        float position[3], uv[2];
        if (!ReadNumbers(lines[i], position, 3) || !ReadNumbers(lines[i + 1], uv, 2))
        {
            loadError_ = "Invalid position or UV in Casa.txt at data line " + std::to_string(i + 1);
            return false;
        }
        vertices.push_back({ glm::vec3(position[0], position[1], position[2]),
            glm::vec3(0.0f), glm::vec2(uv[0], uv[1]) });
    }
    for (size_t i = 0; i < vertices.size(); i += 3)
    {
        glm::vec3 a = vertices[i + 1].position - vertices[i].position;
        glm::vec3 b = vertices[i + 2].position - vertices[i].position;
        glm::vec3 normal = glm::cross(a, b);
        normal = glm::length(normal) > 0.00001f ? glm::normalize(normal) : glm::vec3(0, 1, 0);
        vertices[i].normal = vertices[i + 1].normal = vertices[i + 2].normal = normal;
    }

    glGenVertexArrays(1, &houseVAO_);
    glGenBuffers(1, &houseVBO_);
    glBindVertexArray(houseVAO_);
    glBindBuffer(GL_ARRAY_BUFFER, houseVBO_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(HouseVertex), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(HouseVertex),
        reinterpret_cast<void*>(offsetof(HouseVertex, position)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(HouseVertex),
        reinterpret_cast<void*>(offsetof(HouseVertex, normal)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(HouseVertex),
        reinterpret_cast<void*>(offsetof(HouseVertex, uv)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    houseVertexCount_ = static_cast<int>(vertices.size());
    return true;
}

void TDE1Scene::DrawExercise4()
{
    const glm::vec3 white(1.0f);
    DrawPrimitive(plane_, Model(glm::vec3(0, -0.05f, 0), glm::vec3(42, 1, 42)),
        white, 2, glm::vec2(0), glm::vec2(20));
    if (!houseVAO_) return;

    shader_.SetMat4("uModel", Model(glm::vec3(0), glm::vec3(0.36f)));
    shader_.SetVec3("uColor", white);
    shader_.SetBool("uUseTexture", true);
    shader_.SetVec2("uUVOffset", glm::vec2(0));
    shader_.SetVec2("uUVScale", glm::vec2(1));
    glActiveTexture(GL_TEXTURE0);
    textures_.ApplyTexture(3);
    glBindVertexArray(houseVAO_);
    glDrawArrays(GL_TRIANGLES, 0, houseVertexCount_);
    glBindVertexArray(0);
}

void TDE1Scene::DrawOverlay()
{
    ImGui::SetNextWindowPos(ImVec2(15, 15), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.78f);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse;
    ImGui::Begin("TDE1 - Computacao Grafica", nullptr, flags);
    ImGui::Text("Exercicio %u / 4", exercise_);
    ImGui::Separator();
    switch (exercise_)
    {
    case 1: ImGui::TextUnformatted("Boneco de neve, arvores e movimento de 45 graus"); break;
    case 2:
        ImGui::TextUnformatted("1 cubo por segundo; 5 pilhas com 10 cubos");
        ImGui::Text("Cubos empilhados: %d / 50", pileCounts_[0] + pileCounts_[1] +
            pileCounts_[2] + pileCounts_[3] + pileCounts_[4]);
        if (allFull_) ImGui::TextUnformatted("Pilhas completas! Reiniciando...");
        break;
    case 3: ImGui::TextUnformatted("Casa e caixas com as texturas fornecidas"); break;
    case 4:
        ImGui::Text("Casa.txt: %d vertices / %d triangulos", houseVertexCount_, houseVertexCount_ / 3);
        if (!loadError_.empty()) ImGui::TextWrapped("Erro: %s", loadError_.c_str());
        break;
    }
    ImGui::TextUnformatted("1-4: exercicios | WASD/QE: mover | mouse: olhar");
    ImGui::TextUnformatted("R: reiniciar | C: camera | Tab: cursor | Esc: sair");
    ImGui::End();
}

void TDE1Scene::DrawScene(float deltaTime)
{
    elapsed_ += std::max(0.0f, deltaTime);
    if (exercise_ == 2) UpdatePiles(std::max(0.0f, deltaTime));

    const glm::vec4 backgrounds[] = {
        glm::vec4(0.015f, 0.020f, 0.055f, 1),
        glm::vec4(0.08f, 0.09f, 0.13f, 1),
        glm::vec4(0.16f, 0.24f, 0.31f, 1),
        glm::vec4(0.20f, 0.28f, 0.34f, 1)
    };
    const glm::vec4 bg = backgrounds[exercise_ - 1];
    glClearColor(bg.r, bg.g, bg.b, bg.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    shader_.Use("TDE1");
    shader_.SetMat4("uProjection", glm::perspective(glm::radians(camera_.Zoom), ASPECT_RATIO, Z_NEAR, Z_FAR));
    shader_.SetMat4("uView", camera_.GetViewMatrix());
    shader_.SetInt("uTexture", 0);
    switch (exercise_)
    {
    case 1: DrawExercise1(); break;
    case 2: DrawExercise2(); break;
    case 3: DrawExercise3(); break;
    case 4: DrawExercise4(); break;
    }
    DrawOverlay();
}

void TDE1Scene::ProcessSceneInput(GLFWwindow* window, float deltaTime)
{
    InputManager& input = InputManager::GetInstance();
    if (input.IsKeyJustPressed(GLFW_KEY_R))
    {
        elapsed_ = 0.0f;
        if (exercise_ == 2) ResetPiles();
    }
    if (input.IsKeyJustPressed(GLFW_KEY_C)) SetInitialCamera();
    if (input.IsKeyJustPressed(GLFW_KEY_TAB))
    {
        cursorVisible_ = !cursorVisible_;
        input.SetCursorMode(cursorVisible_ ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    }
    if (cursorVisible_) return;

    if (input.IsKeyPressed(GLFW_KEY_W)) camera_.ProcessKeyboard(FORWARD, deltaTime);
    if (input.IsKeyPressed(GLFW_KEY_S)) camera_.ProcessKeyboard(BACKWARD, deltaTime);
    if (input.IsKeyPressed(GLFW_KEY_A)) camera_.ProcessKeyboard(LEFT, deltaTime);
    if (input.IsKeyPressed(GLFW_KEY_D)) camera_.ProcessKeyboard(RIGHT, deltaTime);
    if (input.IsKeyPressed(GLFW_KEY_Q)) camera_.ProcessKeyboard(DOWN, deltaTime);
    if (input.IsKeyPressed(GLFW_KEY_E)) camera_.ProcessKeyboard(UP, deltaTime);
    camera_.MovementSpeed = input.IsKeyPressed(GLFW_KEY_LEFT_SHIFT) ? 16.0f : 8.0f;
    const glm::vec2 delta = input.GetMouseDelta();
    if (delta.x != 0 || delta.y != 0) camera_.ProcessMouseMovement(delta.x, delta.y);
    const float scroll = input.GetScrollOffset();
    if (scroll != 0) camera_.ProcessMouseScroll(scroll);
}
