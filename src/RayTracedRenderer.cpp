#include <algorithm>
#include <cmath>
#include <utility>
#include <tuple>

#include "RayTracedRenderer.h"
#include "RayTriangleIntersection.h"
#include "Week4Renderer.h"

// GLOBAL VARIABLES !!
static size_t noIntersectionIndex = 9999; // don't adjust this !!

static float focalLength = 1.76;

static glm::vec3 lightSource = {0,0,2}; // coords of the point of light
static float brightnessStrength = 30;
static float specularExponent = 32.0; // how small the point for specular lighting is
static float ambientThreshold = 0.1; // how dark the shadows can get;
                                     // 0 = black -> 1 = no shadows

// -------------------------------------------------------------------------

// week 6 task 2 + 3
static RayTriangleIntersection getClosestIntersection(glm::vec3 startingPoint, glm::vec3 rayDirection, std::vector<ModelTriangle> triList) {
    /* start point (s) = camera position?
     * direction vector (d) = ray direction
    */

    // lists to add to; all indexes will match :]
    std::vector<float> validDistances;
    std::vector<glm::vec3> validIntersectionPoints;
    std::vector<ModelTriangle> validTriangles;
    std::vector<int> validTriangleIndexes;

    size_t winningIndex;

    ModelTriangle triangle;
    // for triangle in triList
    for (int i = 0; i < triList.size(); i++) {
        // find ray / triangle intersection
        triangle = triList[i];
        glm::vec3 e0 = triangle.vertices[1] - triangle.vertices[0];
        glm::vec3 e1 = triangle.vertices[2] - triangle.vertices[0];
        glm::vec3 SPVector = startingPoint - triangle.vertices[0];
        glm::mat3 DEMatrix(-rayDirection, e0, e1);
        glm::vec3 curTUV = glm::inverse(DEMatrix) * SPVector;

        float t = curTUV[0];
        float u = curTUV[1];
        float v = curTUV[2];

        if (t > 0.0001 && u >= 0.0 && v >= 0.0 && u + v <= 1.0) {
            validDistances.push_back(curTUV[0]);
            validTriangles.push_back(triangle);
            validTriangleIndexes.push_back(i);

            // find r = p0 + u(p1-p0) + v(p2-p0)
            glm::vec3 r = triangle.vertices[0] +
                curTUV[1]*(triangle.vertices[1] - triangle.vertices[0]) +
                    curTUV[2]*(triangle.vertices[2] - triangle.vertices[0]);
            validIntersectionPoints.push_back(r);
        }
    }

    // find smallest t
    float winningDistance = INFINITY; // the largest number there is !!
    for (int j = 0; j < validDistances.size(); j++) {
        if (validDistances[j] < winningDistance) {
            winningDistance = validDistances[j];
            winningIndex = j;
        }
    }

    /* NOTE RayTriangleIntersection contains:
     * 0: the intersection point (r) ; glm::vec3
     * 1: the distance from r to the camera (t) ; float
     * 2: the intersected (winning) ModelTriangle
     * 3: triangle index(?) ; size_t
     */

    // non-valid intersections would return INFINITY winningDistance
    if (winningDistance == INFINITY) {
        return {{0,0,0}, winningDistance, triList[0], noIntersectionIndex};
        // noIntersectionIndex is important here ...
        // used later on so we don't colour in the background on accident ^_^
    }
    return {validIntersectionPoints[winningIndex], winningDistance, validTriangles[winningIndex], static_cast<size_t>(validTriangleIndexes[winningIndex])};
}

// -------------------------------------------------------------------------

// used mostly for gouraud shading

static glm::vec3 findTriangleNormal(const ModelTriangle& curTri) {
    const glm::vec3 v0 = curTri.vertices[0];
    const glm::vec3 v1 = curTri.vertices[1];
    const glm::vec3 v2 = curTri.vertices[2];
    return glm::cross((v1-v0), (v2-v0));
}

static glm::vec3 findVertexNormal(const std::vector<ModelTriangle>& triList, const glm::vec3 curVertex) {

    std::vector<glm::vec3> triangleNormals; // list of valid triangles'  normals

    // add the valid triangles and their normal to the list
    for (int i = 0; i < triList.size(); i++){
        for (int j = 0; j <= 2; j++) {
            if (triList[i].vertices[j] == curVertex) {
                triangleNormals.push_back(findTriangleNormal(triList[i]));
                break;
            }
        }
    }

    // calculate the average of these normals
    // first, sum all the found triangles' normals
    glm::vec3 summedNormal;
    for (int i = 0; i < triangleNormals.size(); i++) {
        summedNormal += triangleNormals[i];
    }
    glm::vec3 averageNormal = summedNormal / static_cast<float>(triangleNormals.size()); // average !!

    return averageNormal;
}

