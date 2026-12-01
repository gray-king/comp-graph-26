#pragma once

#include "Renderer.h"
#include <CanvasTriangle.h>

class RasterisedRenderer: public Renderer {
    public:
        void draw(DrawingWindow &window) override;
};

void drawStrokedTriangle(CanvasTriangle triangle, Colour colour, DrawingWindow &window);
std::vector<std::vector<float>> drawFilledTriangle(CanvasTriangle triangle, Colour colour, DrawingWindow &window, std::vector<std::vector<float>> depthBuffer);