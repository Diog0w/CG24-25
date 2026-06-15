#include <vector>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <IL/il.h>
#include "../include/Engine.h"
#include "../include/Parser.h"
#include <sys/unistd.h>

#ifdef __APPLE__
#include <GLUT/glut.h>
#else //
#include <GL/glew.h>
#include <GL/glut.h>
#endif //


float radius = sqrt(209);

float sideAngle = (-15 * M_1_PI) /20;


World * world = nullptr;

float * front = new float[3];

float * right = new float[3];

float upAngle =  M_PI / 4;


int startX, startY, tracking = 0;


bool animationPaused = false;
float pausedTime = 0.0f;  // Store the time when paused


void buildRotMatrix(float *x, float *y, float *z, float *m) {
    m[0] = x[0]; m[1] = x[1]; m[2] = x[2]; m[3] = 0;
    m[4] = y[0]; m[5] = y[1]; m[6] = y[2]; m[7] = 0;
    m[8] = z[0]; m[9] = z[1]; m[10] = z[2]; m[11] = 0;
    m[12] = 0; m[13] = 0; m[14] = 0; m[15] = 1;
}

void cross(float *a, float *b, float *res) {
    res[0] = a[1]*b[2] - a[2]*b[1];
    res[1] = a[2]*b[0] - a[0]*b[2];
    res[2] = a[0]*b[1] - a[1]*b[0];
}

void normalize(float *a) {
    float l = sqrt(a[0]*a[0] + a[1] * a[1] + a[2] * a[2]);
    if (l == 0.0f) return;
    a[0] = a[0]/l;
    a[1] = a[1]/l;
    a[2] = a[2]/l;
}

void getCatmullRomPoint(float t, Point p0, Point p1, Point p2, Point p3, float *pos, float *deriv) {
    float m[4][4] = { {-0.5f,  1.5f, -1.5f,  0.5f},
                      { 1.0f, -2.5f,  2.0f, -0.5f},
                      {-0.5f,  0.0f,  0.5f,  0.0f},
                      { 0.0f,  1.0f,  0.0f,  0.0f} };

    pos[0] = 0.0f; pos[1] = 0.0f; pos[2] = 0.0f;
    deriv[0] = 0.0f; deriv[1] = 0.0f; deriv[2] = 0.0f;

    float px[4] = { p0.x, p1.x, p2.x, p3.x };
    float py[4] = { p0.y, p1.y, p2.y, p3.y };
    float pz[4] = { p0.z, p1.z, p2.z, p3.z };

    // compute A = M * P
    float ax[4], ay[4], az[4];
    for (int i = 0; i < 4; ++i) {
        ax[i] = m[i][0] * px[0] + m[i][1] * px[1] + m[i][2] * px[2] + m[i][3] * px[3];
        ay[i] = m[i][0] * py[0] + m[i][1] * py[1] + m[i][2] * py[2] + m[i][3] * py[3];
        az[i] = m[i][0] * pz[0] + m[i][1] * pz[1] + m[i][2] * pz[2] + m[i][3] * pz[3];
    }

    // compute Point = T * A
    float t2 = t * t;
    float t3 = t2 * t;
    float T[4] = { t3, t2, t, 1.0f };

    pos[0] = T[0] * ax[0] + T[1] * ax[1] + T[2] * ax[2] + T[3] * ax[3];
    pos[1] = T[0] * ay[0] + T[1] * ay[1] + T[2] * ay[2] + T[3] * ay[3];
    pos[2] = T[0] * az[0] + T[1] * az[1] + T[2] * az[2] + T[3] * az[3];

    // compute Derivative = T' * A
    float T_deriv[4] = { 3 * t2, 2 * t, 1.0f, 0.0f };

    deriv[0] = T_deriv[0] * ax[0] + T_deriv[1] * ax[1] + T_deriv[2] * ax[2] + T_deriv[3] * ax[3];
    deriv[1] = T_deriv[0] * ay[0] + T_deriv[1] * ay[1] + T_deriv[2] * ay[2] + T_deriv[3] * ay[3];
    deriv[2] = T_deriv[0] * az[0] + T_deriv[1] * az[1] + T_deriv[2] * az[2] + T_deriv[3] * az[3];
}

