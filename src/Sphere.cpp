#include "../include/Sphere.h"
#include <cmath>
#include <iostream>
#include <fstream>

Sphere::Sphere(){
    this->radius = 0;
    this->type = "sphere";
    Figure();
}

Sphere::Sphere(int radius){
    this->radius = radius;
    this->type = "sphere";
    Figure();
}

void Sphere::generateSphere(int radius, int slices, int stacks) {
    // Clear existing data
    this->vertices.clear();
    this->indices.clear();
    this->normals.clear();
    this->texCoord.clear();

    this->slices = slices;
    this->stacks = stacks;

    float stackArch = M_PI / stacks;

    // Generate vertices with duplicated seam vertices
    for(int i = 0; i <= stacks; i++) {
        float alpha = M_PI_2 - (i * stackArch);
        float y = radius * sin(alpha);
        float stackRadius = sqrt(pow(radius, 2) - pow(y, 2));

        // Generate an extra vertex for the seam (j = slices)
        for(int j = 0; j <= slices; j++) {
            float theta = (2.0f * M_PI * j) / slices;

            // Vertex position
            float x = stackRadius * cos(theta);
            float z = stackRadius * sin(theta);
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);

            // Normal (already normalized)
            float nx = cos(alpha) * cos(theta);
            float ny = sin(alpha);
            float nz = cos(alpha) * sin(theta);
            normals.push_back(nx);
            normals.push_back(ny);
            normals.push_back(nz);

            // // Texture coordinates
            // // For the seam vertex (j = slices), we use u=1.0 instead of u=0.0
            // float u = (j == slices) ? 1.0f : (float)j / slices;
            // float v = (float)i / stacks;
            // texCoord.push_back(u);
            // texCoord.push_back(v);
        }
    }

    // Generate indices with proper seam handling
    for(int i = 0; i < stacks; i++) {
        int stackStart = i * (slices + 1);
        int nextStackStart = (i + 1) * (slices + 1);

        for(int j = 0; j < slices; j++) {
            int current = stackStart + j;
            int next = stackStart + j + 1;  // This is safe because we have slices+1 vertices per stack
            int nextStackCurrent = nextStackStart + j;
            int nextStackNext = nextStackStart + j + 1;

            // Top cap
            if(i == 0) {
                indices.push_back(current);
                indices.push_back(next);
                indices.push_back(nextStackCurrent);
            }
            // Bottom cap
            else if(i == stacks - 1) {
                indices.push_back(current);
                indices.push_back(nextStackCurrent);
                indices.push_back(next);
            }

            // Body faces - we don't want to generate these for the last stack
            if(i < stacks - 1) {
                // First triangle
                indices.push_back(current);
                indices.push_back(nextStackCurrent);
                indices.push_back(next);
                
                // Second triangle
                indices.push_back(next);
                indices.push_back(nextStackCurrent);
                indices.push_back(nextStackNext);
            }
        }
    }
}


void Sphere::generateTexCoords(int slices, int stacks) {
    if(this->filename.empty()) return;
    
    texCoord.clear();
    
    for(int i = 0; i <= stacks; i++) {
        
        for(int j = 0; j <= slices; j++) {
            // Texture coordinates
            // For the seam vertex (j = slices), we use u=0.0 instead of u=1.0 to fix horizontal inversion
            float u = (j == slices) ? 0.0f : 1.0f - (float)j / slices;  // Invert u-coordinate to fix horizontal mirroring
            float v = (float)i / stacks;  // Normal v-coordinate
            texCoord.push_back(u);
            texCoord.push_back(v);

            std::cout << "u : " << u << " | v : " << v <<  std::endl;
            
        }
    }
    
    std::cout << "Generated " << texCoord.size()/2 << " texture coordinates for sphere" << std::endl;
}



float Sphere::getStacks(){
    return stacks;
}

float Sphere::getSlices(){
    return slices;
}

float Sphere::getRadius(){
    return this->radius;
}

std::vector<float>& Sphere::getVertices(){
    return this->vertices;
}

std::vector<unsigned int>& Sphere::getIndices(){
    return this->indices;
}

void Sphere::save(const char * filename){
    std::ofstream file(filename);
    if(file.is_open()){

        
        saveType(file);
        
        file << radius << '\n';
        
        saveVectors(file);
        
        file << slices << '\n';

        file << stacks << '\n';
       
        file.close();
        
    } else {
        std::cerr << "Erro no ficheiro";
    }

}

void Sphere::load(const char * filename){
    std::ifstream file(filename);
    if(file.is_open()){
        
        
        vertices.clear();
        indices.clear();
        
        loadType(file);
        
        file >> radius;
        
        loadVectors(file);
        
        file >> this->slices;
        file >> this->stacks;
        
        file.close();
    } else {
        std::cerr << "Erro no ficheiro";
    }
}