#include "Week4Renderer.h"
#include <iostream>
#include <fstream>
#include "Utils.h"
#include <glm/glm.hpp>
#include <CanvasPoint.h>
#include "glm/gtx/transform.hpp"
#include <algorithm>
#include <utility>
#include <tuple>

// stuff from previous weeks ...

#include "RasterisedRenderer.h"
#include "TextureMap.h"

// GLOBAL VARIABLES
static float focalLength = 3.5;
static int scaleFactor = 160;

// -------------------------------------------------------------------------

// TASK 2: read .obj file and format
std::vector<ModelTriangle> readObjFile(std::string fileName, float scale, std::vector<Colour> palette) {

    std::vector<ModelTriangle> triList;   // to return
    std::string fileLine;                 // to loop through file
    std::ifstream objFile(fileName);      // the file itself

    // list to store vertices as we go through the file
    // note the faces refer to the index starting at !! 1 !! not 0 !
    std::vector<glm::vec3> vertexList;
    std::vector<TexturePoint> textureVertexList;

    Colour curColour; // and colour

    while (std::getline (objFile, fileLine)){
        std::vector<std::string> curLine = split(fileLine, ' ');
        std::vector<glm::vec3> curTriVertices; // reset / initialise curTriVertices
        std::vector<TexturePoint> curTriTextureVertices; // same for this one

        // read vertices
        if (curLine[0] == "v") {
            // NOTE this is where we apply the scale .. so vertexList has scaled vertices from the get-go :)
            vertexList.push_back(scale * glm::vec3(std::stof(curLine[1]), std::stof(curLine[2]), std::stof(curLine[3])));
        }

        // read (PROPORTIONAL/RAW) texture vertices
        else if (curLine[0] == "vt") {
            textureVertexList.push_back(TexturePoint(std::stof(curLine[1]), std::stof(curLine[2])));
        }

        // read faces / triangles
        else if (curLine[0] == "f") {

            bool textureFound = false;

            for (int i = 1; i <= 3; i++) { // each curLine[i] is a reference to an index of the vertices (vec3) list

                // UNTEXTURED / PLAIN COLOUR
                if (curLine[i].back() == '/') {
                    curLine[i].pop_back(); // remove the last character '/' from the ref
                    int curFaceVertexIndex = std::stoi(curLine[i]); // convert to integer from string
                    curTriVertices.push_back(vertexList[curFaceVertexIndex-1]); // find and assign vertices
                }

                // TEXTURED
                else {
                    textureFound = true;
                    std::string intBuildUp;
                    for (int j = 0; j < curLine[i].size(); j++) {
                        if (curLine[i][j] == '/') {
                            int curFaceVertexIndex = std::stoi(intBuildUp);
                            curTriVertices.push_back(vertexList[curFaceVertexIndex-1]);
                            intBuildUp = "";
                        }
                        else {
                            intBuildUp += curLine[i][j];
                        }
                    }
                    // at this point, intBuildUp will contain TEXTURE coords; assign
                    int curFaceTextureIndex = std::stoi(intBuildUp);
                    curTriTextureVertices.push_back(textureVertexList[curFaceTextureIndex-1]);
                }
            }

            auto curTri = ModelTriangle(curTriVertices[0], curTriVertices[1], curTriVertices[2], curColour);

            // assign texture points to triangle if necessary !
            if (textureFound) {
                curTri.texturePoints = {curTriTextureVertices[0], curTriTextureVertices[1], curTriTextureVertices[2]};
            }

            // add the triangle to the list to return
            triList.push_back(curTri);
        }

        // TASK 3 read colours
        else if (curLine[0] == "usemtl") {
            // check if colour and find in palette
            for (int i = 0; i < palette.size(); i++) {
                if (curLine[1] == palette[i].name) {
                    curColour = palette[i]; // and assign
                }
            }

        }
    }

    objFile.close();
    return triList;
}

// -------------------------------------------------------------------------