void getGlobalCatmullRomPoint(float gt, const std::vector<Point>& ctrlPoints, float *pos, float *deriv) {
    int numPoints = ctrlPoints.size();
    if (numPoints < 4) return;

    float t = gt * numPoints;  // scale t to number of segments (treating all points as segments)
    int index = floor(t);
    t = t - index;  // local parameter within segment [0,1]

    int p0_idx = (index + numPoints - 1) % numPoints;
    int p1_idx = (index) % numPoints;
    int p2_idx = (index + 1) % numPoints;
    int p3_idx = (index + 2) % numPoints;

    Point p0 = ctrlPoints[p0_idx];
    Point p1 = ctrlPoints[p1_idx];
    Point p2 = ctrlPoints[p2_idx];
    Point p3 = ctrlPoints[p3_idx];

    getCatmullRomPoint(t, p0, p1, p2, p3, pos, deriv);
}

void drawCatmullRomCurve(const std::vector<Point>& ctrlPoints) {
    if (ctrlPoints.size() < 4) return;

    float pos[3], deriv[3];

    // draw the curve
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_LINE_STRIP);

    const int numSegments = 50;  // a curva de teste parece ter menos segmentos, mas quanto mais melhor
    for (int i = 0; i <= numSegments; i++) {
        float gt = (float)i / numSegments;
        getGlobalCatmullRomPoint(gt, ctrlPoints, pos, deriv);
        glVertex3f(pos[0], pos[1], pos[2]);
    }

    glEnd();
}

void setupFigureBuffers(Group* group) {
    if (!group) return;
    if (group->models) {
        for (Figure* fig : *group->models) {
            if (fig) {
                if (fig) {
                    std::cout << "Setting up buffers for figure type: " << fig->type
                              << " with " << fig->vertices.size()/3 << " vertices and "
                              << fig->indices.size() << " indices" << std::endl;
                    fig->setupBuffers();
                }
                // fig->setupBuffers();
            }
        }
    }

    if (group->children) {
        for (Group* child : *group->children) {
            setupFigureBuffers(child);
        }
    }
}

int globalI = 0;
// void drawFigure(Figure& fig) {
//     glEnableClientState(GL_VERTEX_ARRAY);
//     glEnableClientState(GL_NORMAL_ARRAY);
    
//     // GLfloat emission[] = {0.0f,0.0f,0.0f,1.0f};
//     // GLfloat matAmbient[] = {0.2f, 0.2f, 0.2f, 1.0f};
//     // GLfloat matDiffuse[] = {0.9f, 0.9f, 0.9f, 1.0f};
//     // GLfloat matSpecular[] = {0.5f, 0.5f, 0.5f, 1.0f};
//     // GLfloat matShininess = 50.0f;
//     // if(globalI == 0){
//     //     emission[0] = 1.0f;
//     //     emission[1] = 1.0f;
//     //     emission[2] = 0.7f;
//     //     emission[3] = 1.0f;

//     //     matAmbient[0] = 1.0f;
//     //     matAmbient[1] = 1.0f;
//     //     matAmbient[2] = 0.7f;
//     //     matAmbient[3] = 1.0f;
        
//     //     matDiffuse[0] = 1.0f;
//     //     matDiffuse[1] = 1.0f;
//     //     matDiffuse[2] = 0.7f;
//     //     matDiffuse[3] = 1.0f;
        
//     //     matSpecular[0] = 1.0f;
//     //     matSpecular[1] = 1.0f;
//     //     matSpecular[2] = 0.7f;
//     //     matSpecular[3] = 1.0f;
//     // }
    
//     // glMaterialfv(GL_FRONT, GL_EMISSION, emission);
//     // glMaterialfv(GL_FRONT, GL_AMBIENT, matAmbient);
//     // glMaterialfv(GL_FRONT, GL_DIFFUSE, matDiffuse);
//     // glMaterialfv(GL_FRONT, GL_SPECULAR, matSpecular);
//     // glMaterialf(GL_FRONT, GL_SHININESS, matShininess);
//     glMaterialfv(GL_FRONT, GL_EMISSION, fig.emissive.data());
//     glMaterialfv(GL_FRONT, GL_AMBIENT, fig.ambient.data());
//     glMaterialfv(GL_FRONT, GL_DIFFUSE, fig.diffuse.data());
//     glMaterialfv(GL_FRONT, GL_SPECULAR, fig.diffuse.data());
//     glMaterialf(GL_FRONT, GL_SHININESS, fig.shininess);
    
//     glBindBuffer(GL_ARRAY_BUFFER, fig.vertexB);
//     glVertexPointer(3,GL_FLOAT,0,0);

