#include "../include/BezierPatch.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept> // For error handling
#include <cmath>     // For pow

BezierPatch::BezierPatch() : tessellation(0) {
    this->type = "patch"; // Set the figure type
}

Point BezierPatch::getControlPoint(int patchIndex, int row, int col) {
    int index = patchIndices[patchIndex][row * 4 + col];
    return controlPoints[index];
}

// calculate point on Bezier surface using Bernstein polynomials
Point BezierPatch::calculateBezierPoint(float u, float v, int patchIndex) {
    Point point = {0.0f, 0.0f, 0.0f};
    float bernsteinU[4], bernsteinV[4];

    // precompute Bernstein basis functions for u and v
    bernsteinU[0] = powf(1.0f - u, 3);
    bernsteinU[1] = 3.0f * u * powf(1.0f - u, 2);
    bernsteinU[2] = 3.0f * powf(u, 2) * (1.0f - u);
    bernsteinU[3] = powf(u, 3);

    bernsteinV[0] = powf(1.0f - v, 3);
    bernsteinV[1] = 3.0f * v * powf(1.0f - v, 2);
    bernsteinV[2] = 3.0f * powf(v, 2) * (1.0f - v);
    bernsteinV[3] = powf(v, 3);

    // calculate the point using the Bezier formula
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            Point cp = getControlPoint(patchIndex, i, j);
            float basisProduct = bernsteinU[i] * bernsteinV[j];
            point.x += cp.x * basisProduct;
            point.y += cp.y * basisProduct;
            point.z += cp.z * basisProduct;
        }
    }
    return point;
}

bool BezierPatch::parsePatchFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "ERROR: opening patch file " << filename << std::endl;
        return false;
    }

    std::string line;
    int numPatches = 0;
    int numControlPoints = 0;

    if (!std::getline(file, line)) return false;
    try {
        numPatches = std::stoi(line);
    } catch (const std::invalid_argument& e) {
        std::cerr << "ERROR: reading number of patches " << e.what() << std::endl; return false;
    } catch (const std::out_of_range& e) {
         std::cerr << "ERROR: reading number of patches (out of range) " << e.what() << std::endl; return false;
    }


    patchIndices.resize(numPatches);

    for (int i = 0; i < numPatches; ++i) {
        if (!std::getline(file, line)) {
             std::cerr << "ERROR: reading indices for patch " << i << std::endl; return false;
        }
        std::stringstream ss(line);
        std::string segment;
        patchIndices[i].resize(16);
        for (int j = 0; j < 16; ++j) {
            if (!std::getline(ss, segment, ',')) {
                std::cerr << "ERROR: reading index " << j << " for patch " << i << std::endl; return false;
            }
            try {
                 patchIndices[i][j] = std::stoi(segment);
            } catch (const std::invalid_argument& e) {
                std::cerr << "ERROR: converting index " << j << " for patch " << i << ": " << e.what() << std::endl; return false;
            } catch (const std::out_of_range& e) {
                 std::cerr << "ERROR: converting index " << j << " for patch " << i << " (out of range): " << e.what() << std::endl; return false;
            }
        }
    }

    if (!std::getline(file, line)) return false;
     try {
        numControlPoints = std::stoi(line);
    } catch (const std::invalid_argument& e) {
        std::cerr << "ERROR: reading number of control points " << e.what() << std::endl; return false;
    } catch (const std::out_of_range& e) {
         std::cerr << "ERROR: reading number of control points (out of range) " << e.what() << std::endl; return false;
    }

    controlPoints.resize(numControlPoints);

    for (int i = 0; i < numControlPoints; ++i) {
        if (!std::getline(file, line)) {
            std::cerr << "ERROR: reading control point " << i << std::endl; return false;
        }
        std::stringstream ss(line);
        std::string segment;
        try {
            // x
            if (!std::getline(ss, segment, ',')) throw std::runtime_error("missing x coordinate");
            controlPoints[i].x = std::stof(segment);
            // y
            if (!std::getline(ss, segment, ',')) throw std::runtime_error("missing y coordinate");
            controlPoints[i].y = std::stof(segment);
            // z
            if (!std::getline(ss, segment)) throw std::runtime_error("missing z coordinate");
             controlPoints[i].z = std::stof(segment);
        } catch (const std::exception& e) { // Catch stoi/stof errors and missing coordinates
             std::cerr << "ERROR: parsing control point " << i << ": " << e.what() << " in line " << line << std::endl;
             return false;
        }
    }

    file >> this->tessellation;

    file.close();
    return true;
}

