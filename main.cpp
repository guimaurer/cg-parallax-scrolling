/**
 * Trabalho Computação Gráfica - Unisinos
 * Parallax Scrolling (H + V) + Sprite Sheet Animado
 *
 * Dependências: GLAD, GLFW, stb_image  (sem GLM - usa shader para conversão)
 *
 * Referências externas:
 *   - exemplo_05.cpp  (professor): estrutura Layer com ratex/ratey, parallax por UV offset
 *   - exemplo_06.cpp  (professor): sprite sheet com offsetx/offsety no fragment shader
 *   - _sprites_fs.glsl (professor): lógica de seleção de frame via offset UV
 */

#include <iostream>
#include <string>
#include <vector>
#include <windows.h>
#include <filesystem>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;
namespace fs = std::filesystem;

fs::path exeDir;
string assetPath(const string& rel) { return (exeDir / rel).string(); }

const int SCR_W = 800;
const int SCR_H = 600;

// ─────────────────────────────────────────────────────────
//  Personagem (pivô do sistema de parallax)
// ─────────────────────────────────────────────────────────
float playerX   = SCR_W / 2.0f;
float playerY   = 195.0f;   // mundo: pés do Sully alinhados com o topo do chão
float playerSpd = 250.0f;

// Limite inferior: Sully não pode descer abaixo do chão
// Derivado de: SCR_H/2 - spriteH/2 = groundScreenY + groundHeight
//   → playerY_min = SCR_H/2 - (SCR_H/2 - spriteH/2 - groundHeight)
//   → 300 - (300 - 75 - 120) = 195
const float PLAYER_Y_MIN = 195.0f;
float spriteW    = 150.0f;
float spriteH    = 150.0f;

// ─────────────────────────────────────────────────────────
//  Teclado  (ref: GLFW Input Guide)
// ─────────────────────────────────────────────────────────
bool keys[1024] = {};

void keyCallback(GLFWwindow* win, int key, int /*scan*/, int action, int /*mods*/) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(win, true);
    if (action == GLFW_PRESS)   keys[key] = true;
    if (action == GLFW_RELEASE) keys[key] = false;
}

// ─────────────────────────────────────────────────────────
//  Vertex shader
//  - Converte pixels → NDC sem GLM
//  - Suporta parallax H + V via uUVOffset
//  - Suporta sprite sheet via uUVScale + uUVFrameOffset
// ─────────────────────────────────────────────────────────
const char* vertSrc = R"glsl(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;

uniform vec2  uPosition;
uniform vec2  uSize;
uniform vec2  uUVOffset;       // (offsetX, offsetY) — parallax H e V
uniform vec2  uUVScale;        // (1,1) backgrounds | (1/cols, 1/rows) sprite
uniform vec2  uUVFrameOffset;  // offset do frame no sprite sheet

out vec2 TexCoord;

void main() {
    vec2 pixelPos = aPos * uSize + uPosition;
    vec2 ndc;
    ndc.x = (pixelPos.x / 800.0) * 2.0 - 1.0;
    ndc.y = (pixelPos.y / 600.0) * 2.0 - 1.0;
    gl_Position = vec4(ndc, 0.0, 1.0);

    // ref: _sprites_fs.glsl (professor) — offset UV para parallax e sprite sheet
    TexCoord = aUV * uUVScale + uUVOffset + uUVFrameOffset;
}
)glsl";

// ─────────────────────────────────────────────────────────
//  Fragment shader — descarta pixels transparentes (RGBA)
// ─────────────────────────────────────────────────────────
const char* fragSrc = R"glsl(
#version 330 core
in vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D uTex;

void main() {
    vec4 color = texture(uTex, TexCoord);
    if (color.a < 0.05) discard;
    FragColor = color;
}
)glsl";

// ─────────────────────────────────────────────────────────
//  Compile & link shaders
// ─────────────────────────────────────────────────────────
unsigned int buildProgram() {
    auto compile = [](GLenum type, const char* src) {
        unsigned int s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        int ok; char log[512];
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { glGetShaderInfoLog(s, 512, nullptr, log); cerr << log; }
        return s;
    };
    unsigned int vs  = compile(GL_VERTEX_SHADER,   vertSrc);
    unsigned int fs  = compile(GL_FRAGMENT_SHADER, fragSrc);
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs); glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs); glDeleteShader(fs);
    return prog;
}

