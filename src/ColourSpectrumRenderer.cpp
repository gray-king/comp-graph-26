#include "ColourSpectrumRenderer.h"
#include <vector>
#include <glm/glm.hpp>
#include "Utils.h"

// TASK 2: single element numerical interpolation
std::vector<float> interpolateSingleFloats(float from, float to, int numberOfValues) {
   std::vector<float> returnList;
   for (int i = 0; i < numberOfValues; i++) {
      returnList.push_back(from + i*((to-from)/(numberOfValues-1)));
   }
   return returnList; // evenly spaced list of values
}

// ------------------------------------------------------

// TASK 4: three element numerical interpolation
std::vector<glm::vec3> interpolateThreeElementValues(glm::vec3 from, glm::vec3 to, int numberOfValues) {

   std::vector<glm::vec3> returnList;

   // modify returnList so it's the correct length
   for (int i = 0; i < numberOfValues; i++) {
      returnList.push_back(glm::vec3(0,0,0));
   }

   // go through each index, and use above function to work out values
   // then place them in return list accordingly
   for (int i = 0; i < 3; i++) {
      std::vector<float> pushList = interpolateSingleFloats(from[i], to[i], numberOfValues);
      for (int j = 0; j < numberOfValues; j++) {
         returnList[j][i] = pushList[j];
      }
   }

   return returnList; // evenly spaced list of values
}

// --------------------------------------------------

void ColourSpectrumRenderer::draw(DrawingWindow &window) {
   window.clearPixels();

   // TASK 3: greyscale interpolation !
   for (size_t y = 0; y < window.height; y++) {

      // interpolate values from white to black (255 to 0) into a list
      std::vector<float> values = interpolateSingleFloats(255,0,window.width);

      // use this list to write greyscale values per row
      // RGB is all the same because greyscale
      for (size_t x = 0; x < window.width; x++) {
         float red = values[x];
         float green = values[x];
         float blue = values[x];
         uint32_t colour = (255 << 24) + (int(red) << 16) + (int(green) << 8) + int(blue);
         window.setPixelColour(x, y, colour);
      }
   }

   // ----------------------------------------------------------

   // TASK 5: 2D colour interpolation

   glm::vec3 topLeft(255, 0, 0);        // red
   glm::vec3 topRight(0, 0, 255);       // blue
   glm::vec3 bottomRight(0, 255, 0);    // green
   glm::vec3 bottomLeft(255, 255, 0);   // yellow

   // calculate colours in leftmost column
   std::vector<glm::vec3> leftColumn = interpolateThreeElementValues(topLeft, bottomLeft, window.height);
   // and right
   std::vector<glm::vec3> rightColumn = interpolateThreeElementValues(topRight, bottomRight, window.height);

   // then find and write x colours across.. per row
   for (size_t y = 0; y < window.height; y++) {

      // interpolate values from left to right into a list
      std::vector<glm::vec3> values = interpolateThreeElementValues(leftColumn[y],rightColumn[y],window.width);

      // use this list to write values per row
      for (size_t x = 0; x < window.width; x++) {
         float red = values[x][0];
         float green = values[x][1];
         float blue = values[x][2];
         uint32_t colour = (255 << 24) + (int(red) << 16) + (int(green) << 8) + int(blue);
         window.setPixelColour(x, y, colour);
      }
   }

   // ----------------------------------------------------------

   window.clearPixels();

   // TASK 6: barycentric triangular interpolation

   // and coordinates
   glm::vec2 triLeftCoord(0,window.height);
   glm::vec2 triRightCoord(window.width,window.height);
   glm::vec2 triTopCoord(window.width/2,0);

   std::vector<float> xStart = interpolateSingleFloats(window.width/2, 0, window.height);
   std::vector<float> xEnd = interpolateSingleFloats(window.width/2, window.width, window.height);

   for (size_t y = 0; y < window.height; y++) {
      for (size_t x = xStart[y]; x < xEnd[y]; x++) {

         glm::vec3 currentBary = convertToBarycentricCoordinates(triLeftCoord, triTopCoord, triRightCoord, glm::vec2(x,y));

         // need to multiply by 255.0f to fix
         float red = currentBary[0]*255.0f;
         float green = currentBary[1]*255.0f;
         float blue = currentBary[2]*255.0f;

         uint32_t colour = (255 << 24) + (int(red) << 16) + (int(green) << 8) + int(blue);
         window.setPixelColour(x, y, colour);
      }
   }

}
