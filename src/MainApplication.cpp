//#include "Renderer.h"
//#include "RedNoiseRenderer.h"
//#include "ColourSpectrumRenderer.h"
#include <fstream>
#include <vector>
#include <cmath>

//#include "RasterisedRenderer.h"
#include "RayTracedRenderer.h"
#include "glm/ext.hpp"

#include "Week4Renderer.h"

#if defined(_WIN32)
#include <windows.h>
#endif

// FILES TO EDIT WHILE TESTING !!!
// OBJ AND MTL FILES (defaults)
static std::string objFileName = "../textured-cornell-box.obj"; // for the vertex coords
static std::string mtlFileName = "../textured-cornell-box.mtl"; // for the material
// SET THESE TO THE SAME VALUES
static glm::vec3 cameraPosition(0.0, 0.0, 6.0);
const glm::vec3 originalCameraPosition(0.0, 0.0, 6.0);

// Define globals for WIDTH and HEIGHT of the window (can be accessed from any renderer)
extern const int WIDTH = 320;
extern const int HEIGHT = 240;

static auto window = DrawingWindow(WIDTH, HEIGHT);

static auto rasterisedRender = Week4Renderer();
static Week4Renderer* currentRastRenderer = &rasterisedRender;

static auto rayTraceRender = RayTracedRenderer();
static RayTracedRenderer* currentRTRenderer = &rayTraceRender;

static int renderNum = 2;   // 1 = wireframe
							// 2 = rasterised DEFAULT
							// 3 = ray traced

static bool savingFrames = false;
static int frameCounter = 0;

// Core 3D rendering data structures (for when we eventually get around to working in 3D ;o)
static std::vector<ModelTriangle> triangles;
static std::vector<Colour> palette;

static auto cameraOrientation = glm::mat3(
	glm::vec3(1.0,0.0,0.0),
	glm::vec3(0.0,1.0,0.0),
	glm::vec3(0.0,0.0,1.0)
); // identity matrix
const auto originalCameraOrientation = glm::mat3(
	glm::vec3(1.0,0.0,0.0),
	glm::vec3(0.0,1.0,0.0),
	glm::vec3(0.0,0.0,1.0)
); // identity matrix
static glm::vec3 lightPosition(0.0, 0.8, 0.0);

static float theta = glm::radians(1.0);
static glm::mat3 rotationMatrix;
static glm::vec3 translationVector;

// ARROWS KEYS MOVEMENT SPEED
static float movementSpeed = 0.1;

static float distance = originalCameraPosition[2]; // distance of camera from the origin

// ORBIT ANIMATION SETTINGS
static bool orbit = true; // toggle; starts animation on load per CW requirements !!
static bool orbitGoingClockwise = false; // orbit direction
										 // true -> clockwise (COMMA); false -> anticlockwise (PERIOD)
static char orbitLastKeyPressed = '.'; // used for resetting animation on key presses when needed

// ORBIT SPEED (for rasterised view -- DEFAULT)
static float defaultOrbitTheta = glm::radians(0.5);

static bool hardShadows = true;
static bool lookAtOn = true;
static bool reflective = false;

// ---------------------------------------------------------------------------------------------