void BezierPatch::generatePatch(int tess) {
    this->tessellation = tess;
    vertices.clear();
    normals.clear();
    indices.clear();

    float step = 1.0f / tess;

    // iterate through each patch defined in the file
    for (size_t patchIdx = 0; patchIdx < patchIndices.size(); ++patchIdx) {
        int currentVertexOffset = vertices.size() / 3;

        // generate vertices and normals for the current patch
        for (int i = 0; i <= tess; ++i) {
            for (int j = 0; j <= tess; ++j) {
                float u = i * step;
                float v = j * step;
                
                // Calculate position
                Point p = calculateBezierPoint(u, v, patchIdx);
                vertices.push_back(p.x);
                vertices.push_back(p.y);
                vertices.push_back(p.z);
                
                // Calculate normal
                auto [du, dv] = calculateDerivatives(u, v, patchIdx);
                // Cross product to get normal
                Point normal = {
                    dv.y * du.z - dv.z * du.y,
                    dv.z * du.x - dv.x * du.z,
                    dv.x * du.y - dv.y * du.x
                };
                
                // Normalize the normal
                float length = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
                if (length > 0) {
                    normal.x /= length;
                    normal.y /= length;
                    normal.z /= length;
                }
                
                normals.push_back(normal.x);
                normals.push_back(normal.y);
                normals.push_back(normal.z);
            }
        }

        // generate indices for the current patch (same as before)
        int pointsPerEdge = tess + 1;
        for (int i = 0; i < tess; ++i) {
            for (int j = 0; j < tess; ++j) {
                int idx0 = currentVertexOffset + i * pointsPerEdge + j;
                int idx1 = currentVertexOffset + (i + 1) * pointsPerEdge + j;
                int idx2 = currentVertexOffset + (i + 1) * pointsPerEdge + (j + 1);
                int idx3 = currentVertexOffset + i * pointsPerEdge + (j + 1);

                // first triangle
                indices.push_back(idx0);
                indices.push_back(idx1);
                indices.push_back(idx2);

                // second triangle
                indices.push_back(idx0);
                indices.push_back(idx2);
                indices.push_back(idx3);
            }
        }
    }
}


// save the generated triangle mesh to a .3d file
void BezierPatch::save(const char* filename) {
    std::ofstream file(filename);
    if (file.is_open()) {
        saveType(file);
        saveVectors(file);

        file << '\n';

        file << this->tessellation;

        file.close();
    } else {
        std::cerr << "ERROR: opening file for writing " << filename << std::endl;
    }
}


void BezierPatch::load(const char* filename){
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

        file >> this->tessellation;

        file.close();
    } else {
        std::cerr << "ERROR: opening file for reading " << filename << std::endl;
    }
}


