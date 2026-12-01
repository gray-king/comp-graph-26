#pragma once

#include "RasterisedRenderer.h"
#include <CanvasPoint.h>
#include <Colour.h>
#include <CanvasTriangle.h>
#include <algorithm>
#include <TextureMap.h>

// to use last week's stuff ;)
#include "ColourSpectrumRenderer.h"

// TASK 2: line drawing

// this is like a more task-appropriate version of last week's interpolation
// based on what was on the slides for this week
std::vector<CanvasPoint> findLine(CanvasPoint from, CanvasPoint to) {
    float xDiff = to.x - from.x;
    float yDiff = to.y - from.y;
    float depthDiff = to.depth - from.depth;
    int numberOfSteps = static_cast<int>(std::ceil(std::max(std::abs(xDiff), std::abs(yDiff))));
    std::vector<CanvasPoint> returnVec;

    float xStepSize = xDiff/numberOfSteps;
    float yStepSize = yDiff/numberOfSteps;
    float depthStepSize = depthDiff/numberOfSteps;

    for (int i = 0; i<=numberOfSteps; i++) {
        float x = from.x + (xStepSize*i);
        float y = from.y + (yStepSize*i);

        // ACCOUNT FOR DEPTH
        float depth = from.depth + (depthStepSize*i);
        CanvasPoint toAddToReturn = CanvasPoint(x,y);
        toAddToReturn.depth = depth;

        returnVec.push_back(toAddToReturn);
    }

    return returnVec;
}

void drawLine(CanvasPoint from, CanvasPoint to, uint32_t formatColour, DrawingWindow &window) {

    std::vector<CanvasPoint> lineCoords = findLine(from, to);

    for (int i=0; i < lineCoords.size(); i++) {
        window.setPixelColour(round(lineCoords[i].x), round(lineCoords[i].y), formatColour);
    }
}

// -----------------------------------------------

// TASK 3: stroked triangles
void drawStrokedTriangle(CanvasTriangle triangle, Colour colour, DrawingWindow &window) {
    uint32_t formatColour = (255 << 24) + (colour.red << 16) + (colour.green << 8) + colour.blue;
    // draw v0 to v1
    drawLine(triangle.v0(), triangle.v1(), formatColour, window);
    // v1 to v2
    drawLine(triangle.v1(), triangle.v2(), formatColour, window);
    // finally, v2 to v0
    drawLine(triangle.v2(), triangle.v0(), formatColour, window);
}

// -----------------------------------------------

// TASK 4: FILLED triangles... ee-yikes!!!!!!

CanvasPoint linearInterpolation(CanvasPoint topPoint, CanvasPoint middlePoint, CanvasPoint bottomPoint) {
    float fraction = (middlePoint.y - topPoint.y) / (bottomPoint.y - topPoint.y);
    float extraX = topPoint.x + fraction*(bottomPoint.x - topPoint.x);

    // ACCOUNT FOR DEPTH
    CanvasPoint toReturn = CanvasPoint(extraX, middlePoint.y);
    toReturn.depth = topPoint.depth + fraction*(bottomPoint.depth-topPoint.depth);

    return toReturn;
}

std::vector<std::vector<float>> rasteriseTriangle(CanvasPoint v0, CanvasPoint v1, CanvasPoint v2, uint32_t formatColour, DrawingWindow &window, std::vector<std::vector<float>> depthBuffer) {

    // make sure lines go left to right,, i.e. v1.x < v2.x
    if (v1.x > v2.x) {
        std::swap(v1, v2);
    }

    std::vector<CanvasPoint> leftLine = findLine(v0, v1);

    for (int i = 0; i < leftLine.size(); i++) { // for each point on the line

        // find point on other line
        CanvasPoint otherPoint = linearInterpolation(v0, leftLine[i], v2);
        std::vector<CanvasPoint> horizontalLine = findLine(leftLine[i], otherPoint);

        for (int j = 0; j < horizontalLine.size(); j++) {

            // before accessing depthBuffer, check current pixel is on the screen
            if (horizontalLine[j].x >= 0 && horizontalLine[j].x < window.width && horizontalLine[j].y >= 0 && horizontalLine[j].y < window.height) {

                // only draw pixel if it is closer to us
                if (horizontalLine[j].depth > depthBuffer[horizontalLine[j].y][horizontalLine[j].x]) {
                    window.setPixelColour(horizontalLine[j].x, horizontalLine[j].y, formatColour);
                    depthBuffer[horizontalLine[j].y][horizontalLine[j].x] = horizontalLine[j].depth;
                }
            }
        }
    }

    return depthBuffer;
}