//     glBindBuffer(GL_ARRAY_BUFFER, fig.normalsB);
//     glNormalPointer(GL_FLOAT,0,0);

//     glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,fig.indexB);

//     glDrawElements(GL_TRIANGLES,fig.indexCount, GL_UNSIGNED_INT,(void *)0);
//     std::cout << "Planet normals count: " << fig.normals.size() << std::endl;
//     globalI++;
// }

void drawFigure(Figure& fig) {
    
    // Ensure material properties are properly sized
    if (fig.ambient.size() < 4) fig.ambient.resize(4, 0.2f);
    if (fig.diffuse.size() < 4) fig.diffuse.resize(4, 0.8f);
    if (fig.specular.size() < 4) fig.specular.resize(4, 0.0f);
    if (fig.emissive.size() < 4) fig.emissive.resize(4, 0.0f);

    // Set material properties
    glMaterialfv(GL_FRONT, GL_AMBIENT, fig.ambient.data());
    glMaterialfv(GL_FRONT, GL_DIFFUSE, fig.diffuse.data());
    glMaterialfv(GL_FRONT, GL_SPECULAR, fig.specular.data());
    glMaterialf(GL_FRONT, GL_SHININESS, fig.shininess);
    
    // Only apply emission if specified (for sun)
    if (fig.emissive[0] > 0 || fig.emissive[1] > 0 || fig.emissive[2] > 0) {
        glMaterialfv(GL_FRONT, GL_EMISSION, fig.emissive.data());
    } else {
        float zeroEmission[4] = {0,0,0,1};
        glMaterialfv(GL_FRONT, GL_EMISSION, zeroEmission);
    }

    
    // Draw the figure
    glBindBuffer(GL_ARRAY_BUFFER, fig.vertexB);
    glVertexPointer(3, GL_FLOAT, 0, 0);
    
    glBindBuffer(GL_ARRAY_BUFFER, fig.normalsB);
    glNormalPointer(GL_FLOAT, 0, 0);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, fig.indexB);
    glIndexPointer(GL_FLOAT,0,0);
    
    if(fig.texture != 0){
        glBindTexture(GL_TEXTURE_2D,fig.texID);
        glBindBuffer(GL_ARRAY_BUFFER, fig.texture);
        glTexCoordPointer(2,GL_FLOAT,0,0);
    }
    
    glDrawElements(GL_TRIANGLES, fig.indexCount, GL_UNSIGNED_INT, 0);
    
    glBindTexture(GL_TEXTURE_2D,0);
}


void draw_group_transform(Group* group) {
    if (!group) return;

    glPushMatrix();

    // 1. apply transformations sequentially as defined in the group
    if (group->transform) {
        Transform* transform = group->transform;
        
        // Modify the time calculation to respect the paused state - MODIFIED CODE
        float current_time;
        if (animationPaused) {
            current_time = pausedTime;
        } else {
            current_time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
        }

        for (const auto& t : transform->transformations) {
            switch (t.type) {
                case 't': // Translation
                    if (t.isAnimated() && t.points.size() >= 4 && t.time > 0) {
                        // --- translação da curva ---
                        float global_t = fmod(current_time, t.time) / t.time;
                        float pos[3], deriv[3];
                        getGlobalCatmullRomPoint(global_t, t.points, pos, deriv);

                        drawCatmullRomCurve(t.points);

                        glTranslatef(pos[0], pos[1], pos[2]);

                        // aplicar "align"
                        if (t.align) {
                            float x[3] = { deriv[0], deriv[1], deriv[2] };
                            normalize(x);
                            // Ensure y_initial is not parallel to x (can happen if curve goes straight up/down)
                            float y_initial[3] = {0.0f, 1.0f, 0.0f};
                            if (fabs(x[1]) > 0.99f) { // If deriv is close to vertical, use X-axis as initial up
                                y_initial[0] = 1.0f; y_initial[1] = 0.0f; y_initial[2] = 0.0f;
                            }
                            float z[3];
                            cross(x, y_initial, z);
                            normalize(z);
                            float y[3];
                            cross(z, x, y);
                            normalize(y);
                            float rotMatrix[16];
                            buildRotMatrix(x, y, z, rotMatrix);
                            glMultMatrixf(rotMatrix);
                        }
                    } else {
                        // --- translação "normal"  ---
                        glTranslatef(t.x, t.y, t.z);
                    }
                    break;

                case 'r':
                    if (t.isAnimated() && t.time > 0) {
                         // --- rotação da curba ---
                         float currentAngle = fmod(current_time, t.time) * (360.0f / t.time);
                         glRotatef(currentAngle, t.x, t.y, t.z);
                    } else {
                         // --- rotação normal ---
                         glRotatef(t.angle, t.x, t.y, t.z);
                    }
                    break;

                case 's':
                     glScalef(t.x, t.y, t.z);
                    break;
            }
        }
    }

    if (group->models) {
        for (auto& model : *group->models) {
            if(model) {
               drawFigure(*model);
            }
        }
    }

    if (group->children) {
        for (auto& child : *group->children) {
            draw_group_transform(child);
        }
    }

    glPopMatrix();
}