// Calculate partial derivatives at (u,v) for normal calculation
std::pair<Point, Point> BezierPatch::calculateDerivatives(float u, float v, int patchIndex) {
    Point du = {0.0f, 0.0f, 0.0f}; // ∂P/∂u
    Point dv = {0.0f, 0.0f, 0.0f}; // ∂P/∂v
    
    // Bernstein basis derivatives for u and v
    float dBernsteinU[4], dBernsteinV[4];
    
    // ∂B/∂u terms
    dBernsteinU[0] = -3 * powf(1.0f - u, 2);
    dBernsteinU[1] = 3 * (1.0f - u) * (1.0f - 3 * u);
    dBernsteinU[2] = 3 * u * (2.0f - 3 * u);
    dBernsteinU[3] = 3 * powf(u, 2);
    
    // B(v) terms (regular Bernstein basis)
    float bernsteinV[4];
    bernsteinV[0] = powf(1.0f - v, 3);
    bernsteinV[1] = 3.0f * v * powf(1.0f - v, 2);
    bernsteinV[2] = 3.0f * powf(v, 2) * (1.0f - v);
    bernsteinV[3] = powf(v, 3);
    
    // B(u) terms (regular Bernstein basis)
    float bernsteinU[4];
    bernsteinU[0] = powf(1.0f - u, 3);
    bernsteinU[1] = 3.0f * u * powf(1.0f - u, 2);
    bernsteinU[2] = 3.0f * powf(u, 2) * (1.0f - u);
    bernsteinU[3] = powf(u, 3);
    
    // ∂B/∂v terms
    dBernsteinV[0] = -3 * powf(1.0f - v, 2);
    dBernsteinV[1] = 3 * (1.0f - v) * (1.0f - 3 * v);
    dBernsteinV[2] = 3 * v * (2.0f - 3 * v);
    dBernsteinV[3] = 3 * powf(v, 2);
    
    // Calculate ∂P/∂u and ∂P/∂v
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            Point cp = getControlPoint(patchIndex, i, j);
            
            // ∂P/∂u term
            float termU = dBernsteinU[i] * bernsteinV[j];
            du.x += cp.x * termU;
            du.y += cp.y * termU;
            du.z += cp.z * termU;
            
            // ∂P/∂v term
            float termV = bernsteinU[i] * dBernsteinV[j];
            dv.x += cp.x * termV;
            dv.y += cp.y * termV;
            dv.z += cp.z * termV;
        }
    }
    
    return {du, dv};
}


void BezierPatch::generateTexCoords() {
    this->texCoord.clear(); // Clear any existing texture coordinates
    
    // Calculate the number of vertices per patch edge (tessellation + 1)
    int pointsPerEdge = this->tessellation + 1;
    
    // Iterate through each patch
    for (size_t patchIdx = 0; patchIdx < indices.size(); ++patchIdx) {
        // Generate texture coordinates for the current patch
        for (int i = 0; i <= this->tessellation; ++i) {
            for (int j = 0; j <= this->tessellation; ++j) {
                // Calculate normalized texture coordinates (0 to 1 range)
                float u = static_cast<float>(j) / this->tessellation;
                float v = static_cast<float>(i) / this->tessellation;
                
                // Add the texture coordinates
                this->texCoord.push_back(u);
                this->texCoord.push_back(v);
            }
        }
    }

    this->debug();
}


void BezierPatch::debug(){
std::cout << "===== BezierPatch Debug Info =====" << std::endl;
    std::cout << "Tessellation level: " << tessellation << std::endl;
    
    // Show number of patch indices
    std::cout << "Number of patch indices: " << patchIndices.size() << std::endl;
    
    // Show number of control points
    std::cout << "Number of control points: " << controlPoints.size() << std::endl;
    
        // Display patch indices
        std::cout << "\nPatch Indices:" << std::endl;
        for (size_t i = 0; i < patchIndices.size(); ++i) {
            std::cout << "  Patch " << i << ": [";
            for (size_t j = 0; j < patchIndices[i].size(); ++j) {
                std::cout << patchIndices[i][j];
                if (j < patchIndices[i].size() - 1) {
                    std::cout << ", ";
                }
            }
            std::cout << "]" << std::endl;
        }
        
        // Display control points
        std::cout << "\nControl Points:" << std::endl;
        for (size_t i = 0; i < controlPoints.size(); ++i) {
            std::cout << "  Point " << i << ": (" 
                      << controlPoints[i].x << ", " 
                      << controlPoints[i].y << ", " 
                      << controlPoints[i].z << ")" << std::endl;
        }
        
        // Try to show a sample calculated point if we have data
        if (!patchIndices.empty() && !controlPoints.empty()) {
            std::cout << "\nSample calculated point (u=0.5, v=0.5, patch=0):" << std::endl;
            try {
                Point p = calculateBezierPoint(0.5f, 0.5f, 0);
                std::cout << "  Point: (" << p.x << ", " << p.y << ", " << p.z << ")" << std::endl;
            } catch (const std::exception& e) {
                std::cout << "  Failed to calculate sample point: " << e.what() << std::endl;
            } catch (...) {
                std::cout << "  Failed to calculate sample point" << std::endl;
            }
        }
        
        // Show sample derivatives if we have data
        if (!patchIndices.empty() && !controlPoints.empty()) {
            std::cout << "\nSample derivatives (u=0.5, v=0.5, patch=0):" << std::endl;
            try {
                std::pair<Point, Point> derivatives = calculateDerivatives(0.5f, 0.5f, 0);
                std::cout << "  dU: (" << derivatives.first.x << ", " 
                          << derivatives.first.y << ", " 
                          << derivatives.first.z << ")" << std::endl;
                std::cout << "  dV: (" << derivatives.second.x << ", " 
                          << derivatives.second.y << ", " 
                          << derivatives.second.z << ")" << std::endl;
            } catch (const std::exception& e) {
                std::cout << "  Failed to calculate derivatives: " << e.what() << std::endl;
            } catch (...) {
                std::cout << "  Failed to calculate derivatives" << std::endl;
            }
        }
    
    std::cout << "=================================" << std::endl;
}

