#include "../include/Parser.h"
#include "../include/Figure.h"
#include "../include/tinyxml2.h"
#include "../include/Plane.h"
#include "../include/Cone.h"
#include "../include/Box.h"
#include "../include/Sphere.h"
#include "../include/BezierPatch.h"
#include <iostream>
#include <fstream>

std::string getFigureType(const char * filename){
	std::string t = "";
	std::ifstream file(filename);
	if(file.is_open()){
		file >> t;
		file.close();
		return t;
	} else {
		std::cerr << "File error" << std::endl;
		return "";
	}
	return "";
}

// função recursiva para fazer parsing do grupo-pai e dos grupos-filhos
Group* parse_group(tinyxml2::XMLElement* groupElement) {
    using namespace tinyxml2;

    auto* group = new Group();

    XMLElement* transform_element = groupElement->FirstChildElement("transform");
    if (transform_element) {
        auto* transform = new Transform();

        for (XMLElement* elem = transform_element->FirstChildElement(); elem; elem = elem->NextSiblingElement()) {
            Transformation t{};

            std::string tagName = elem->Value();
            if (tagName == "translate") {
                t.type = 't';
                if (elem->Attribute("time")) {
                    t.time = elem->FloatAttribute("time",0.0f);
                    t.align = elem->BoolAttribute("align",false);

                    // pontos de controlo da curva
                    for (XMLElement* point_elem = elem->FirstChildElement("point"); point_elem; point_elem = point_elem->NextSiblingElement("point")) {
                        Point p{};
                        p.x = point_elem->FloatAttribute("x", 0.0f);
                        p.y = point_elem->FloatAttribute("y", 0.0f);
                        p.z = point_elem->FloatAttribute("z", 0.0f);
                        t.points.push_back(p);
                    }

                    if (t.points.size() < 4) {
                         std::cerr << "PARSER: curve translation requires at least 4 points." << t.points.size() << std::endl;
                         t.time = 0; // desativa a animação
                     }

                } else {
                    // translação "normal"
                    t.x = elem->FloatAttribute("x", 0.0f);
                    t.y = elem->FloatAttribute("y", 0.0f);
                    t.z = elem->FloatAttribute("z", 0.0f);
                }
            }
            else if (tagName == "rotate") {
                t.type = 'r';
                if (elem->Attribute("time")) {
                    t.time = elem->FloatAttribute("time", 0.0f);
                    t.x = elem->FloatAttribute("x", 0.0f);
                    t.y = elem->FloatAttribute("y", 0.0f);
                    t.z = elem->FloatAttribute("z", 0.0f);
                } else {
                    // rotação "normal"
                    t.angle = elem->FloatAttribute("angle", 0.0f);
                    t.x = elem->FloatAttribute("x", 0.0f);
                    t.y = elem->FloatAttribute("y", 0.0f);
                    t.z = elem->FloatAttribute("z", 0.0f);
                }
            }
            else if (tagName == "scale") {
                t.type = 's';
                t.x = elem->FloatAttribute("x", 1.0f);
                t.y = elem->FloatAttribute("y", 1.0f);
                t.z = elem->FloatAttribute("z", 1.0f);
            }
             if (t.type == 't' || t.type == 'r' || t.type == 's') {
                 transform->transformations.push_back(t);
             }
        }

        group->transform = transform;
    }

    // models
    XMLElement* models_element = groupElement->FirstChildElement("models");
    if (models_element) {
        group->models = new std::vector<Figure*>();

        for (XMLElement* model_element = models_element->FirstChildElement("model");
             model_element;
             model_element = model_element->NextSiblingElement("model")) {

            const char* filename = model_element->Attribute("file");
            if (!filename) {
                std::cerr << "model tag missing 'file' attribute." << std::endl;
                continue;
            }

            std::string type = getFigureType(model_element->Attribute("file"));

            Figure * f = nullptr;

            if (type == "plane") {
                Plane* p = new Plane();
                p->load(model_element->Attribute("file"));
                // group->models->push_back(p);
                f = p;
            }
            else if (type == "box") {
                Box* b = new Box();
                b->load(model_element->Attribute("file"));
                // group->models->push_back(b);
                f = b;
            }
            else if (type == "cone") {
                Cone* c = new Cone();
                c->load(model_element->Attribute("file"));
                // group->models->push_back(c);
                f = c;
            }
            else if (type == "sphere") {
                Sphere* s = new Sphere();
                s->load(model_element->Attribute("file"));
                // group->models->push_back(s);
                f = s;
            }
            else if (type == "patch") {
                std::cout << "loading patch file " << filename << std::endl;
                BezierPatch* patch = new BezierPatch();
                patch->load(filename);
                // group->models->push_back(patch);
                f = patch;
            }

            // Load texture
            XMLElement * texture = model_element->FirstChildElement("texture");
            if(texture){
                std::string texFile = texture->Attribute("file");
                f->filename = texFile;
                // f->loadTexture(texFile.c_str());
                std::cout << "Textures filename : " << f->filename << std::endl;
            } else {
                filename = "";
            }

            // Load colors
            XMLElement * color = model_element->FirstChildElement("color");
            if(color){
                XMLElement * diffuse = color->FirstChildElement("diffuse");
                if(diffuse){
                    f->diffuse.push_back(diffuse->FloatAttribute("R") / 255);
                    f->diffuse.push_back(diffuse->FloatAttribute("G") / 255);
                    f->diffuse.push_back(diffuse->FloatAttribute("B") / 255);
                }
                XMLElement * ambient = color->FirstChildElement("ambient");
                if(ambient){
                    f->ambient.push_back(ambient->FloatAttribute("R") / 255);
                    f->ambient.push_back(ambient->FloatAttribute("G") / 255);
                    f->ambient.push_back(ambient->FloatAttribute("B") / 255);
                }
                XMLElement * specular = color->FirstChildElement("specular");
                if(specular){
                    f->specular.push_back(specular->FloatAttribute("R") / 255);
                    f->specular.push_back(specular->FloatAttribute("G") / 255);
                    f->specular.push_back(specular->FloatAttribute("B") / 255);
                }
                XMLElement * emissive = color->FirstChildElement("emissive");
                if(emissive){
                    f->emissive.push_back(emissive->FloatAttribute("R") / 255);
                    f->emissive.push_back(emissive->FloatAttribute("G") / 255);
                    f->emissive.push_back(emissive->FloatAttribute("B") / 255);
                }
                XMLElement * shininess = color->FirstChildElement("shininess");
                if(shininess){
                    f->shininess = shininess->FloatAttribute("value");
                }
            }

            group->models->push_back(f);
        }
    }

    // grupos-filho recursivamente
    for (XMLElement* child_group_element = groupElement->FirstChildElement("group");
         child_group_element;
         child_group_element = child_group_element->NextSiblingElement("group")) {

        Group* child_group = parse_group(child_group_element);
        if (child_group) {
            if (!group->children) {
                group->children = new std::vector<Group*>();
            }
            group->children->push_back(child_group);
        }
    }

    return group;
}