// -------------------------------------------------------------------------

// taken and modified from Utils.h
static glm::vec3 convertToBarycentricCoordinates3D(glm::vec3 v0, glm::vec3 v1, glm::vec3 v2, glm::vec3 r) {
    glm::vec3 e0 = v1 - v0;
    glm::vec3 e1 = v2 - v0;
    glm::vec3 e2 = r - v0;
    float d00 = glm::dot(e0, e0);
    float d01 = glm::dot(e0, e1);
    float d11 = glm::dot(e1, e1);
    float d20 = glm::dot(e2, e0);
    float d21 = glm::dot(e2, e1);
    float denominator = d00 * d11 - d01 * d01;
    float u = (d11 * d20 - d01 * d21) / denominator;
    float v = (d00 * d21 - d01 * d20) / denominator;
    float w = 1.0f - u - v;
    return {u,v,w};
}

// -------------------------------------------------------------------------

// finds brightness of a point (used for triangles AND vertices)
static std::vector<float> findDiffuseBrightnessOfPoint(float distanceToLight, glm::vec3 vectorSurfaceToLight, glm::vec3 normal, glm::vec3 rayDirection) {
    // proximity lighting
    float proximityMult = brightnessStrength * (1 / (4.0 * static_cast<float>(M_PI) * std::pow(distanceToLight, 2)));

    // week 7 task 3 - angle of incidence lighting
    // dot product
    float incidenceMult = glm::dot(glm::normalize(normal), glm::normalize(vectorSurfaceToLight));

    // week 7 task 4 - specular lighting
    // find R
    glm::vec3 vectorLightToSurface = glm::normalize(-vectorSurfaceToLight);
    glm::vec3 normalisedTriNormal = glm::normalize(normal);
    glm::vec3 vectorOfReflection = glm::normalize(vectorLightToSurface - (2.0f * normalisedTriNormal * (glm::dot(vectorLightToSurface, normalisedTriNormal))));
    // dot product
    glm::vec3 vectorSurfaceToCamera = -rayDirection; // v

    float specularMult = 0.0;
    // only apply specular brightness if the point can see the light
    if (incidenceMult > 0.0f) specularMult = glm::max(0.0f, glm::pow(glm::dot(glm::normalize(vectorSurfaceToCamera), vectorOfReflection), specularExponent));

    float brightnessMult = proximityMult + incidenceMult;
    brightnessMult = glm::max(0.0f, brightnessMult);

    return {brightnessMult, specularMult}; // keeping the specular bit separate so we can achieve white pixels :P
}

// -------------------------------------------------------------------------

// return correct colour from texture; adjusted from rasterised renderer
static uint32_t mapTextureToPoint(TexturePoint point, TextureMap texture) {

    float realX = point.x * texture.width;
    float realY = point.y * texture.height;

    int x = std::max(0, std::min(static_cast<int>(std::round(realX)), static_cast<int>(texture.width - 1)));
    int y = std::max(0, std::min(static_cast<int>(std::round(realY)), static_cast<int>(texture.height - 1)));

    return texture.pixels[texture.width * y + x];
}

// -------------------------------------------------------------------------

// for soft shadows (coursework extension) !
static std::vector<glm::vec3> generateLightSources() { // note lightSource is a global variable so don't need to pass in
    std::vector<glm::vec3> lightSources;
    float distance = 0.15f; // distance between centre and outer light sources
    constexpr int amtOfExtraPoints = 16; // speaks for itself

    const float x = lightSource[0];
    const float y = lightSource[1];
    float z = lightSource[2];

    lightSources.push_back(lightSource);

    for (float i = 0; i < amtOfExtraPoints; i++) {
        // add points at different x and y
        const float theta = glm::radians((360.0f/amtOfExtraPoints) * i);
        lightSources.emplace_back(x + distance * std::cos(theta),y + distance *std::sin(theta),z);
    }

    return lightSources;
}

// -------------------------------------------------------------------------