void renderScene(World* w) {
    if (w && w->root_group) {
        globalI = 0;
        draw_group_transform(w->root_group);
    }
}

void changeSize(int w, int h) {
    // Prevent a divide by zero, when window is too short
    // (you cant make a window with zero width).
    if(h == 0)
        h = 1;

    // compute window's aspect ratio
    float ratio = w * 1.0 / h;

    // Set the projection matrix as current
    glMatrixMode(GL_PROJECTION);
    // Load Identity Matrix
    glLoadIdentity();

    // Set the viewport to be the entire window
    glViewport(0, 0, w, h);

    // Set perspective
    gluPerspective(world->camera->projection->fov, ratio, world->camera->projection->near, world->camera->projection->far);

    // return to the model view matrix mode
    glMatrixMode(GL_MODELVIEW);
}

/// @brief Red - x | Green - Y | Blue - Z
void drawAxis() {
    glPushAttrib(GL_LIGHTING_BIT); // Save current lighting state
    glDisable(GL_LIGHTING);        // Disable lighting to make colors unaffected by lights

    glBegin(GL_LINES);
        glColor3f(1.0f, 0.0f, 0.0f); // Red for X-axis
        glVertex3f(-100.0f, 0.0f, 0.0f);
        glVertex3f(100.0f, 0.0f, 0.0f);

        glColor3f(0.0f, 1.0f, 0.0f); // Green for Y-axis
        glVertex3f(0.0f, -100.0f, 0.0f);
        glVertex3f(0.0f, 100.0f, 0.0f);

        glColor3f(0.0f, 0.0f, 1.0f); // Blue for Z-axis
        glVertex3f(0.0f, 0.0f, -100.0f);
        glVertex3f(0.0f, 0.0f, 100.0f);
    glEnd();

    glPopAttrib(); // Restore previous lighting state
}

void display() {
    // clear buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);

    // set the camera
    glLoadIdentity();

    // Front vector update
    front[0] = world->camera->lookAt->x - world->camera->position->x;
    front[1] = world->camera->lookAt->y - world->camera->position->y;
    front[2] = world->camera->lookAt->z - world->camera->position->z;

    float length = sqrt(pow(front[0],2) + pow(front[1],2) + pow(front[2],2));
    if(length != 0){
        front[0] /= length;
        front[1] /= length;
        front[2] /= length;
    }

    // Right vector update
    right[0] = front[1] * world->camera->up->z - front[2] * world->camera->up->y;
    right[1] = front[2] * world->camera->up->x - front[0] * world->camera->up->z;
    right[2] = front[0] * world->camera->up->y - front[1] * world->camera->up->x;

    gluLookAt(world->camera->position->x, world->camera->position->y, world->camera->position->z,
              world->camera->lookAt->x, world->camera->lookAt->y, world->camera->lookAt->z,
              world->camera->up->x, world->camera->up->y, world->camera->up->z);

    drawAxis();

    // float pos[4] = {0.0,0.0,0.0,1.0};
    // glLightfv(GL_LIGHT0, GL_POSITION, pos);
    
    // Enable only the lights that exist
    for (long unsigned int i = 0; i < world->lights->size() && i < 8; i++) {
        Light* l = (*world->lights)[i];
        GLenum slot = GL_LIGHT0 + i;
        if(l->type.compare("point") == 0){
            l->pos.push_back(1.0f);
            glLightfv(slot,GL_POSITION,l->pos.data());
            // Optional attenuation (default is no attenuation)
            glLightf(slot, GL_CONSTANT_ATTENUATION, 0.5f);
            glLightf(slot, GL_LINEAR_ATTENUATION, 0.005f);
            glLightf(slot, GL_QUADRATIC_ATTENUATION, 0.0000001f);
            continue;
        }
        if(l->type.compare("directional")==0){
            l->pos.push_back(0.0f);
            glLightfv(slot,GL_POSITION,l->dir.data());
            continue;
        }
        if(l->type.compare("spotlight")==0){
            l->pos.push_back(1.0f);
            glLightfv(slot,GL_POSITION,l->pos.data());
            glLightfv(slot,GL_SPOT_DIRECTION,l->dir.data());
            glLightf(slot,GL_SPOT_CUTOFF,l->cutoff);
            glLightf(slot,GL_SPOT_EXPONENT,1.0f);
            continue;
        }
    }



    renderScene(world);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // fovY,Aspect,zNear,zFar
    gluPerspective(world->camera->projection->fov, w/h, world->camera->projection->near, world->camera->projection->far);
    glMatrixMode(GL_MODELVIEW);
}