World* parseFile(const char* filename) {
    using namespace tinyxml2;
    XMLDocument document;

    if (document.LoadFile(filename) != XML_SUCCESS) {
        std::cerr << "ERROR: when reading file!" << std::endl;
        return nullptr;
    }

    XMLElement* world = document.FirstChildElement("world");
    if (!world) {
        std::cerr << "<world> tag not found!" << std::endl;
        return nullptr;
    }

    XMLElement* window = world->FirstChildElement("window");
    Window* windowStruct = new Window;
    if (window) {
        windowStruct->width = window->IntAttribute("width");
        windowStruct->height = window->IntAttribute("height");
        std::cout << "Window: " << windowStruct->width << "x" << windowStruct->height << std::endl;
    } else {
        windowStruct->width = 500;
        windowStruct->height = 500;
        std::cout << "Window: " << windowStruct->width << "x" << windowStruct->height << std::endl;
    }

    XMLElement* camera = world->FirstChildElement("camera");
    Position* pos = nullptr;
    LookAt* l = nullptr;
    Up* u = nullptr;
    Projection* proj = nullptr;

    if (camera) {
        // position
        XMLElement* position = camera->FirstChildElement("position");
        if (position) {
            pos = new Position;
            pos->x = position->FloatAttribute("x", 0);
            pos->y = position->FloatAttribute("y", 0);
            pos->z = position->FloatAttribute("z", 0);
            std::cout << "Camera Position: (" << pos->x << ", " << pos->y << ", " << pos->z << ")" << std::endl;
        }

        // lookat
        XMLElement* lookAt = camera->FirstChildElement("lookAt");
        if (lookAt) {
            l = new LookAt;
            l->x = lookAt->FloatAttribute("x", 0);
            l->y = lookAt->FloatAttribute("y", 0);
            l->z = lookAt->FloatAttribute("z", 0);
            std::cout << "Camera LookAt: (" << l->x << ", " << l->y << ", " << l->z << ")" << std::endl;
        }

        // up
        XMLElement* up = camera->FirstChildElement("up");
        if (up) {
            u = new Up;
            u->x = up->FloatAttribute("x", 0);
            u->y = up->FloatAttribute("y", 1);
            u->z = up->FloatAttribute("z", 0);
            std::cout << "Camera Up: (" << u->x << ", " << u->y << ", " << u->z << ")" << std::endl;
        }

        // projection
        XMLElement* projection = camera->FirstChildElement("projection");
        if (projection) {
            proj = new Projection;
            proj->fov = projection->FloatAttribute("fov", 45.0f);
            proj->near = projection->FloatAttribute("near", 0.1f);
            proj->far = projection->FloatAttribute("far", 100.0f);
            std::cout << "Projection: FOV=" << proj->fov << ", Near=" << proj->near << ", Far=" << proj->far << std::endl;
        }
    }

    Camera* cam = new Camera;
    cam->position = pos;
    cam->lookAt = l;
    cam->up = u;
    cam->projection = proj;

    XMLElement * lights = world->FirstChildElement("lights");
    std::vector<Light*>* lights_struct = nullptr;
    if(lights){
        lights_struct = new std::vector<Light*>;
        for(XMLElement * light = lights->FirstChildElement("light");
        light;
        light = light->NextSiblingElement("light")){
            Light * t = new struct Light;
            t->type = light->Attribute("type");
            if(light->Attribute("posX")){
                t->pos.push_back(light->FloatAttribute("posX"));
                t->pos.push_back(light->FloatAttribute("posY"));
                t->pos.push_back(light->FloatAttribute("posZ"));
            }
            if(light->Attribute("posx")){
                t->pos.push_back(light->FloatAttribute("posx"));
                t->pos.push_back(light->FloatAttribute("posy"));
                t->pos.push_back(light->FloatAttribute("posz"));
            }
            if(light->Attribute("dirX")){
                t->dir.push_back(light->FloatAttribute("dirX"));
                t->dir.push_back(light->FloatAttribute("dirY"));
                t->dir.push_back(light->FloatAttribute("dirZ"));
            }
            if(light->Attribute("dirx")){
                t->dir.push_back(light->FloatAttribute("dirx"));
                t->dir.push_back(light->FloatAttribute("diry"));
                t->dir.push_back(light->FloatAttribute("dirz"));
            }
            if(light->Attribute("cutoff")) t->cutoff = light->FloatAttribute("cutoff");
            else t->cutoff = 0;
            lights_struct->push_back(t);
            std::cout << t->type << std::endl;
            for(auto a : t->pos) std::cout << "pos" << a << std::endl;
            for(auto a : t->dir) std::cout << "dir" << a << std::endl;
            std::cout << "cutoff" << t->cutoff << std::endl;
        }
    }




    XMLElement* root_group_element = world->FirstChildElement("group");
    Group* root_group = nullptr;

    if (root_group_element) {
        root_group = parse_group(root_group_element);
    }

    World* w = new World();
    w->window = windowStruct;
    w->camera = cam;
    w->root_group = root_group;
    w->lights = lights_struct;

    return w;
}




