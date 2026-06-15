#include <vector>
#include <string>
#ifndef FIGURE_H
#define FIGURE_H
#ifdef __APPLE__
#include <GLUT/glut.h>
#else //
#include <GL/glew.h>
#include <GL/glut.h>
#endif //

struct Point {
	float x,y,z;
};

class Figure{
    public:
        std::string type = "null";
        std::vector<float> vertices;
        std::vector<unsigned int> indices;
		GLuint vertexB = 0;
		GLuint indexB = 0;
		int indexCount = 0;

        std::vector<float> normals;
        GLuint normalsB = 0;

        std::vector<float> diffuse;
        std::vector<float> ambient;
        std::vector<float> specular;
        std::vector<float> emissive;
        float shininess;

        std::string filename;
        std::vector<float> texCoord;
        float width,height;
        GLuint texture; 
        GLuint texID;

		void setupBuffers();
		virtual ~Figure();
        Figure();

        /// @brief Loads the type of the figure specified on the file
        /// @param file Input stream of the file already opened
        void loadType(std::ifstream&);

        /// @brief Loads the vectors from the file to memory
        /// @param file Input stream of the file already opened
        void loadVectors(std::ifstream&);

        /// @brief Writes the figure type to a file
        /// @param file Output stream of a file already opened
        void saveType(std::ofstream&);

        /// @brief Writes the figure vectors to a file
        /// @param file Output stream of a file already opened
        void saveVectors(std::ofstream&);

        void load(const char *);

        void loadTexture(const char *);
};

#endif