void handleEvent(SDL_Event event, DrawingWindow &window) {
	if (event.type == SDL_KEYDOWN) {
		// week 5 task 2 -- arrow keys for camera position
		// adjusted now so follows camera coords rather than world !!!
		if (event.key.keysym.sym == SDLK_LEFT) {
			translationVector = {-movementSpeed,0,0};
			cameraPosition += cameraOrientation*translationVector;
		} else if (event.key.keysym.sym == SDLK_RIGHT) {
			translationVector = {movementSpeed,0,0};
			cameraPosition += cameraOrientation*translationVector;
		} else if (event.key.keysym.sym == SDLK_UP) {
			translationVector = {0,movementSpeed,0};
			cameraPosition += cameraOrientation*translationVector;
		} else if (event.key.keysym.sym == SDLK_DOWN) {
			translationVector = {0,-movementSpeed,0};
			cameraPosition += cameraOrientation*translationVector;
		}
		// camera z depth ...
		else if (event.key.keysym.sym == SDLK_EQUALS) {
			translationVector = {0,0,-movementSpeed};
			cameraPosition += cameraOrientation*translationVector;
		} else if (event.key.keysym.sym == SDLK_MINUS) {
			translationVector = {0,0,movementSpeed};
			cameraPosition += cameraOrientation*translationVector;
		}
		// week 5 task 3 -- camera ORIENTATION (WASD)
		else if (event.key.keysym.sym == SDLK_a) { // rotate left (about y axis)
			rotationMatrix = glm::mat3(
				glm::vec3(cos(theta), 0.0, -sin(theta)), // COLUMN 1
				glm::vec3(0.0, 1.0, 0.0), // column 2
				glm::vec3(sin(theta), 0.0, cos(theta))// column 3
				);
			cameraOrientation = rotationMatrix * cameraOrientation;
		}
		else if (event.key.keysym.sym == SDLK_d) { // rotate right (about y axis)
			rotationMatrix = glm::mat3(
				glm::vec3(cos(-theta), 0.0, -sin(-theta)), // COLUMN 1
				glm::vec3(0.0, 1.0, 0.0), // column 2
				glm::vec3(sin(-theta), 0.0, cos(-theta))// column 3
				);
			cameraOrientation = rotationMatrix * cameraOrientation;
		}
		else if (event.key.keysym.sym == SDLK_w) { // rotate up (about x axis)
			rotationMatrix = glm::mat3(
				glm::vec3(1.0, 0.0, 0.0), // COLUMN 1
				glm::vec3(0.0, cos(theta), sin(theta)), // column 2
				glm::vec3(0.0, -sin(theta), cos(theta))// column 3
				);
			cameraOrientation = rotationMatrix * cameraOrientation;
		}
		else if (event.key.keysym.sym == SDLK_s) { // rotate down (about x axis)
			rotationMatrix = glm::mat3(
				glm::vec3(1.0, 0.0, 0.0), // COLUMN 1
				glm::vec3(0.0, cos(-theta), sin(-theta)), // column 2
				glm::vec3(0.0, -sin(-theta), cos(-theta))// column 3
				);
			cameraOrientation = rotationMatrix * cameraOrientation;
		}
		// it doesn't seem like you need to implement z axis rotation according to the C/W....???
		// week 5 task 4 -- orbit
		else if (event.key.keysym.sym == SDLK_COMMA or event.key.keysym.sym == SDLK_PERIOD) { // clockwise
			cameraPosition = originalCameraPosition; // reset camera either way ...! for neatness :P
			cameraOrientation = originalCameraOrientation;
			orbit = !orbit;
			// set orbit direction
			// also only stop orbit if same key pressed twice; otherwise it will just start orbit in other direction
			if (event.key.keysym.sym == SDLK_COMMA) {
				if (orbitLastKeyPressed != ',') orbit = true;
				orbitGoingClockwise = true;
				orbitLastKeyPressed = ',';
			} else if (event.key.keysym.sym == SDLK_PERIOD) {
				if (orbitLastKeyPressed != '.') orbit = true;
				orbitGoingClockwise = false;
				orbitLastKeyPressed = '.';
			}
		}
		// --------------
		// week 6 task 7; switching between different rendering modes
		else if (event.key.keysym.sym == SDLK_1) {
			renderNum = 1;
		}
		else if (event.key.keysym.sym == SDLK_2) {
			renderNum = 2;
		}
		else if (event.key.keysym.sym == SDLK_3) {
			renderNum = 3;
		}
		else if (event.key.keysym.sym == SDLK_4) {
			renderNum = 4;
		}
		else if (event.key.keysym.sym == SDLK_5) {
			renderNum = 5;
		}
		else if (event.key.keysym.sym == SDLK_h) { // toggle hard shadows
			hardShadows = !hardShadows;
		}
		else if (event.key.keysym.sym == SDLK_l) { // toggle lookAt
			lookAtOn = !lookAtOn;
		}
		else if (event.key.keysym.sym == SDLK_r) {
			reflective = !reflective;
		}
		else if (event.key.keysym.sym == SDLK_TAB) savingFrames = !savingFrames;
		else if (event.key.keysym.sym == SDLK_RETURN) window.toggleFullscreen();
		else if (event.key.keysym.sym == SDLK_c) window.clearPixels();
		// week 3 task 3
		//else if (event.key.keysym.sym == SDLK_u) drawStrokedTriangle(CanvasTriangle(CanvasPoint(rand() % window.width, rand() % window.height), CanvasPoint(rand() % window.width, rand() % window.height), CanvasPoint(rand() % window.width, rand() % window.height)), Colour(rand() % 256, rand() % 256, rand() % 256), window);
		// week 3 task 4
		//else if (event.key.keysym.sym == SDLK_f) drawFilledTriangle(CanvasTriangle(CanvasPoint(rand() % window.width, rand() % window.height), CanvasPoint(rand() % window.width, rand() % window.height), CanvasPoint(rand() % window.width, rand() % window.height)), Colour(rand() % 256, rand() % 256, rand() % 256), window);
	}
}

