#pragma once
#include <DrawingWindow.h>
#include <ModelTriangle.h>
#include <glm/glm.hpp>
#include <Colour.h>
#include <Utils.h>

class RayTracedRenderer {
public:
    static void draw(DrawingWindow& window, glm::vec3 cameraPosition, const glm::mat3& cameraOrientation, int renderNum, std::string
                     objFileName, std::string
                     mtlFileName, bool hardShadows);
};
