#ifndef PARSER_H
#define PARSER_H

#include <vector>
#include <string>
#include "../include/Figure.h"

#include "BezierPatch.h"


typedef struct Light{
    std::string type;
    std::vector<GLfloat> pos; 
    std::vector<GLfloat>  dir;
    float cutoff;
} Light;

struct Transformation {
    char type;
    float x = 0,y = 0,z = 0,angle = 0;

    float time = 0;
    bool align = false;
    std::vector<Point> points;

    // verificar se existe animação
    bool isAnimated() const {
        return time > 0;
    }
};
struct Transform {
    std::vector<Transformation> transformations;
};

struct Group {
    Transform* transform = nullptr;
    std::vector<Figure*>* models = nullptr;
    std::vector<Group*>* children = nullptr;
};

struct Position {
    float x, y, z;
};

struct LookAt {
    float x, y, z;
};

struct Up {
    float x, y, z;
};

struct Projection {
    float fov, near, far;
};

struct Camera {
    Position* position = nullptr;
    LookAt* lookAt = nullptr;
    Up* up = nullptr;
    Projection* projection = nullptr;
};

struct Window {
    int width, height;
};

struct World {
    Window* window = nullptr;
    Camera* camera = nullptr;
    Group* root_group = nullptr;
    std::vector<Light*>* lights = nullptr;
};

World* parseFile(const char* filename);

std::string getFigureType(const char* filename);


void debugWorld(const World* );

void debugGroup(const Group*, int);

#endif // PARSER_H