void fill() {
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void line() {
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
}

void point() {
    glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
}

void rotate(int key_code, int, int) {
    float ratio = M_PI / 20;

    switch (key_code) {
    case GLUT_KEY_LEFT:
        sideAngle -= ratio;
        if(sideAngle <= - 2*M_PI){
            sideAngle = 2*M_PI; 
            std::cout << "Menor" << std::endl;
        }
        else if(sideAngle >= 2*M_PI){
            sideAngle = -2*M_PI; 
            std::cout << "Maior" << std::endl;
        }
        world->camera->lookAt->x = world->camera->position->x + radius * cos(sideAngle);
        world->camera->lookAt->z = world->camera->position->z + radius * sin(sideAngle);
        break;
        
        case GLUT_KEY_RIGHT:
        sideAngle += ratio;
        if(sideAngle <= - 2*M_PI) sideAngle = 2*M_PI;
        else if(sideAngle >= 2*M_PI) sideAngle = -2*M_PI; 
        world->camera->lookAt->x = world->camera->position->x + radius * cos(sideAngle);
        world->camera->lookAt->z = world->camera->position->z + radius * sin(sideAngle);
        break;
        
        case GLUT_KEY_UP: 
    // Prevent going beyond vertical limits
    if (upAngle + ratio >= M_PI / 2) {
        upAngle = M_PI / 2;
        std::cout << "Limite superior" << std::endl;
    } else {
        upAngle += ratio;
        world->camera->lookAt->x = world->camera->position->x + radius * cos(upAngle) * cos(sideAngle);
        world->camera->lookAt->y = world->camera->position->y + radius * sin(upAngle);
        world->camera->lookAt->z = world->camera->position->z + radius * cos(upAngle) * sin(sideAngle);
    }
    break;

case GLUT_KEY_DOWN:
    // Prevent going beyond vertical limits
    if (upAngle - ratio <= -M_PI / 2) {
        upAngle = -M_PI / 2;
        std::cout << "Limite inferior" << std::endl;
    } else {
        upAngle -= ratio;
        world->camera->lookAt->x = world->camera->position->x + radius * cos(upAngle) * cos(sideAngle);
        world->camera->lookAt->y = world->camera->position->y + radius * sin(upAngle);
        world->camera->lookAt->z = world->camera->position->z + radius * cos(upAngle) * sin(sideAngle);
    }
    break;
    default:
        break;
    }

    //if(angleY > 2 * M_PI) angleY -= 2 * M_PI;
    glutPostRedisplay();
}

void normal(unsigned char key, int, int) {
    float ratio = M_PI / 1;
    float zoomFactor = 0.1f;

    switch (key) {
    case '1':
        fill();
        break;
    case '2':
        line();
        break;
    case '3':
        point();
        break;
    case 'p': // NEW CASE: Toggle animation pause state
    case 'P':
        animationPaused = !animationPaused;
        if (animationPaused) {
            pausedTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
            std::cout << "Animation paused at time: " << pausedTime << std::endl;
        } else {
            std::cout << "Animation resumed" << std::endl;
        }
        break;
    case 'w':
    case 'W':
        world->camera->position->x += ratio * front[0];
        world->camera->position->y += ratio * front[1];
        world->camera->position->z += ratio * front[2];
        
        world->camera->lookAt->x += ratio * front[0];
        world->camera->lookAt->y += ratio * front[1];
        world->camera->lookAt->z += ratio * front[2];
        break;
        
    case 's':
    case 'S':
        world->camera->position->x -= ratio * front[0];
        world->camera->position->y -= ratio * front[1];
        world->camera->position->z -= ratio * front[2];
        
        world->camera->lookAt->x -= ratio * front[0];
        world->camera->lookAt->y -= ratio * front[1];
        world->camera->lookAt->z -= ratio * front[2];
        break;
    case 'd':
    case 'D':
        world->camera->position->x += ratio * right[0];
        world->camera->position->y += ratio * right[1];
        world->camera->position->z += ratio * right[2];
        
        world->camera->lookAt->x += ratio * right[0];
        world->camera->lookAt->y += ratio * right[1];
        world->camera->lookAt->z += ratio * right[2];
        break;

    case 'a':
    case 'A':
        world->camera->position->x -= ratio * right[0];
        world->camera->position->y -= ratio * right[1];
        world->camera->position->z -= ratio * right[2];
        
        world->camera->lookAt->x -= ratio * right[0];
        world->camera->lookAt->y -= ratio * right[1];
        world->camera->lookAt->z -= ratio * right[2];
        break;
    case 'e':
    case 'E':
        world->camera->position->y += ratio;
        world->camera->lookAt->y += ratio;
        break;
    case 'q':
    case 'Q':
        world->camera->position->y -= ratio;
        world->camera->lookAt->y -= ratio;
        break;
    case 'i':
        break;
    case 'k':
        break;
    case 'u':
        break;
    case 'j':
        break;
    case 'z':
        break;
    case 'c':
        break;
    case '+': // Zoom in
        // Move camera position closer to lookAt point along view direction
        world->camera->position->x += zoomFactor * front[0];
        world->camera->position->y += zoomFactor * front[1];
        world->camera->position->z += zoomFactor * front[2];
        break;
    case '-': // Zoom out
        // Move camera position away from lookAt point along view direction
        world->camera->position->x -= zoomFactor * front[0];
        world->camera->position->y -= zoomFactor * front[1];
        world->camera->position->z -= zoomFactor * front[2];
        break;
    default:
        break;
    }

    glutPostRedisplay();
}

// Add these global variables at the top of your file
int lastMouseX = -1, lastMouseY = -1;
float rotationSpeed = 0.005f;
bool mouseLeftDown = false;

// Add these right after your normal() function
void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            mouseLeftDown = true;
            lastMouseX = x;
            lastMouseY = y;
        } else if (state == GLUT_UP) {
            mouseLeftDown = false;
        }
    }
}