// You might also want to add this function to help with debugging specific patches
void BezierPatch::debugPatch(int patchIndex, bool showPoints = true) {
    if (patchIndex < 0 || patchIndex >= static_cast<int>(patchIndices.size())) {
        std::cout << "Invalid patch index: " << patchIndex << std::endl;
        return;
    }
    
    std::cout << "===== Patch " << patchIndex << " Debug Info =====" << std::endl;
    
    // Display patch indices
    std::cout << "Indices: [";
    for (size_t j = 0; j < patchIndices[patchIndex].size(); ++j) {
        std::cout << patchIndices[patchIndex][j];
        if (j < patchIndices[patchIndex].size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << "]" << std::endl;
    
    if (showPoints) {
        // Display control points for this patch
        std::cout << "Control Points:" << std::endl;
        for (size_t j = 0; j < patchIndices[patchIndex].size(); ++j) {
            int idx = patchIndices[patchIndex][j];
            if (idx >= 0 && idx < static_cast<int>(controlPoints.size())) {
                std::cout << "  Point " << j << " (index " << idx << "): (" 
                          << controlPoints[idx].x << ", " 
                          << controlPoints[idx].y << ", " 
                          << controlPoints[idx].z << ")" << std::endl;
            } else {
                std::cout << "  Point " << j << " (index " << idx << "): INVALID INDEX" << std::endl;
            }
        }
    }
    
    // Display calculated points at corners and center
    std::cout << "\nCalculated Points:" << std::endl;
    try {
        std::cout << "  (u=0.0, v=0.0): ";
        Point p00 = calculateBezierPoint(0.0f, 0.0f, patchIndex);
        std::cout << "(" << p00.x << ", " << p00.y << ", " << p00.z << ")" << std::endl;
        
        std::cout << "  (u=1.0, v=0.0): ";
        Point p10 = calculateBezierPoint(1.0f, 0.0f, patchIndex);
        std::cout << "(" << p10.x << ", " << p10.y << ", " << p10.z << ")" << std::endl;
        
        std::cout << "  (u=0.0, v=1.0): ";
        Point p01 = calculateBezierPoint(0.0f, 1.0f, patchIndex);
        std::cout << "(" << p01.x << ", " << p01.y << ", " << p01.z << ")" << std::endl;
        
        std::cout << "  (u=1.0, v=1.0): ";
        Point p11 = calculateBezierPoint(1.0f, 1.0f, patchIndex);
        std::cout << "(" << p11.x << ", " << p11.y << ", " << p11.z << ")" << std::endl;
        
        std::cout << "  (u=0.5, v=0.5): ";
        Point pCenter = calculateBezierPoint(0.5f, 0.5f, patchIndex);
        std::cout << "(" << pCenter.x << ", " << pCenter.y << ", " << pCenter.z << ")" << std::endl;
    } catch (const std::exception& e) {
        std::cout << "  Failed to calculate points: " << e.what() << std::endl;
    } catch (...) {
        std::cout << "  Failed to calculate points" << std::endl;
    }
    
    std::cout << "=================================" << std::endl;
}