// week 5 task 5
static void lookAt(const glm::vec3 pointToLookAt) {
	glm::vec3 forward = glm::normalize(pointToLookAt - cameraPosition);
	glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0,1,0), forward));
	glm::vec3 up = glm::normalize(glm::cross(forward, right));
	cameraOrientation = glm::mat3(
		-right, up, -forward);
}

// ---------------------------------------------------------------------------------------------

int main(int argc, char *argv[]) {

	SDL_Event event;

	while (true) {
		// We MUST poll for events - otherwise the window will freeze !
		if (window.pollForInputEvents(event)) handleEvent(event, window);

		// update orbit speed depending on rendering mode
		// takes into account processing speed by increasing angle the longer it takes !
		float orbitTheta = defaultOrbitTheta;
		//if (renderNum == 1) orbitTheta *= 0.3;
		//else if (renderNum == 2) orbitTheta = defaultOrbitTheta;
		//else orbitTheta *= 8; // though ray tracing does move a little slower so the animation isn't so choppy...

		glm::mat3 antiOrbitMatrix = glm::mat3( // ANTICLOCKWISE ROTATION
			glm::vec3(cos(orbitTheta), 0.0f, -sin(orbitTheta)),
			glm::vec3(0.0f, 1.0f, 0.0f),
			glm::vec3(sin(orbitTheta), 0.0f, cos(orbitTheta))
		);
		glm::mat3 clockOrbitMatrix = glm::mat3( // CLOCKWISE ROTATION
			glm::vec3(cos(orbitTheta), 0.0f, sin(orbitTheta)),
			glm::vec3(0.0f, 1.0f, 0.0f),
			glm::vec3(-sin(orbitTheta), 0.0f, cos(orbitTheta))
		);

		// orbit animation
		if (orbit) {
			if (orbitGoingClockwise) cameraPosition = clockOrbitMatrix * cameraPosition;
			if (!orbitGoingClockwise) cameraPosition = antiOrbitMatrix * cameraPosition;
			// lookAt(glm::vec3(0,0,0)); --- used to always be on, now will only happen if lookAt enabled
		}
		// enable lookAt if needed
		if (lookAtOn) {
			lookAt(glm::vec3(0,0,0));
		}

		// switch between different models to showcase different things
		if (reflective) {
			objFileName = "../cornell-box-rabbit.obj";
		} else {
			objFileName = "../textured-cornell-box.obj";
		}

		// In C++ we can't use "." notation for dynamic dispatch, so we have to use -> instead :o(
		if (renderNum == 1 || renderNum == 2) currentRastRenderer->draw(window, cameraPosition, cameraOrientation, renderNum, objFileName, mtlFileName);
		else if (renderNum == 3 || renderNum == 4 || renderNum == 5) currentRTRenderer->draw(window, cameraPosition, cameraOrientation, renderNum, objFileName, mtlFileName, hardShadows);

		// Need to ask the SDL window to render the frame, otherwise nothing actually gets shown on the screen !
		window.renderFrame();
		if(savingFrames) {
			std::string paddedCounter = std::to_string(frameCounter);
			while(paddedCounter.length() < 6) paddedCounter = "0" + paddedCounter;
			// Use whichever image file format works best on your platform (comment out the one you don't need)
			window.savePPM("../saved-frames", paddedCounter + ".ppm");
			window.saveBMP("../saved-frames", paddedCounter + ".bmp");
			frameCounter++;
		}
	}
}