void motion(int x, int y) {
    if (!mouseLeftDown) return;
    
    int deltaX = x - lastMouseX;
    int deltaY = y - lastMouseY;
    lastMouseX = x;
    lastMouseY = y;

    // Calculate the vector from camera position to lookAt point
    float lookDirX = world->camera->lookAt->x - world->camera->position->x;
    float lookDirY = world->camera->lookAt->y - world->camera->position->y;
    float lookDirZ = world->camera->lookAt->z - world->camera->position->z;
    float distance = sqrt(lookDirX*lookDirX + lookDirY*lookDirY + lookDirZ*lookDirZ);

    // Normalize the look direction
    lookDirX /= distance;
    lookDirY /= distance;
    lookDirZ /= distance;

    // Calculate right vector (cross product of look direction and world up)
    float rightX = lookDirY * 0.0f - lookDirZ * 1.0f;
    float rightY = lookDirZ * 0.0f - lookDirX * 0.0f;
    float rightZ = lookDirX * 1.0f - lookDirY * 0.0f;
    
    // Normalize right vector
    float rightLength = sqrt(rightX*rightX + rightY*rightY + rightZ*rightZ);
    rightX /= rightLength;
    rightY /= rightLength;
    rightZ /= rightLength;

    // Calculate up vector (cross product of right and look direction)
    float upX = rightY * lookDirZ - rightZ * lookDirY;
    float upY = rightZ * lookDirX - rightX * lookDirZ;
    float upZ = rightX * lookDirY - rightY * lookDirX;

    // Rotate around the up vector (yaw)
    float yawAngle = deltaX * rotationSpeed;
    float cosYaw = cos(yawAngle);
    float sinYaw = sin(yawAngle);
    
    float newLookDirX = lookDirX * cosYaw + rightX * sinYaw;
    float newLookDirY = lookDirY * cosYaw + rightY * sinYaw;
    float newLookDirZ = lookDirZ * cosYaw + rightZ * sinYaw;

    // Rotate around the right vector (pitch)
    float pitchAngle = deltaY * rotationSpeed;
    float cosPitch = cos(pitchAngle);
    float sinPitch = sin(pitchAngle);
    
    lookDirX = newLookDirX * cosPitch + upX * sinPitch;
    lookDirY = newLookDirY * cosPitch + upY * sinPitch;
    lookDirZ = newLookDirZ * cosPitch + upZ * sinPitch;

    // Update camera position (orbit around lookAt point)
    world->camera->position->x = world->camera->lookAt->x - lookDirX * distance;
    world->camera->position->y = world->camera->lookAt->y - lookDirY * distance;
    world->camera->position->z = world->camera->lookAt->z - lookDirZ * distance;

    glutPostRedisplay();
}