// week 6 task 4
static void fireRays(DrawingWindow &window, const glm::vec3 cameraPosition, const glm::mat3& cameraOrientation, const std::vector<ModelTriangle>& triList, int renderNum, bool hardShadows, const std::vector<std::tuple<std::string, TextureMap>> textures) {

    // need to adjust window height used in calculations
    // so image doesn't appear 'squished'
    float adjustedHeight = window.height + (window.width - window.height);

    std::vector<glm::vec3> lightSources = generateLightSources(); // for soft shadows

    for (int y = 0; y < window.height; y++) {
        for (int x = 0; x < window.width; x++) {
            // find ray direction that goes through (curX, curY)
            float curX = (x - window.width / 2.0) / window.width;
            float curY = (window.height / 2.0 - y) / adjustedHeight;
            glm::vec3 rayDirection = glm::normalize(cameraOrientation * glm::vec3(curX, curY, -focalLength));

            // fire ray from camera into scene
            RayTriangleIntersection curIntersection = getClosestIntersection(cameraPosition, rayDirection, triList);

            // paint with correct colour if there is a valid intersection !
            if (curIntersection.triangleIndex != noIntersectionIndex) {

                uint32_t thresholdedColour;

                // week 6 task 5 - casting (hard) shadows
                glm::vec3 pointOnSurface = curIntersection.intersectionPoint;
                glm::vec3 vectorSurfaceToLight = lightSource - pointOnSurface; // i.e. ray direction
                float distanceToLight = glm::length(vectorSurfaceToLight);
                RayTriangleIntersection tryToReachLight = getClosestIntersection(pointOnSurface, glm::normalize(vectorSurfaceToLight), triList);

                std::vector<float> brightnessNspecularMult = {1.0, 0.0};
                ModelTriangle curTri = curIntersection.intersectedTriangle;
                curTri.normal = findTriangleNormal(curTri);

                // get barycentric coords of current point
                glm::vec3 v0 = curTri.vertices[0];
                glm::vec3 v1 = curTri.vertices[1];
                glm::vec3 v2 = curTri.vertices[2];
                // vec3 contains {u,v,w}
                glm::vec3 curBarycentric = convertToBarycentricCoordinates3D(v0,v1,v2,curIntersection.intersectionPoint);

                // diffuse lighting; apply to everything
                brightnessNspecularMult = findDiffuseBrightnessOfPoint(distanceToLight, vectorSurfaceToLight, curTri.normal, rayDirection);

                // gouraud / phong shading
                // only apply this to the sphere ; identified by colour
                if ((renderNum == 4 || renderNum == 5) and curTri.colour.name == "DarkRed") {

                    // for each vertex v0-v2 of the current triangle, find the vertex normal
                    // then find brightness of it; add it to a vector (USED ONLY IN GOURAND)
                    std::vector<glm::vec3> curVertexNormals;
                    std::vector<std::vector<float>> brightnessMultVector;
                    for (int i = 0; i <= 2; i++) {
                        glm::vec3 curVertexNormal = findVertexNormal(triList, curTri.vertices[i]);
                        brightnessMultVector.push_back(findDiffuseBrightnessOfPoint(distanceToLight, vectorSurfaceToLight, curVertexNormal, rayDirection));
                        curVertexNormals.push_back(curVertexNormal);
                    }

                    // GOURAUD SHADING
                    if (renderNum == 4) {
                        // use barycentric coordinates and brightnesses of vertices to find the correct brightness
                        // get brightnessMult
                        brightnessNspecularMult[0] = (curBarycentric[0] * brightnessMultVector[1][0]) + (curBarycentric[1] * brightnessMultVector[2][0]) + (curBarycentric[2] * brightnessMultVector[0][0]);
                        // and specularMult
                        brightnessNspecularMult[1] = (curBarycentric[0] * brightnessMultVector[1][1]) + (curBarycentric[1] * brightnessMultVector[2][1]) + (curBarycentric[2] * brightnessMultVector[0][1]);
                    }
                    // PHONG SHADING
                    else {
                        // use barycentric coordinates to find normal of our current point
                        glm::vec3 curPointNormal;
                        // update x
                        curPointNormal[0] = (curBarycentric[0] * curVertexNormals[1][0]) + (curBarycentric[1] * curVertexNormals[2][0]) + (curBarycentric[2] * curVertexNormals[0][0]);
                        // update y
                        curPointNormal[1] = (curBarycentric[0] * curVertexNormals[1][1]) + (curBarycentric[1] * curVertexNormals[2][1]) + (curBarycentric[2] * curVertexNormals[0][1]);
                        // update z
                        curPointNormal[2] = (curBarycentric[0] * curVertexNormals[1][2]) + (curBarycentric[1] * curVertexNormals[2][2]) + (curBarycentric[2] * curVertexNormals[0][2]);

                        // use this normal to find unique brightness of our point
                        brightnessNspecularMult = findDiffuseBrightnessOfPoint(distanceToLight, vectorSurfaceToLight, curPointNormal, rayDirection);
                    }
                }

                float brightnessMult = brightnessNspecularMult[0];
                float specularMult = brightnessNspecularMult[1];

                uint32_t formatColour;

                bool textureFound = false;
                int textureIndex;
                // check whether the name of the colour is a texture
                for (int i = 0; i < textures.size(); i++) {
                    if (curTri.colour.name == std::get<0>(textures[i])) {
                        textureFound = true;
                        textureIndex = i;
                    }
                }

                Colour colour;
                if (textureFound) {
                    TextureMap curTexture = std::get<1>(textures[textureIndex]);

                    TexturePoint curTexturePoint;

                    // use barycentric coords to find the needed texture coords
                    curTexturePoint.x = (curBarycentric[0] * curTri.texturePoints[1].x) + (curBarycentric[1] * curTri.texturePoints[2].x) + (curBarycentric[2] * curTri.texturePoints[0].x);
                    curTexturePoint.y = (curBarycentric[0] * curTri.texturePoints[1].y) + (curBarycentric[1] * curTri.texturePoints[2].y) + (curBarycentric[2] * curTri.texturePoints[0].y);

                    // get colour and reformat to type Colour for brightness adjustments below
                    uint32_t texFormatColour = mapTextureToPoint(curTexturePoint, curTexture);
                    colour.red = (texFormatColour >> 16) & 0xFF;
                    colour.green = (texFormatColour >> 8)  & 0xFF;
                    colour.blue = texFormatColour & 0xFF;

                } else {
                    // if plain colour, update simply as needed :]
                    colour = curTri.colour;
                }

                float shadowMult = 1.0f;
                // calculate and activate soft shadows if toggled
                if (!hardShadows) {
                    int shadowCount = 0;

                    // for every generated light source ...
                    for (int i = 0; i < lightSources.size(); i++) {

                        glm::vec3 curVectorSurfaceToLight = lightSources[i] - pointOnSurface;
                        // first, try to reach light
                        RayTriangleIntersection curTryToReachLight = getClosestIntersection(pointOnSurface, glm::normalize(curVectorSurfaceToLight), triList);

                        // if unable to reach it...
                        if (!((curTryToReachLight.distanceFromCamera == INFINITY || curTryToReachLight.distanceFromCamera < 0.0001) && static_cast<int>(curIntersection.triangleIndex) != static_cast<int>(curTryToReachLight.triangleIndex))) {
                            // add it to the count
                            shadowCount++;
                        }

                    }
                    shadowMult = 1.0f - (static_cast<float>(shadowCount) / lightSources.size());
                    brightnessMult *= shadowMult;
                    specularMult *= shadowMult;
                }

                thresholdedColour = (255 << 24) + (static_cast<int>(colour.red * shadowMult * ambientThreshold) << 16)  + (static_cast<int>(colour.green * shadowMult * ambientThreshold) << 8) + static_cast<int>(colour.blue * shadowMult * ambientThreshold);
                formatColour = (255 << 24)
                    + (std::min(static_cast<int>(colour.red * brightnessMult + (specularMult*255)), 255) << 16)
                    + (std::min(static_cast<int>(colour.green * brightnessMult + (specularMult*255)), 255) << 8)
                    + std::min(static_cast<int>(colour.blue * brightnessMult + (specularMult*255)), 255);

                // activate hard shadows if needed
                if (!((tryToReachLight.distanceFromCamera == INFINITY || tryToReachLight.distanceFromCamera < 0.0001) && static_cast<int>(curIntersection.triangleIndex) != static_cast<int>(tryToReachLight.triangleIndex)) && hardShadows) { // if can reach light, i.e. didn't hit any surfaces
                    formatColour = thresholdedColour; // thresholded black :P
                }

                // week 7 task 5 - apply threshold (ambient lighting)
                //formatColour = glm::max(formatColour, thresholdedColour);

                window.setPixelColour(x, y, formatColour);
            }
        }
    }
}

// -------------------------------------------------------------------------

void RayTracedRenderer::draw(DrawingWindow &window, const glm::vec3 cameraPosition, const glm::mat3& cameraOrientation, const int renderNum, std::string objFileName, std::string mtlFileName, const bool hardShadows) {

    window.clearPixels();

    const std::tuple<std::vector<Colour>, std::vector<std::tuple<std::string, TextureMap>>> materials = readMtlFile(std::move(mtlFileName));
    const std::vector<Colour> palette = std::get<0>(materials);
    const std::vector<std::tuple<std::string, TextureMap>> textures = std::get<1>(materials);

    const std::vector<ModelTriangle> triList = readObjFile(std::move(objFileName), 0.35, palette);

    fireRays(window, cameraPosition, cameraOrientation, triList, renderNum, hardShadows, textures);

}