// ─────────────────────────────────────────────────────────
//  Quad VAO unitário (0,0)→(1,1)
// ─────────────────────────────────────────────────────────
unsigned int createQuadVAO() {
    float verts[] = {
        0.0f,0.0f, 0.0f,0.0f,
        1.0f,0.0f, 1.0f,0.0f,
        1.0f,1.0f, 1.0f,1.0f,
        0.0f,1.0f, 0.0f,1.0f,
    };
    unsigned int idx[] = { 0,1,2, 2,3,0 };
    unsigned int VAO,VBO,EBO;
    glGenVertexArrays(1,&VAO); glGenBuffers(1,&VBO); glGenBuffers(1,&EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(float),(void*)(2*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    return VAO;
}

// ─────────────────────────────────────────────────────────
//  Carrega textura via stb_image
//  flip=true  → backgrounds (convenção OpenGL, v=0 embaixo)
//  flip=false → sully.png   (sprite desenhado em y-down, sem flip)
//               ref: exemplo_06.cpp (professor) não usa stbi_set_flip
// ─────────────────────────────────────────────────────────
unsigned int loadTexture(const string& path, bool flip = true) {
    unsigned int id;
    glGenTextures(1, &id);
    int w, h, ch;
    stbi_set_flip_vertically_on_load(flip);
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &ch, 0);
    if (data) {
        GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        cout << "[OK] " << path << " (" << w << "x" << h << ", " << ch << "ch)\n";
    } else {
        cerr << "[ERRO] " << path << "\n";
    }
    stbi_image_free(data);
    return id;
}

// ─────────────────────────────────────────────────────────
//  Desenha quad
//    uvOffX/Y      → parallax (backgrounds) ou 0 (sprite)
//    uvScaleX/Y    → 1 backgrounds | 1/cols, 1/rows sprite
//    uvFrameX/Y    → offset do frame (sprite sheet)
// ─────────────────────────────────────────────────────────
void drawQuad(unsigned int prog, unsigned int VAO, unsigned int tex,
              float x, float y, float w, float h,
              float uvOffX  = 0.0f, float uvOffY  = 0.0f,
              float uvScaleX= 1.0f, float uvScaleY= 1.0f,
              float uvFrameX= 0.0f, float uvFrameY= 0.0f)
{
    glUseProgram(prog);
    glUniform2f(glGetUniformLocation(prog,"uPosition"),     x, y);
    glUniform2f(glGetUniformLocation(prog,"uSize"),         w, h);
    glUniform2f(glGetUniformLocation(prog,"uUVOffset"),     uvOffX, uvOffY);
    glUniform2f(glGetUniformLocation(prog,"uUVScale"),      uvScaleX, uvScaleY);
    glUniform2f(glGetUniformLocation(prog,"uUVFrameOffset"),uvFrameX, uvFrameY);
    glUniform1i(glGetUniformLocation(prog,"uTex"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// ─────────────────────────────────────────────────────────
//  Camada de parallax
//  Adaptado de exemplo_05.cpp / Layer.h (professor):
//    ratex → fator de parallax horizontal
//    ratey → fator de parallax vertical  ← colega adicionou
// ─────────────────────────────────────────────────────────
struct Layer {
    unsigned int tex;
    float ratex;   // fator parallax X  (ref: exemplo_05.cpp — l0..l4 ratex)
    float ratey;   // fator parallax Y  (ref: colega — ratey 0.0..0.2)
    float y;
    float height;
};

// ─────────────────────────────────────────────────────────
//  MAIN
// ─────────────────────────────────────────────────────────
int main() {
    char buf[MAX_PATH];
    GetModuleFileNameA(NULL, buf, MAX_PATH);
    exeDir = fs::path(buf).parent_path();
    cout << "Executando em: " << exeDir << "\n";

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_W, SCR_H, "Parallax - CG Unisinos", nullptr, nullptr);
    if (!window) { cerr << "Falha ao criar janela\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyCallback);   // ref: GLFW Input Guide

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        cerr << "Falha ao iniciar GLAD\n"; return -1;
    }
    glViewport(0, 0, SCR_W, SCR_H);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    unsigned int prog    = buildProgram();
    unsigned int quadVAO = createQuadVAO();

    // ── Camadas do fundo ──────────────────────────────────
    //  ratex: quanto a camada se desloca em X por unidade de movimento do Sully
    //  ratey: quanto a camada se desloca em Y (ref: colega — valores 0.0..0.2)
    //  Camadas mais distantes têm rates menores (parallax lento)
    //  ref: exemplo_05.cpp — l0..l4 com ratex/ratey
    string bg = assetPath("game_background_4/layers/");

    vector<Layer> layers = {
        //                          ratex   ratey
        { loadTexture(bg+"sky.png"),      0.05f, 0.00f, 0.0f, (float)SCR_H },
        { loadTexture(bg+"clouds_1.png"), 0.10f, 0.02f, 0.0f, (float)SCR_H },
        { loadTexture(bg+"clouds_2.png"), 0.18f, 0.04f, 0.0f, (float)SCR_H },
        { loadTexture(bg+"rocks.png"),    0.35f, 0.10f, 0.0f, (float)SCR_H },
        { loadTexture(bg+"ground.png"),   0.70f, 0.15f, 0.0f, (float)SCR_H },
    };

    // ── Chão (wall.png) — posição Y na tela muda com o Sully (parallax por posição)
    unsigned int wallTex  = loadTexture(assetPath("wall.png"));
    const float  wallRateY = 0.3f;   // 30% do deslocamento vertical do Sully

    // ── Sprite sheet do Sully ─────────────────────────────
    //  256x256 px, RGBA, grade 4x4 = 16 frames de 64x64 cada
    //  Carregado SEM flip (sprite desenhado em sistema y-down)
    //  ref: exemplo_06.cpp — sully.png sem stbi_set_flip
    unsigned int playerTex = loadTexture(assetPath("sully.png"), /*flip=*/false);

    const int   spriteNumCols    = 4;
    const int   spriteNumRows    = 4;
    const int   spriteFramesPerRow = 4;  // cicla 4 frames dentro da linha da direção atual
    const float animFPS          = 8.0f;
    float animTimer  = 0.0f;
    int   currentFrame = 0;  // 0-3 dentro da linha
    int   animRow      = 0;  // linha do sprite: 0=direita 1=esquerda 2=cima 3=baixo

    float lastTime = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt  = now - lastTime;
        lastTime  = now;

        glfwPollEvents();

        // ── Movimento do Sully (move a câmera/mundo) ──────
        bool moving = keys[GLFW_KEY_RIGHT]||keys[GLFW_KEY_D]||
                      keys[GLFW_KEY_LEFT] ||keys[GLFW_KEY_A]||
                      keys[GLFW_KEY_UP]   ||keys[GLFW_KEY_W]||
                      keys[GLFW_KEY_DOWN] ||keys[GLFW_KEY_S];

        if (keys[GLFW_KEY_RIGHT]||keys[GLFW_KEY_D]) playerX += playerSpd * dt;
        if (keys[GLFW_KEY_LEFT] ||keys[GLFW_KEY_A]) playerX -= playerSpd * dt;
        if (keys[GLFW_KEY_UP]   ||keys[GLFW_KEY_W]) playerY += playerSpd * dt;
        if (keys[GLFW_KEY_DOWN] ||keys[GLFW_KEY_S]) playerY -= playerSpd * dt;
        playerY = max(playerY, PLAYER_Y_MIN);  // não passa pelo chão

        // ── Linha do sprite = direção pressionada ─────────
        if      (keys[GLFW_KEY_RIGHT]||keys[GLFW_KEY_D]) animRow = 1;
        else if (keys[GLFW_KEY_LEFT] ||keys[GLFW_KEY_A]) animRow = 2;
        else if (keys[GLFW_KEY_UP]   ||keys[GLFW_KEY_W]) animRow = 0;
        else if (keys[GLFW_KEY_DOWN] ||keys[GLFW_KEY_S]) animRow = 3;

        // ── Animação: avança frame só quando em movimento ──
        if (moving) {
            animTimer += dt;
            if (animTimer >= 1.0f / animFPS) {
                currentFrame = (currentFrame + 1) % spriteFramesPerRow;
                animTimer = 0.0f;
            }
        } else {
            currentFrame = 0;
            animTimer    = 0.0f;
        }

        // ── UV do frame: linha = direção, coluna = frame ──
        float uvSX = 1.0f / spriteNumCols;
        float uvSY = 1.0f / spriteNumRows;
        float uvFX = (float)currentFrame * uvSX;
        float uvFY = (float)animRow      * uvSY;

        // ── Offsets de câmera (pivô = Sully, sempre no centro da tela) ───
        //  worldOffset:  deslocamento horizontal do mundo
        //  worldOffsetY: deslocamento vertical do mundo
        //  ref: exemplo_05.cpp — layers[i]->offsetx += ratex * PARALLAX_RATE
        float worldOffset  = playerX - SCR_W / 2.0f;
        float worldOffsetY = playerY - SCR_H / 2.0f;

        // ── Render ─────────────────────────────────────────
        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Desenha camadas com parallax horizontal + vertical
        for (auto& layer : layers) {
            float uvOffX =  (worldOffset  * layer.ratex) / (float)SCR_W;
            // Sinal negativo no Y: Sully sobe → fundo desce (offset UV menor)
            float uvOffY = -(worldOffsetY * layer.ratey) / (float)SCR_H;
            drawQuad(prog, quadVAO, layer.tex,
                     0.0f, layer.y, (float)SCR_W, layer.height,
                     uvOffX, uvOffY);
        }

        // Chão — posição fixa no mundo, posição na tela depende da câmera
        // Repetido 3x para baixo para preencher o espaço abaixo da faixa principal
        const float groundWorldY  = 0.0f;
        const float wallH         = 120.0f;
        float       groundScreenY = groundWorldY - worldOffsetY;
        float       wallUVX       = worldOffset / (float)SCR_W;
        for (int i = 0; i < 3; i++) {
            drawQuad(prog, quadVAO, wallTex,
                     0.0f, groundScreenY - (float)i * wallH,
                     (float)SCR_W, wallH, wallUVX, 0.0f);
        }

        // Sully — sempre no centro da tela; o mundo se move ao redor dele
        float px = SCR_W / 2.0f - spriteW / 2.0f;
        float py = SCR_H / 2.0f - spriteH / 2.0f;
        drawQuad(prog, quadVAO, playerTex,
                 px, py, spriteW, spriteH,
                 0.0f, 0.0f,
                 uvSX, uvSY, uvFX, uvFY);

        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}
