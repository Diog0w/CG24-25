#include <vector>
#ifndef CONE_H
#define CONE_H 
#include "Figure.h"

class Cone: public Figure{
    private:
        float radius;
        float height;
        int slices;
        int stacks;
        //std::vector<float> vertices;
        //std::vector<unsigned int> indices;
    public:
        Cone();
        Cone(float,float);
        void generateCone(float,float,int,int);
        void generateTexCoords();
        float getRadius();
        float getHeight();
        std::vector<float>& getVertices();
        std::vector<unsigned int>& getIndices();
        void save(const char *);
        void load(const char *);
};

#endif