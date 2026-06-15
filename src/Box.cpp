#include "../include/Box.h"
#include <fstream>
#include <iostream>

Box::Box(){
    length = 0;
    division = 0;
    this->type = "box";
}

Box::Box(int lenght,int division){
    this->length = lenght;
    this->division = division;
    this->type = "box";
    generateBox(this->length,this->division);
}

int Box::getDivisions(){
    return this->division;
}


int Box::getLength(){
    return this->length;
}

void Box::generateBox(int length, int divisions) {
    vertices.clear();
    indices.clear();
    normals.clear();  // Clear normals vector

    // Unit is the edge length of a division
    float unit = (float)length / divisions;
    float halfLen = length/2.0f;
    int pointsOnEdge = divisions + 1;
    int pointsOnFace = pointsOnEdge * pointsOnEdge;

    // Generate vertices and normals for all faces
    // Front face (Z = halfLen) - Normal = (0, 0, 1)
    for(float x = -halfLen; x <= (halfLen + 0.0001f); x += unit) {
        for(float y = -halfLen; y <= (halfLen + 0.0001f); y += unit) {
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(halfLen);
            
            normals.push_back(0.0f);
            normals.push_back(0.0f);
            normals.push_back(1.0f);
        }
    }
    
    // Back face (Z = -halfLen) - Normal = (0, 0, -1)
    for(float x = -halfLen; x <= (halfLen + 0.0001f); x += unit) {
        for(float y = -halfLen; y <= (halfLen + 0.0001f); y += unit) {
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(-halfLen);
            
            normals.push_back(0.0f);
            normals.push_back(0.0f);
            normals.push_back(-1.0f);
        }
    }

    // Left face (X = -halfLen) - Normal = (-1, 0, 0)
    for(float z = -halfLen; z <= (halfLen + 0.0001f); z += unit) {
        for(float y = -halfLen; y <= (halfLen + 0.0001f); y += unit) {
            vertices.push_back(-halfLen);
            vertices.push_back(y);
            vertices.push_back(z);
            
            normals.push_back(-1.0f);
            normals.push_back(0.0f);
            normals.push_back(0.0f);
        }
    }
    
    // Right face (X = halfLen) - Normal = (1, 0, 0)
    for(float z = -halfLen; z <= (halfLen + 0.0001f); z += unit) {
        for(float y = -halfLen; y <= (halfLen + 0.0001f); y += unit) {
            vertices.push_back(halfLen);
            vertices.push_back(y);
            vertices.push_back(z);
            
            normals.push_back(1.0f);
            normals.push_back(0.0f);
            normals.push_back(0.0f);
        }
    }

    // Top face (Y = halfLen) - Normal = (0, 1, 0)
    for(float x = -halfLen; x <= (halfLen + 0.0001f); x += unit) {
        for(float z = -halfLen; z <= (halfLen + 0.0001f); z += unit) {
            vertices.push_back(x);
            vertices.push_back(halfLen);
            vertices.push_back(z);
            
            normals.push_back(0.0f);
            normals.push_back(1.0f);
            normals.push_back(0.0f);
        }
    }
    
    // Bottom face (Y = -halfLen) - Normal = (0, -1, 0)
    for(float x = -halfLen; x <= (halfLen + 0.0001f); x += unit) {
        for(float z = -halfLen; z <= (halfLen + 0.0001f); z += unit) {
            vertices.push_back(x);
            vertices.push_back(-halfLen);
            vertices.push_back(z);
            
            normals.push_back(0.0f);
            normals.push_back(-1.0f);
            normals.push_back(0.0f);
        }
    }

    // Generate indices for each face
    for(int face = 0; face < 6; face++) {
        int faceOffset = face * pointsOnFace;
        
        for(int i = 0; i < divisions; i++) {
            for(int j = 0; j < divisions; j++) {
                int currentVertex = faceOffset + (i * pointsOnEdge + j);
                
                // Opposing faces are drawn in opposing directions
                switch(face) {
                    case 1: // Back face - CW
                    case 3: // Right face - CW
                    case 4: // Bottom face - CW
                    // First triangle
                    indices.push_back(currentVertex);
                    indices.push_back(currentVertex + pointsOnEdge);
                    indices.push_back(currentVertex + pointsOnEdge + 1);
                    
                    // Second triangle
                    indices.push_back(currentVertex);
                    indices.push_back(currentVertex + pointsOnEdge + 1);
                    indices.push_back(currentVertex + 1);
                    break;
                    
                    case 0: // Front face - CCW
                    case 2: // Left face - CCW
                    case 5: // Top face - CCW
                    // First triangle
                        indices.push_back(currentVertex);
                        indices.push_back(currentVertex + pointsOnEdge + 1);
                        indices.push_back(currentVertex + pointsOnEdge);
                        
                        // Second triangle
                        indices.push_back(currentVertex);
                        indices.push_back(currentVertex + 1);
                        indices.push_back(currentVertex + pointsOnEdge + 1);
                        break;
                }
            }
        }
    }
}


void Box::generateTexCoords() {
    if (this->filename.empty()) return;

    this->texCoord.clear();
    int pointsOnEdge = division + 1;

    // Generate texture coordinates for all 6 faces
    for (int face = 0; face < 6; face++) {
        for (int i = 0; i < pointsOnEdge; i++) {
            for (int j = 0; j < pointsOnEdge; j++) {
                float u = (float)j / division;
                float v = (float)i / division;
                
                // For some faces, we might want to flip the coordinates
                // to maintain consistent texture orientation
                if (face == 1 || face == 3 || face == 5) { // Back, Right, Bottom faces
                    u = 1.0f - u;
                }
                
                this->texCoord.push_back(u);
                this->texCoord.push_back(v);
            }
        }
    }
}

void Box::save(const char * filename){
    std::ofstream file(filename);
    if(file.is_open()){
        saveType(file);

        file << length << '\n';
        file << division << '\n';

        saveVectors(file);
        
        file.close();
    } else {
        std::cerr << "Erro no ficheiro";
    }
}


void Box::load(const char * filename){
    std::ifstream file(filename);
    if(file.is_open()){

        vertices.clear();
        indices.clear();
        
        loadType(file);
        
        file >> length;
        file >> division;

        loadVectors(file);

        file.close();
    } else {
        std::cerr << "Unable to open file";
    }
}