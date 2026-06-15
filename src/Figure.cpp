#include "../include/Figure.h"
#include <fstream>
#include <iostream>
#include <IL/il.h>


Figure::Figure(){
    this->texture = 0;
}

void Figure::setupBuffers() {
    if (vertices.empty() || indices.empty()) {
        std::cerr << "ERROR: cannot setup buffers for empty figure." << std::endl;
        return;
    }

    indexCount = indices.size();

    // Generate buffers
    glGenBuffers(1, &vertexB);
    glGenBuffers(1, &normalsB);
    glGenBuffers(1, &indexB);
    // glGenBuffers(1, &texture);


    // Sending data to each buffer
    // Vertex Buffer
    glBindBuffer(GL_ARRAY_BUFFER, vertexB);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Normals vector
    glBindBuffer(GL_ARRAY_BUFFER, this->normalsB);
    glBufferData(GL_ARRAY_BUFFER, this->normals.size() * sizeof(float),this->normals.data(), GL_STATIC_DRAW);

    // Index Buffer
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexB);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Generate and set up texture coordinate buffer if we have a texture
    if (this->filename != "" && !this->texCoord.empty()) {
        glGenBuffers(1, &texture);
        glBindBuffer(GL_ARRAY_BUFFER, texture);
        glBufferData(GL_ARRAY_BUFFER, this->texCoord.size() * sizeof(float), 
                     this->texCoord.data(), GL_STATIC_DRAW);
    }
        

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    std::cout << "Buffers created for figure type: " << type << " VBO ID: " << vertexB << ", IBO ID: " << indexB << ", index count: " << indexCount << std::endl;
}

Figure::~Figure() {
    if (vertexB != 0) {
        glDeleteBuffers(1, &vertexB);
        vertexB = 0;
    }
    if (indexB != 0) {
        glDeleteBuffers(1, &indexB);
        indexB = 0;
    }
    if (this->texture != 0) {
        glDeleteBuffers(1, &this->texture);
        this->texture = 0;
    }
}

void Figure::loadType(std::ifstream& file){
    type = "";
    file >> type;
}


void Figure::loadVectors(std::ifstream& file){

    // Read vector sizes
    size_t vertSize, indiSize,normalsSize;
    // size_t texSize;

    file >> vertSize;
    file >> indiSize;
    file >> normalsSize;
    // file >> texSize;

    // Read vertices
    float vertValue;
    for(size_t i = 0; i < vertSize; i++){
        file >> vertValue;
        this->vertices.push_back(vertValue);
    }

    // Read indices
    unsigned int indiValue;
    for(size_t i = 0;i < indiSize;i++){
        file >> indiValue;
        this->indices.push_back(indiValue);
    }

    // Read normals
    float normalValue;
    for(size_t i = 0;i < normalsSize;i++){
        file >> normalValue;
        this->normals.push_back(normalValue);
    }

    // // Read texture coord
    // float texValue;
    // for(size_t i = 0;i < texSize;i++){
    //     file >> texValue;
    //     this->texCoord.push_back(texValue);
    // }

}

void Figure::saveType(std::ofstream& file){
    file << type << '\n';
}


void Figure::saveVectors(std::ofstream& file){

    // Write number of vertices and indices first
    file << this->vertices.size() << '\n';
    file << this->indices.size() << '\n';
    file << this->normals.size() << '\n';
    // file << this->texCoord.size() << '\n';

    // Write vertices with full precision
    for(float f : this->vertices){
        file << f << " ";
    }
    // Separation of the vectors
    file << '\n';
    
    // Write indices
    for(unsigned int n : this->indices){
        file << n << " ";
    }

    // Separation of vectors
    file << '\n';

    for(float n : this->normals){
        file << n << " ";
    }
    
    // // Separation of vectors
    // file << '\n';

    // for(float n : this->texCoord){
    //     file << n << " ";
    // }
    
}

void Figure::load(const char *filename){
    std::ifstream file(filename);
    if(file.is_open()){
        std::string line;
        // Read the type line
        if (std::getline(file, line)) {
            this->type = line;
        } else {
            std::cerr << "ERROR: failed to read type line from " << filename << std::endl;
            file.close();
            return;
        }
        loadVectors(file);
        file.close();
    } else {
        std::cerr << "ERROR: opening file for reading " << filename << std::endl;
    }
}


void Figure::loadTexture(const char * filename) {
    unsigned int t, tw, th;
    unsigned char *texData;

    ilInit();
    ilEnable(IL_ORIGIN_SET);
    ilOriginFunc(IL_ORIGIN_UPPER_LEFT);
    ilGenImages(1, &t);
    ilBindImage(t);
    
    // Check if the loading was successful
    if (!ilLoadImage((ILstring)filename)) {
        ILenum error = ilGetError();
        std::cerr << "Error loading image: " << ilGetString(error) << std::endl;
        ilDeleteImages(1, &t);
        return;
    }
    
    tw = ilGetInteger(IL_IMAGE_WIDTH);
    th = ilGetInteger(IL_IMAGE_HEIGHT);
    ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE);
    texData = ilGetData();
    
    std::cout << "==========" << filename << "==========" << std::endl;
    std::cout << "width : " << tw << "\nheight : " << th << std::endl;
    std::cout << "====================" << std::endl;

    // Create a GL texture only if we have valid data
    if (texData && tw > 0 && th > 0) {
        // Delete any existing texture
        if (texture != 0) {
            glDeleteTextures(1, &this->texID);
        }
        
        glGenTextures(1, &texID);
        glBindTexture(GL_TEXTURE_2D, this->texID);
        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        
        // Use glTexImage2D with the right format
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, texData);
        glGenerateMipmap(GL_TEXTURE_2D);
        
        this->width = tw;
        this->height = th;
        
        // Unbind the texture
        glBindTexture(GL_TEXTURE_2D, 0);
    } else {
        std::cerr << "Invalid texture data" << std::endl;
    }

    if(this->type.compare("patch") == 0) std::cout << "CARREGOU O TEAPOT" << std::endl;

    // Clean up DevIL resources
    ilDeleteImages(1, &t);
}