std::vector<CanvasPoint> findTriVertices(CanvasTriangle triangle) {
    // DIVIDE TRIANGLE INTO 2
    // sort vertices by vertical height
    std::vector<CanvasPoint> triangleVertices = {triangle.v0(), triangle.v1(), triangle.v2()};
    std::sort(triangleVertices.begin(), triangleVertices.end(), [](const CanvasPoint &a, const CanvasPoint &b)
        { return a.y < b.y; });
    // ordered (highest point, middle point, lowest point) of triangle

    CanvasPoint v0 = triangleVertices[0];
    CanvasPoint v1 = triangleVertices[1];
    CanvasPoint v2 = triangleVertices[2];

    // find extra point (v3) coords
    // as a percentage / fraction of the x distance b/t v2 and v0
    // for the x coord
    // y is the same as v1
    CanvasPoint v3 = linearInterpolation(v0,v1,v2);

    return std::vector<CanvasPoint> {v0,v1,v2,v3};
}

std::vector<std::vector<float>> drawFilledTriangle(CanvasTriangle triangle, Colour colour, DrawingWindow &window, std::vector<std::vector<float>> depthBuffer){

    uint32_t formatColour = (255 << 24) + (colour.red << 16) + (colour.green << 8) + colour.blue;

    std::vector<CanvasPoint> triangleVertices = findTriVertices(triangle);
    CanvasPoint v0 = triangleVertices[0];
    CanvasPoint v1 = triangleVertices[1];
    CanvasPoint v2 = triangleVertices[2];
    CanvasPoint v3 = triangleVertices[3];

    // rasterise triangles
    if (v1.x < v3.x) {
        depthBuffer = rasteriseTriangle(v0, v1, v3, formatColour, window, depthBuffer);
        depthBuffer = rasteriseTriangle(v2, v1, v3, formatColour, window, depthBuffer);
    } else {
        depthBuffer = rasteriseTriangle(v0, v3, v1, formatColour, window, depthBuffer);
        depthBuffer = rasteriseTriangle(v2, v3, v1, formatColour, window, depthBuffer);
    }

    // draw white outline
    // drawStrokedTriangle(triangle, Colour(255,255,255), window);

    return depthBuffer;
}

// -----------------------------------------------

// TASK 5: texture mapping

uint32_t mapTextureToPoint(CanvasPoint point, TextureMap texture) {
    // ai assisted here ;-; So many little maths-related bugs........
    // Prevent out-of-bounds array access due to rounding errors
    int x = std::max(0, std::min(static_cast<int>(std::round(point.x)), static_cast<int>(texture.width - 1)));
    int y = std::max(0, std::min(static_cast<int>(std::round(point.y)), static_cast<int>(texture.height - 1)));

    return texture.pixels[texture.width * y + x];
}

CanvasPoint findTexturePointOfNonVertex(CanvasPoint v0, CanvasPoint v2, CanvasPoint v3) {
    // find v3 TexturePoint
    // need to find proportional distance of v3 along line (v0, v2) ...
    float xDis = (v3.x - v0.x) / (v2.x - v0.x);
    float yDis = (v3.y - v0.y) / (v2.y - v0.y);
    // on texture, find difference in x and y between the corresponding points v0 and v2
    int textureXDiff = v2.texturePoint.x - v0.texturePoint.x;
    int textureYDiff = v2.texturePoint.y - v0.texturePoint.y;
    // find and assign values!
    v3.texturePoint.x = std::round(v0.texturePoint.x + (xDis*textureXDiff));
    v3.texturePoint.y = std::round(v0.texturePoint.y + (yDis*textureYDiff));

    return v3;
}