// TASK 3: read material file
// edited later to account for image textures
std::tuple<std::vector<Colour>, std::vector<std::tuple<std::string, TextureMap>>> readMtlFile(std::string fileName) {

    std::vector<Colour> palette;          // to return
    std::vector<std::tuple<std::string, TextureMap>> textures; // 0 = name, 1 = path
    std::string fileLine;                 // to loop through file
    std::ifstream mtlFile(fileName);      // the file itself

    Colour curColour; // this will change over the course of the function

    std::string potentialTextureName;

    while (std::getline (mtlFile, fileLine)) {

        std::vector<std::string> curLine = split(fileLine, ' ');

        // for names !
        if (curLine[0] == "newmtl") {
            curColour.name = curLine[1];
            potentialTextureName = curLine[1];
        }

        // and for RGB
        else if (curLine[0] == "Kd") {
            curColour.red = std::round(255 * stof(curLine[1]));
            curColour.green = std::round(255 * stof(curLine[2]));
            curColour.blue = std::round(255 * stof(curLine[3]));

            // add colour to palette
            palette.push_back(curColour);
        }

        // for image textures
        else if (curLine[0] == "map_Kd") {
            textures.push_back(std::tuple<std::string, TextureMap>(potentialTextureName, TextureMap("../" + curLine[1])));
        }
    }

    return std::tuple<std::vector<Colour>, std::vector<std::tuple<std::string, TextureMap>>>(palette, textures);
}

// -------------------------------------------------------------------------

// TASK 5: projection in practice 0_0
CanvasPoint projectVertexOntoCanvasPoint(glm::vec3 cameraPosition, glm::mat3 cameraOrientation, glm::vec3 vertexPosition, DrawingWindow &window) {

    glm::vec3 distanceVec = vertexPosition - cameraPosition;
    glm::vec3 adjustedVec = distanceVec * cameraOrientation;

    // u = f*(x/z) + W/2
    float u = focalLength * scaleFactor *(-adjustedVec[0]/adjustedVec[2]) + (window.width/2);
    // v = f*(y/z) + H/2
    float v = focalLength * scaleFactor * (adjustedVec[1]/adjustedVec[2]) + (window.height/2);

    float pointDepth;
    // work out depth
    if (-adjustedVec[2] == 0.0) {
        pointDepth = 0.0;
    } else {
        pointDepth = 1/(-adjustedVec[2]);
    }

    return CanvasPoint(u,v, pointDepth);
}

// -------------------------------------------------------------------------

// TASK 6: display pointcloud
// --> TASK 7: wireframe !
// --> TASK 8: rasterised render !!!
void showModel(std::vector<ModelTriangle> triList, glm::vec3 cameraPosition, glm::mat3 cameraOrientation, DrawingWindow &window, int renderNum) {

    CanvasPoint curPoint;

    // create 2D z depth buffer (full of very low numbers ..)
    std::vector<std::vector<float>> depthBuffer;
    for (int i = 0; i < window.height; i++) {
        std::vector<float> tempLine;
        for (int j =0; j < window.width; j++) {
            tempLine.push_back(0.0);
        }
        depthBuffer.push_back(tempLine);
    }

    for (int i = 0; i < triList.size(); i++) { // for each triangle
        std::vector<CanvasPoint> curPointList;

        for (int j = 0; j < 3; j++) { // for each vertex OF the triangle ..
            curPoint = projectVertexOntoCanvasPoint(cameraPosition, cameraOrientation, triList[i].vertices[j], window);
            //window.setPixelColour(curPoint.x, curPoint.y, formatColour); from task 6
            curPointList.push_back(curPoint);
        }

        CanvasTriangle curTri = CanvasTriangle(curPointList[0], curPointList[1], curPointList[2]);

        if (renderNum == 1) drawStrokedTriangle(curTri, Colour(255,255,255), window); // wireframe
        else if (renderNum == 2) depthBuffer = drawFilledTriangle(curTri, triList[i].colour, window, depthBuffer); // rasterised
    }
}

// -------------------------------------------------------------------------


void Week4Renderer::draw(DrawingWindow &window, const glm::vec3 cameraPosition, const glm::mat3& cameraOrientation, const int renderNum, std::string objFileName, std::string mtlFileName) {

    window.clearPixels();

    const std::tuple<std::vector<Colour>, std::vector<std::tuple<std::string, TextureMap>>> materials = readMtlFile(std::move(mtlFileName));
    const std::vector<Colour> palette = std::get<0>(materials); // only need colours here

    const std::vector<ModelTriangle> triList = readObjFile(std::move(objFileName), 0.35, palette);

    //glm::vec3 cameraPosition(0.0, 0.0, 6.0);

    showModel(triList, cameraPosition, cameraOrientation, window, renderNum);
}