// #include <iostream>
#include <iomanip>

void debugGroup(const Group* group, int indent = 0) {
    if (!group) {
        std::cout << std::string(indent, ' ') << "Group: nullptr\n";
        return;
    }

    // Print indentation
    std::string indentStr(indent, ' ');
    
    std::cout << indentStr << "Group:\n";
    
    // Print transformations
    if (group->transform) {
        std::cout << indentStr << "  Transformations:\n";
        for (const auto& trans : group->transform->transformations) {
            std::cout << indentStr << "    Type: " << trans.type << "\n";
            std::cout << indentStr << "    Params: x=" << trans.x << " y=" << trans.y << " z=" << trans.z;
            if (trans.type == 'r') std::cout << " angle=" << trans.angle;
            std::cout << "\n";
            
            if (trans.isAnimated()) {
                std::cout << indentStr << "    Animation: time=" << trans.time << " align=" << trans.align << "\n";
                std::cout << indentStr << "    Control Points:\n";
                for (const auto& point : trans.points) {
                    std::cout << indentStr << "      (" << point.x << ", " << point.y << ", " << point.z << ")\n";
                }
            }
        }
    } else {
        std::cout << indentStr << "  Transformations: nullptr\n";
    }
    
    // Print models
    if (group->models) {
        std::cout << indentStr << "  Models (" << group->models->size() << "):\n";
        for (const auto& model : *group->models) {
            std::cout << indentStr << "    Type: " << model->type << "\n";
            std::cout << indentStr << "    Vertices: " << model->vertices.size()/3 << "\n";
            std::cout << indentStr << "    Indices: " << model->indices.size() << "\n";
            std::cout << indentStr << "    Filename: " << model->filename << "\n";
            
            // Print material properties if they exist
            if (!model->diffuse.empty()) {
                std::cout << indentStr << "    Diffuse: (" 
                          << model->diffuse[0] << ", " 
                          << model->diffuse[1] << ", " 
                          << model->diffuse[2] << ")\n";
            }
            if (!model->ambient.empty()) {
                std::cout << indentStr << "    Ambient: (" 
                          << model->ambient[0] << ", " 
                          << model->ambient[1] << ", " 
                          << model->ambient[2] << ")\n";
            }
            if (!model->specular.empty()) {
                std::cout << indentStr << "    Specular: (" 
                          << model->specular[0] << ", " 
                          << model->specular[1] << ", " 
                          << model->specular[2] << ")\n";
            }
            if (!model->emissive.empty()) {
                std::cout << indentStr << "    Emissive: (" 
                          << model->emissive[0] << ", " 
                          << model->emissive[1] << ", " 
                          << model->emissive[2] << ")\n";
            }
            std::cout << indentStr << "    Shininess: " << model->shininess << "\n";
            
            if (!model->texCoord.empty()) {
                std::cout << indentStr << "    Texture coordinates: " << model->texCoord.size()/2 << "\n";
            }
        }
    } else {
        std::cout << indentStr << "  Models: nullptr\n";
    }
    
    // Print children recursively
    if (group->children) {
        std::cout << indentStr << "  Children (" << group->children->size() << "):\n";
        for (const auto& child : *group->children) {
            debugGroup(child, indent + 4);
        }
    } else {
        std::cout << indentStr << "  Children: nullptr\n";
    }
}

