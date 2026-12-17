// Stand-in for raylib.h. FOR TESTS ONLY: lets Scene.cpp compile without raylib.
#ifndef TESTS_STUB_RAYLIB_H
#define TESTS_STUB_RAYLIB_H

struct Color {
    unsigned char r, g, b, a;
};

// Same value as in raylib 5.5.
inline constexpr Color GRAY{130, 130, 130, 255};

void DrawPixel(int posX, int posY, Color color);

#endif
