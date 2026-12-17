# Imagin3D

Ray caster em C++23 com [raylib](https://www.raylib.com/) 5.5, feito para a cadeira de Computação Gráfica. Os requisitos do trabalho e o que falta estão em [checklist.md](checklist.md).

## Compilar

Precisa de CMake 3.28 ou mais novo, de um compilador com C++23 (testado com g++ 13) e, no Linux, dos pacotes de desenvolvimento de X11 e OpenGL que o raylib usa. No Ubuntu 24.04:

```sh
sudo apt install cmake g++ libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Na primeira configuração, o CMake baixa o raylib do GitHub (precisa de rede).

## Rodar

As texturas são lidas de `../assets`, então o programa roda de dentro de `build/`:

```sh
cd build && ./imagin3d
```

Abre uma janela de 500 × 500 pixels com a cena. No WSL, a janela precisa do WSLg (Windows 11).