void rasteriseTextureTriangle(CanvasPoint v0, CanvasPoint v1, CanvasPoint v2, TextureMap texture, DrawingWindow &window) {

    std::vector<CanvasPoint> line1 = findLine(v0, v1);

    for (size_t i = 0; i < line1.size(); i++) {
        CanvasPoint startPoint = CanvasPoint(std::round(line1[i].x), std::round(line1[i].y));
        CanvasPoint endPoint = linearInterpolation(v0, startPoint, v2);

        // map screen points to their corresponding texture coordinates
        startPoint = findTexturePointOfNonVertex(v0, v1, startPoint);
        endPoint = findTexturePointOfNonVertex(v0, v2, endPoint);

        std::vector<float> textureXLine = interpolateSingleFloats(startPoint.texturePoint.x, endPoint.texturePoint.x, endPoint.x-startPoint.x+1);
        std::vector<float> textureYLine = interpolateSingleFloats(startPoint.texturePoint.y, endPoint.texturePoint.y, endPoint.x-startPoint.x+1);

        for (int j = 0; j <= endPoint.x - startPoint.x; j++) {
            uint32_t pixelColour = mapTextureToPoint(CanvasPoint(std::round(textureXLine[j]), std::round(textureYLine[j])), texture);
            window.setPixelColour(startPoint.x + j, startPoint.y, pixelColour);
        }
    }
}

void drawTexturedTriangle(CanvasTriangle triangle, TextureMap texture, DrawingWindow &window) {

    std::vector<CanvasPoint> triangleVertices = findTriVertices(triangle);
    CanvasPoint v0 = triangleVertices[0];
    CanvasPoint v1 = triangleVertices[1];
    CanvasPoint v2 = triangleVertices[2];
    CanvasPoint v3 = triangleVertices[3]; // no TexturePoint assigned yet..

    // find v3 TexturePoint
    v3 = findTexturePointOfNonVertex(v0, v2, v3);

    // now that that's done, we can rasterise triangles
    if (v1.x < v3.x) {
        rasteriseTextureTriangle(v0, v1, v3, texture, window);
        rasteriseTextureTriangle(v2, v1, v3, texture, window);
    } else {
        rasteriseTextureTriangle(v0, v3, v1, texture, window);
        rasteriseTextureTriangle(v2, v3, v1, texture, window);
    }

    // draw white outline
    // drawStrokedTriangle(triangle, Colour(255,255,255), window);

}


// -----------------------------------------------


void RasterisedRenderer::draw(DrawingWindow &window){
    window.clearPixels();

    // task 2
    //drawLine(CanvasPoint (0,0), CanvasPoint ((window.width)/2, (window.height)/2), Colour (255,255,255), window); // top left to centre
    //drawLine(CanvasPoint (window.width,0), CanvasPoint ((window.width)/2, (window.height)/2), Colour (255,255,255), window); // top right to centre
    //drawLine(CanvasPoint ((window.width)/2,0), CanvasPoint ((window.width)/2, (window.height)), Colour (255,255,255), window); // vertical line down the middle
    //drawLine(CanvasPoint ((window.width)/3,(window.height)/2), CanvasPoint (((window.width)/3)*2, (window.height)/2), Colour (255,255,255), window); // horizontal 1/3rd to 2/3rd, centered horizontally/vertically

    // task 5
    CanvasPoint v0 = CanvasPoint(160,10);
    v0.texturePoint.x = 195;
    v0.texturePoint.y = 5;

    CanvasPoint v1 = CanvasPoint(300,230);
    v1.texturePoint.x = 395;
    v1.texturePoint.y = 380;

    CanvasPoint v2 = CanvasPoint(10,150);
    v2.texturePoint.x = 65;
    v2.texturePoint.y = 330;

    drawTexturedTriangle(CanvasTriangle(v0, v1, v2), TextureMap("../texture.ppm"),window);

    // this works... finally done with this worksheet... yippee...!!
}