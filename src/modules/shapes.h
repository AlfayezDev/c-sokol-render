#pragma once
#include "handmade_math.h"
static const float CubeVertices[] = {
        // pos                  normals
        -1.0f, -1.0f, -1.0f,    0.0f, 0.0f, -1.0f,  //CUBE BACK FACE
         1.0f, -1.0f, -1.0f,    0.0f, 0.0f, -1.0f,
         1.0f,  1.0f, -1.0f,    0.0f, 0.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,    0.0f, 0.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,    0.0f, 0.0f, 1.0f,   //CUBE FRONT FACE
         1.0f, -1.0f,  1.0f,    0.0f, 0.0f, 1.0f,
         1.0f,  1.0f,  1.0f,    0.0f, 0.0f, 1.0f,
        -1.0f,  1.0f,  1.0f,    0.0f, 0.0f, 1.0f,

        -1.0f, -1.0f, -1.0f,    -1.0f, 0.0f, 0.0f,  //CUBE LEFT FACE
        -1.0f,  1.0f, -1.0f,    -1.0f, 0.0f, 0.0f,
        -1.0f,  1.0f,  1.0f,    -1.0f, 0.0f, 0.0f,
        -1.0f, -1.0f,  1.0f,    -1.0f, 0.0f, 0.0f,

         1.0f, -1.0f, -1.0f,    1.0f, 0.0f, 0.0f,   //CUBE RIGHT FACE
         1.0f,  1.0f, -1.0f,    1.0f, 0.0f, 0.0f,
         1.0f,  1.0f,  1.0f,    1.0f, 0.0f, 0.0f,
         1.0f, -1.0f,  1.0f,    1.0f, 0.0f, 0.0f,

        -1.0f, -1.0f, -1.0f,    0.0f, -1.0f, 0.0f,  //CUBE BOTTOM FACE
        -1.0f, -1.0f,  1.0f,    0.0f, -1.0f, 0.0f,
         1.0f, -1.0f,  1.0f,    0.0f, -1.0f, 0.0f,
         1.0f, -1.0f, -1.0f,    0.0f, -1.0f, 0.0f,

        -1.0f,  1.0f, -1.0f,    0.0f, 1.0f, 0.0f,   //CUBE TOP FACE
        -1.0f,  1.0f,  1.0f,    0.0f, 1.0f, 0.0f,
         1.0f,  1.0f,  1.0f,    0.0f, 1.0f, 0.0f,
         1.0f,  1.0f, -1.0f,    0.0f, 1.0f, 0.0f,
};
static const   uint16_t CubeIndices[] = {
        0, 1, 2,  0, 2, 3,
        6, 5, 4,  7, 6, 4,
        8, 9, 10,  8, 10, 11,
        14, 13, 12,  15, 14, 12,
        16, 17, 18,  16, 18, 19,
        22, 21, 20,  23, 22, 20
};

static const float PyramidVertices[] = {
    // base
    -1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f,
     1.0f, -1.0f, -1.0f,  0.0f, -1.0f,  0.0f,
     1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f,
    -1.0f, -1.0f,  1.0f,  0.0f, -1.0f,  0.0f,
    // front face
    -1.0f, -1.0f,  1.0f,  0.0f,  0.8944f,  0.4472f,
     1.0f, -1.0f,  1.0f,  0.0f,  0.8944f,  0.4472f,
     0.0f,  1.0f,  0.0f,  0.0f,  0.8944f,  0.4472f,
    // right face
     1.0f, -1.0f,  1.0f,  0.4472f,  0.8944f,  0.0f,
     1.0f, -1.0f, -1.0f,  0.4472f,  0.8944f,  0.0f,
     0.0f,  1.0f,  0.0f,  0.4472f,  0.8944f,  0.0f,
    // back face
     1.0f, -1.0f, -1.0f,  0.0f,  0.8944f, -0.4472f,
    -1.0f, -1.0f, -1.0f,  0.0f,  0.8944f, -0.4472f,
     0.0f,  1.0f,  0.0f,  0.0f,  0.8944f, -0.4472f,
    // left face
    -1.0f, -1.0f, -1.0f, -0.4472f,  0.8944f,  0.0f,
    -1.0f, -1.0f,  1.0f, -0.4472f,  0.8944f,  0.0f,
     0.0f,  1.0f,  0.0f, -0.4472f,  0.8944f,  0.0f
};

static const uint16_t PyramidIndices[] = {
    // base
    0, 1, 2,
    2, 3, 0,
    // front face
    4, 5, 6,
    // right face
    7, 8, 9,
    // back face
    10, 11, 12,
    // left face
    13, 14, 15
};
static const float SkyboxVertices[] = {
    // positions
    -1.0f,  1.0f, 0.0f,
    -1.0f, -1.0f, 0.0f,
     1.0f, -1.0f, 0.0f,
     1.0f,  1.0f, 0.0f};

static const uint16_t SkyboxIndices[] = {
    0, 1, 2,
    0, 2, 3
};
