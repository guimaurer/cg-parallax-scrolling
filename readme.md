# Trabalho de Computação Gráfica - Efeito Parallax com Sprites

Projeto implementa um jogo simples com movimentação de personagem animado e cenário com efeito parallax horizontal e vertical, desenvolvido para a disciplina de Computação Gráfica - Unisinos.

## Descrição do Trabalho

O objetivo do projeto é revisar conceitos de mapeamento de texturas e transformações em objetos. O jogo atende aos seguintes requisitos:

1. **Movimentação do Personagem**:
   - O personagem (Sully) é o pivô do sistema: ele permanece centralizado na tela e o mundo se move ao redor dele.
   - Movimentação pelas setas do teclado ou WASD:
     - Esquerda / Direita para movimentação horizontal.
     - Cima / Baixo para movimentação vertical.

2. **Animação por Sprite Sheet**:
   - `sully.png` é uma grade 4×4 com 16 frames de 64×64 px.
   - A linha do sprite muda conforme a direção pressionada.
   - A animação só avança enquanto o personagem está em movimento; parado, volta ao frame 0.

3. **Cenário com Efeito Parallax**:
   - O fundo é composto por 5 camadas (céu, nuvens 1, nuvens 2, rochas, chão).
   - Parallax horizontal e vertical: cada camada tem seu próprio `ratex` e `ratey`.
   - Camadas mais distantes deslocam-se mais lentamente.

4. **Chão (wall.png)**:
   - Textura repetida 3× verticalmente para preencher a parte inferior da tela.
   - Acompanha o deslocamento horizontal com parallax.

5. **Projeção Ortográfica**:
   - Conversão pixel → NDC feita no vertex shader, sem biblioteca GLM.
   - Janela do mundo: 800 × 600 unidades.

6. **Tratamento de Eventos**:
   - Teclado via callback GLFW (`glfwSetKeyCallback`).
   - `ESC` fecha a janela.

## Tecnologias Utilizadas

- **Linguagem**: C++17
- **Bibliotecas**:
  - [GLFW 3.4](https://www.glfw.org/) - Gerenciamento de janela e entrada de teclado.
  - [GLAD](https://glad.dav1d.de/) - Carregamento de funções OpenGL 3.3 Core.
  - [stb_image](https://github.com/nothings/stb) - Carregamento de texturas PNG/JPG.
  - **OpenGL 3.3 Core Profile** - Renderização gráfica.

## Estrutura do Projeto

```
modulo-4-vivencial/
├── main.cpp                    # Código-fonte principal
├── glad.c                      # Loader OpenGL (GLAD)
├── stb_image.h                 # Biblioteca de carregamento de imagens
├── parallax.exe                # Executável compilado
├── sully.png                   # Sprite sheet do personagem (4×4 frames)
├── wall.png                    # Textura do chão
├── game_background_4/
│   └── layers/                 # Camadas do fundo (sky, clouds_1, clouds_2, rocks, ground)
├── deps/
│   ├── include/                # Headers (GLFW, GLAD, KHR)
│   └── lib/                    # libglfw3.a (MinGW64 static)
└── .vscode/
    └── tasks.json              # Task de build para o VSCode
```

## Como Executar

### Pré-requisitos

- **Windows** com MinGW-W64 (g++ 15.x ou superior)
- OpenGL 3.3 compatível com a GPU

### Compilar manualmente

Abra o terminal na raiz do projeto e execute:

```bash
g++ -std=c++17 -O2 -Ideps/include main.cpp glad.c -Ldeps/lib -lglfw3 -lopengl32 -lgdi32 -luser32 -o parallax.exe
```

### Compilar pelo VSCode

Use `Ctrl+Shift+B` para executar a task de build configurada em `.vscode/tasks.json`.

### Executar

```bash
./parallax.exe
```

O executável precisa estar na mesma pasta que as texturas (`sully.png`, `wall.png`, `game_background_4/`).

## Controles

| Tecla | Ação |
|-------|------|
| `↑` / `W` | Mover para cima |
| `↓` / `S` | Mover para baixo |
| `←` / `A` | Mover para esquerda |
| `→` / `D` | Mover para direita |
| `ESC` | Fechar |

## Referências

- `exemplo_05.cpp`  - Estrutura de camadas com `ratex`/`ratey` e parallax por offset UV
- `exemplo_06.cpp`  - Sprite sheet com offset UV no fragment shader
- `_sprites_fs.glsl`  - Lógica de seleção de frame via offset UV
