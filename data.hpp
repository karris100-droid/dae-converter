#pragma once

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float x, y;
} Vec2;

typedef struct  {
    // weights
    Vec2 texCoord;
    int color;
    Vec3 normal;
    Vec3 position;
} Vertex;

typedef struct {
    Vertex* vertices;
    short* indices;
    int indexCount;
    int vertexCount;
} Model;
