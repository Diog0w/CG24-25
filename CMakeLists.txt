cmake_minimum_required(VERSION 3.5)

# project name
PROJECT(engine)

if (NOT APPLE)
    if (WIN32)
        set(TOOLKITS_FOLDER "" CACHE PATH "Path to toolkits folder")
        include_directories(
            ${TOOLKITS_FOLDER}/glew
            ${TOOLKITS_FOLDER}/glut
            ${TOOLKITS_FOLDER}/devil)
        link_directories(
            ${TOOLKITS_FOLDER}/glew
            ${TOOLKITS_FOLDER}/glut
            ${TOOLKITS_FOLDER}/devil)
    else(WIN32)
        find_package(GLEW REQUIRED)
        include_directories(${GLEW_INCLUDE_DIRS})
        link_libraries(${GLEW_LIBRARIES})
    endif(WIN32)
endif(NOT APPLE)

if (NOT WIN32)
    find_package(GLUT REQUIRED)
    include_directories(${GLUT_INCLUDE_DIR})
    link_directories(${GLUT_LIBRARY_DIRS})
    add_definitions(${GLUT_DEFINITIONS})

    find_package(DevIL REQUIRED)
    link_libraries(${IL_LIBRARIES} )
    include_directories(ยง{IL_INCLUDE_DIR})
endif(NOT WIN32)

set(OpenGL_GL_PREFERENCE LEGACY)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

add_executable(generator
        src/Figure.cpp
        src/Plane.cpp
        src/Box.cpp
        src/Cone.cpp
        src/Sphere.cpp
        src/BezierPatch.cpp
        src/Generator.cpp
)

add_executable(${PROJECT_NAME}
        src/Figure.cpp
        src/Plane.cpp
        src/Box.cpp
        src/Cone.cpp
        src/Sphere.cpp
        src/BezierPatch.cpp
        src/Engine.cpp
        src/Parser.cpp
        src/tinyxml2.cpp
)

# enable more warnings (optional)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic -g)

find_package(OpenGL REQUIRED)
if(NOT OPENGL_FOUND)
    message(ERROR "OPENGL not found!")
endif()



# GLEW
find_package(GLEW REQUIRED)
include_directories(${GLEW_INCLUDE_DIRS})
link_directories(${GLEW_LIBRARY_DIRS})
add_definitions(${GLEW_DEFINITIONS})

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-deprecated")

find_package(GLUT REQUIRED)
include_directories(${GLUT_INCLUDE_DIR})
link_directories(${GLUT_LIBRARY_DIRS})
add_definitions(${GLUT_DEFINITIONS})

if(WIN32)
    message(STATUS "configuring for Windows")

    set(TOOLKITS_FOLDER "" CACHE PATH "Path to Toolkits folder")

    if (NOT EXISTS "${TOOLKITS_FOLDER}/glut/GL/glut.h" OR NOT EXISTS "${TOOLKITS_FOLDER}/glut/glut32.lib")
        message(ERROR ": GLUT not found")
    endif()

    include_directories(${TOOLKITS_FOLDER}/glut)
    target_link_libraries(generator ${OPENGL_LIBRARIES} ${GLEW_LIBRARIES} ${TOOLKITS_FOLDER}/glut/glut32.lib)
    target_link_libraries(engine ${OPENGL_LIBRARIES} ${GLEW_LIBRARIES} ${TOOLKITS_FOLDER}/glut/glut32.lib)

    if (EXISTS "${TOOLKITS_FOLDER}/glut/glut32.dll")
        file(COPY ${TOOLKITS_FOLDER}/glut/glut32.dll DESTINATION ${CMAKE_BINARY_DIR})
    endif()
else()
    message(STATUS "configuring for Linux or macOS")

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

    target_link_libraries(generator ${OPENGL_LIBRARIES} ${GLEW_LIBRARIES} ${GLUT_LIBRARIES})
    target_link_libraries(engine ${OPENGL_LIBRARIES} ${GLEW_LIBRARIES} ${GLUT_LIBRARIES})

    if(NOT GLUT_FOUND)
        message(ERROR ": GLUT not found!")
    endif()
endif()
