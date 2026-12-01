#pragma once

#include "Engine/CSceneBase.h"
#include "Engine/CCamera.h"
#include "Engine/CPrimitives.h"
#include "Engine/CShader.h"
#include "Engine/CTextures.h"

#include <array>
#include <random>
#include <string>
#include <vector>

// One reusable scene for the four independent exercises in the TDE1 handout.
class TDE1Scene final : public CSceneBase
{
public:
    explicit TDE1Scene(unsigned int exercise);
    ~TDE1Scene() override;

    void DrawScene(float deltaTime) override;
    void ProcessSceneInput(GLFWwindow* window, float deltaTime) override;

private:
    struct HouseVertex
    {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
    };

    struct FallingCube
    {
        bool active = false;
        int pile = 0;
        int level = 0;
        float y = 0.0f;
        glm::vec3 color = glm::vec3(1.0f);
    };

    unsigned int exercise_;
    CCamera camera_;
    CShader shader_;
    CTextures textures_;
    CPrimitives cube_;
    CPrimitives sphere_;
    CPrimitives cylinder_;
    CPrimitives cone_;
    CPrimitives plane_;

    std::array<std::array<glm::vec3, 10>, 5> pileColors_{};
    std::array<int, 5> pileCounts_{};
    FallingCube falling_;
    std::mt19937 random_;
    float elapsed_ = 0.0f;
    float spawnClock_ = 0.0f;
    float restartClock_ = 0.0f;
    bool allFull_ = false;
    bool cursorVisible_ = false;

    unsigned int houseVAO_ = 0;
    unsigned int houseVBO_ = 0;
    int houseVertexCount_ = 0;
    unsigned int gableVAO_ = 0;
    unsigned int gableVBO_ = 0;
    std::string resourceRoot_;
    std::string loadError_;

    void DrawPrimitive(CPrimitives& primitive, const glm::mat4& model,
        const glm::vec3& color, int texture = -1,
        const glm::vec2& uvOffset = glm::vec2(0.0f),
        const glm::vec2& uvScale = glm::vec2(1.0f));
    void DrawCube(const glm::vec3& position, const glm::vec3& scale,
        const glm::vec3& color, int texture = -1,
        const glm::vec2& uvOffset = glm::vec2(0.0f),
        const glm::vec2& uvScale = glm::vec2(1.0f), float rotationX = 0.0f);
    void DrawSphere(const glm::vec3& position, const glm::vec3& scale, const glm::vec3& color);
    void DrawTree(const glm::vec3& position, const glm::vec3& scale);
    void DrawSnowman(const glm::vec3& position);
    void DrawExercise1();
    void DrawExercise2();
    void DrawExercise3();
    void DrawExercise4();
    void DrawOverlay();

    void ResetPiles();
    void UpdatePiles(float deltaTime);
    void SpawnCube();
    bool LoadHouse(const std::string& filePath);
    void BuildGables();
    void SetInitialCamera();
};
