#pragma once
#include <DrawingWindow.h>
#include <ModelTriangle.h>
#include <glm/glm.hpp>
#include <Colour.h>
#include <Utils.h>
#include <TextureMap.h>
#include <tuple>

class Week4Renderer {
   public:
    static void draw(DrawingWindow& window, glm::vec3 cameraPosition, const glm::mat3& cameraOrientation, int renderNum, std::string objFileName, std
                     ::string mtlFileName);
};

std::vector<ModelTriangle> readObjFile(std::string fileName, float scale, std::vector<Colour> palette);
std::tuple<std::vector<Colour>, std::vector<std::tuple<std::string, TextureMap>>> readMtlFile(std::string fileName);