void idle() {
    glutPostRedisplay();
}

void initGL() {
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glEnable(GL_RESCALE_NORMAL);
    
    float globalAmbient[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
    
    glShadeModel(GL_SMOOTH);
    
    // Initialize lights only if they exist
    if (world && world->lights) {
        for (size_t i = 0; i < world->lights->size() && i < 8; i++) {
            Light* light = (*world->lights)[i];
            if (!light) continue;
            
            GLenum lightID = GL_LIGHT0 + i;
            glEnable(lightID);
            
            float diffuse[4] = {1.0f, 1.0f, 1.0f, 1.0f};
            float specular[4] = {1.0f, 1.0f, 1.0f, 1.0f};
            float ambient[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            
            glLightfv(lightID, GL_DIFFUSE, diffuse);
            glLightfv(lightID, GL_SPECULAR, specular);
            glLightfv(lightID, GL_AMBIENT, ambient);
        }
    }

    glFrontFace(GL_CW);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Add null checks for the model processing
    // std::cout << "==========Engine DEBUG==========" << std::endl;

    // std::cout << "world : " << world << std::endl;
    // std::cout << "world->root_group : " << world->root_group << std::endl;
    // std::cout << "world->root_group->models : " << world->root_group->models << std::endl;
    // std::cout << "world->root_group->children : " << world->root_group->children << std::endl;
    
    debugWorld(world);

    if (world && world->root_group && world->root_group->children) {
        for (auto c : *world->root_group->children) {
            if (c->models != nullptr){
                for (auto a : *c->models){
                    std::cout << a << std::endl;
                    if (a && a->type == "sphere") {
                        Sphere* sphere = dynamic_cast<Sphere*>(a);
                        if (sphere && a->filename != "") {
                            std::cout << "Esfera" << std::endl;
                            sphere->generateTexCoords(sphere->getSlices(), sphere->getStacks());
                            sphere->loadTexture(sphere->filename.c_str());
                            std::cout << "texture loaded" << std::endl;
                        }
                    }
                    if (a && a->type == "plane") {
                        Plane* plane = dynamic_cast<Plane*>(a);
                        if (plane && a->filename != "") {
                            std::cout << "Plano" << std::endl;
                            plane->generateTexCoords();
                            plane->loadTexture(plane->filename.c_str());
                            std::cout << "texture loaded" << std::endl;
                        }
                    }
                    if (a && a->type == "box") {
                        Box* box = dynamic_cast<Box*>(a);
                        if (box && a->filename != "") {
                            std::cout << "Plano" << std::endl;
                            box->generateTexCoords();
                            box->loadTexture(box->filename.c_str());
                            std::cout << "texture loaded" << std::endl;
                        }
                    }
                    if (a && a->type == "patch") {
                        BezierPatch* patch = dynamic_cast<BezierPatch*>(a);
                        if (patch && a->filename != "") {
                            std::cout << "patch" << std::endl;
                            patch->generateTexCoords();
                            patch->loadTexture(patch->filename.c_str());
                            std::cout << "texture loaded" << std::endl;
                        }
                    }
                    if (a && a->type == "cone") {
                        Cone* cone = dynamic_cast<Cone*>(a);
                        if (cone && a->filename != "") {
                            std::cout << "cone" << std::endl;
                            cone->generateTexCoords();
                            cone->loadTexture(cone->filename.c_str());
                            std::cout << "texture loaded" << std::endl;
                        }
                    }
                }
            }
            if (c->children != nullptr && c->children){
                for (auto d : *c->children){
                    for(auto a : *d->models){
                            std::cout << a << std::endl;
                            if (a && a->type == "sphere") {
                                Sphere* sphere = dynamic_cast<Sphere*>(a);
                                if (sphere && a->filename != "") {
                                    std::cout << "Esfera" << std::endl;
                                    sphere->generateTexCoords(sphere->getSlices(), sphere->getStacks());
                                    sphere->loadTexture(sphere->filename.c_str());
                                    std::cout << "texture loaded" << std::endl;
                                }
                            }
                            if (a && a->type == "plane") {
                                Plane* plane = dynamic_cast<Plane*>(a);
                                if (plane && a->filename != "") {
                                    std::cout << "Plano" << std::endl;
                                    plane->generateTexCoords();
                                    plane->loadTexture(plane->filename.c_str());
                                    std::cout << "texture loaded" << std::endl;
                                }
                            }
                            if (a && a->type == "box") {
                                Box* box = dynamic_cast<Box*>(a);
                                if (box && a->filename != "") {
                                    std::cout << "Plano" << std::endl;
                                    box->generateTexCoords();
                                    box->loadTexture(box->filename.c_str());
                                    std::cout << "texture loaded" << std::endl;
                                }
                            }
                            if (a && a->type == "patch") {
                                BezierPatch* patch = dynamic_cast<BezierPatch*>(a);
                                if (patch && a->filename != "") {
                                    std::cout << "patch" << std::endl;
                                    patch->generateTexCoords();
                                    patch->loadTexture(patch->filename.c_str());
                                    std::cout << "texture loaded" << std::endl;
                                }
                            }
                            if (a && a->type == "cone") {
                                Cone* cone = dynamic_cast<Cone*>(a);
                                if (cone && a->filename != "") {
                                    std::cout << "cone" << std::endl;
                                    cone->generateTexCoords();
                                    cone->loadTexture(cone->filename.c_str());
                                    std::cout << "texture loaded" << std::endl;
                                }
                            }
                        }
                    }
                }
            }
        std::cout << "================================" << std::endl;
    }
}


int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <model_file>" << std::endl;
        return 1;
    }

    srand((unsigned)time(nullptr));
    // parse the XML scene file
    world = parseFile(argv[1]);
    if (!world) {
        std::cerr << "Failed to parse world file" << std::endl;
        return 1;
    }

    radius = sqrt(pow(world->camera->lookAt->x - world->camera->position->x,2) + 
    pow(world->camera->lookAt->y - world->camera->position->y,2) + 
    pow(world->camera->lookAt->z - world->camera->position->z,2));

    
    // Compute the sideAngle (alpha) 
    float hipo = sqrt(pow(world->camera->position->x - world->camera->lookAt->x,2) + pow(world->camera->position->z - world->camera->lookAt->z,2));
    
    std::cout << "lookAtx: " << world->camera->lookAt->x << std::endl;
    std::cout << "positionx: " << world->camera->position->x << std::endl;
    std::cout << "hipo: " << hipo << std::endl;
    
    sideAngle = atan2(world->camera->lookAt->z - world->camera->position->z, 
        world->camera->lookAt->x - world->camera->position->x);

    std::cout << "First sideAngle: " << 20 * sideAngle/M_PI << std::endl;
    
    // Compute the upAngle (beta)
    float co = hipo;//world->camera->position->y - world->camera->lookAt->y;
    float ca = world->camera->position->y - world->camera->lookAt->y;//hipo;
    upAngle = atan2(co,ca) - M_PI_2;

    std::cout << "Up Angle: " << upAngle * 20 / M_PI << std::endl;



    // initialize GLUT
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(world->window->width, world->window->height);
    glutCreateWindow("3D Engine");

    GLenum glew_status = glewInit();
    if (glew_status != GLEW_OK) {
        std::cerr << "ERROR initializing GLEW: " << glewGetErrorString(glew_status) << std::endl;
        return 1;
    }


    // glEnable(GL_DEPTH_TEST);
    // glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    // register callback functions
    glutDisplayFunc(display);
    glutReshapeFunc(changeSize);
    glutSpecialFunc(rotate);
    glutKeyboardFunc(normal);
    glutIdleFunc(idle);
    
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    
    
    initGL();
    
    // setup VBO's
    if (world->root_group) {
        setupFigureBuffers(world->root_group);
    }

    // additional OpenGL setup
    // glEnable(GL_DEPTH_TEST);
    // glEnable(GL_CULL_FACE);
    // glFrontFace(GL_CW);
    // glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);

    glutPostRedisplay();
    glutMainLoop();

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);

    delete front;
    delete right;

    return 0;
}