void debugWorld(const World* world) {
    if (!world) {
        std::cout << "World: nullptr\n";
        return;
    }
    
    std::cout << "World:\n";
    
    // Print window settings
    if (world->window) {
        std::cout << "  Window:\n";
        std::cout << "    Width: " << world->window->width << "\n";
        std::cout << "    Height: " << world->window->height << "\n";
    } else {
        std::cout << "  Window: nullptr\n";
    }
    
    // Print camera settings
    if (world->camera) {
        std::cout << "  Camera:\n";
        if (world->camera->position) {
            std::cout << "    Position: (" << world->camera->position->x << ", " 
                      << world->camera->position->y << ", " 
                      << world->camera->position->z << ")\n";
        }
        if (world->camera->lookAt) {
            std::cout << "    LookAt: (" << world->camera->lookAt->x << ", " 
                      << world->camera->lookAt->y << ", " 
                      << world->camera->lookAt->z << ")\n";
        }
        if (world->camera->up) {
            std::cout << "    Up: (" << world->camera->up->x << ", " 
                      << world->camera->up->y << ", " 
                      << world->camera->up->z << ")\n";
        }
        if (world->camera->projection) {
            std::cout << "    Projection:\n";
            std::cout << "      FOV: " << world->camera->projection->fov << "\n";
            std::cout << "      Near: " << world->camera->projection->near << "\n";
            std::cout << "      Far: " << world->camera->projection->far << "\n";
        }
    } else {
        std::cout << "  Camera: nullptr\n";
    }
    
    // Print lights
    if (world->lights) {
        std::cout << "  Lights (" << world->lights->size() << "):\n";
        for (const auto& light : *world->lights) {
            std::cout << "    Type: " << light->type << "\n";
            if (!light->pos.empty()) {
                std::cout << "    Position: (" << light->pos[0] << ", " 
                          << light->pos[1] << ", " << light->pos[2] << ")\n";
            }
            if (!light->dir.empty()) {
                std::cout << "    Direction: (" << light->dir[0] << ", " 
                          << light->dir[1] << ", " << light->dir[2] << ")\n";
            }
            std::cout << "    Cutoff: " << light->cutoff << "\n";
        }
    } else {
        std::cout << "  Lights: nullptr\n";
    }
    
    // Print the group hierarchy
    std::cout << "  Scene Graph:\n";
    if (world->root_group) {
        debugGroup(world->root_group, 4);
    } else {
        std::cout << "    Root Group: nullptr\n";
    }
}