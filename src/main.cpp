#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include "polytope.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ======================================================================
// 5x7 bitmap font for HUD text (ASCII 32-95)
// Each row is a byte: bits 4..0 = columns left to right
// ======================================================================
static const unsigned char font5x7[64][7] = {
	{0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 32 ' '
	{0x04,0x04,0x04,0x04,0x04,0x00,0x04}, // 33 '!'
	{0x0A,0x0A,0x0A,0x00,0x00,0x00,0x00}, // 34 '"'
	{0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A}, // 35 '#'
	{0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, // 36 '$'
	{0x18,0x19,0x02,0x04,0x08,0x13,0x03}, // 37 '%'
	{0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}, // 38 '&'
	{0x0C,0x04,0x08,0x00,0x00,0x00,0x00}, // 39 '''
	{0x02,0x04,0x08,0x08,0x08,0x04,0x02}, // 40 '('
	{0x08,0x04,0x02,0x02,0x02,0x04,0x08}, // 41 ')'
	{0x00,0x04,0x15,0x0E,0x15,0x04,0x00}, // 42 '*'
	{0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, // 43 '+'
	{0x00,0x00,0x00,0x00,0x0C,0x04,0x08}, // 44 ','
	{0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, // 45 '-'
	{0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}, // 46 '.'
	{0x00,0x01,0x02,0x04,0x08,0x10,0x00}, // 47 '/'
	{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // 48 '0'
	{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // 49 '1'
	{0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, // 50 '2'
	{0x0E,0x11,0x01,0x06,0x01,0x11,0x0E}, // 51 '3'
	{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // 52 '4'
	{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // 53 '5'
	{0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // 54 '6'
	{0x1F,0x01,0x01,0x02,0x04,0x08,0x08}, // 55 '7'
	{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // 56 '8'
	{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, // 57 '9'
	{0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}, // 58 ':'
	{0x00,0x0C,0x0C,0x00,0x0C,0x04,0x08}, // 59 ';'
	{0x02,0x04,0x08,0x10,0x08,0x04,0x02}, // 60 '<'
	{0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, // 61 '='
	{0x08,0x04,0x02,0x01,0x02,0x04,0x08}, // 62 '>'
	{0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, // 63 '?'
	{0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}, // 64 '@'
	{0x0E,0x11,0x11,0x11,0x1F,0x11,0x11}, // 65 'A'
	{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // 66 'B'
	{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // 67 'C'
	{0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, // 68 'D'
	{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // 69 'E'
	{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // 70 'F'
	{0x0E,0x11,0x10,0x17,0x11,0x11,0x0E}, // 71 'G'
	{0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // 72 'H'
	{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // 73 'I'
	{0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, // 74 'J'
	{0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // 75 'K'
	{0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // 76 'L'
	{0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // 77 'M'
	{0x11,0x11,0x19,0x15,0x13,0x11,0x11}, // 78 'N'
	{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // 79 'O'
	{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // 80 'P'
	{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // 81 'Q'
	{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // 82 'R'
	{0x0E,0x11,0x10,0x0E,0x01,0x11,0x0E}, // 83 'S'
	{0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // 84 'T'
	{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // 85 'U'
	{0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, // 86 'V'
	{0x11,0x11,0x11,0x15,0x15,0x15,0x0A}, // 87 'W'
	{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // 88 'X'
	{0x11,0x11,0x11,0x0A,0x04,0x04,0x04}, // 89 'Y'
	{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, // 90 'Z'
	{0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, // 91 '['
	{0x00,0x10,0x08,0x04,0x02,0x01,0x00}, // 92 backslash
	{0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, // 93 ']'
	{0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, // 94 '^'
	{0x00,0x00,0x00,0x00,0x00,0x00,0x1F}, // 95 '_'
};

// Draw text at pixel position (x, y) with given pixel size per dot
static void drawText(float x, float y, float pixSize, const char* text) {
	glBegin(GL_QUADS);
	float cx = x;
	for (const char* p = text; *p; p++) {
		int c = (unsigned char)*p;
		// Convert lowercase to uppercase
		if (c >= 'a' && c <= 'z') c -= 32;
		if (c < 32 || c > 95) {
			cx += 6 * pixSize;
			continue;
		}
		const unsigned char* bmp = font5x7[c - 32];
		for (int row = 0; row < 7; row++) {
			for (int col = 0; col < 5; col++) {
				if (bmp[row] & (0x10 >> col)) {
					float px = cx + col * pixSize;
					float py = y - row * pixSize;
					glVertex2f(px, py);
					glVertex2f(px + pixSize, py);
					glVertex2f(px + pixSize, py - pixSize);
					glVertex2f(px, py - pixSize);
				}
			}
		}
		cx += 6 * pixSize;
	}
	glEnd();
}

// ======================================================================
// Global state
// ======================================================================

static Polytope polytopes[NUM_POLYTOPES];
static int currentType = TESSERACT;
static bool rotating = true;
static double rotationTime = 0.0;

// 3D camera (orbiting view)
static double camTheta = 0.3;    // horizontal orbit angle
static double camPhi = 0.3;      // vertical tilt angle
static double camDist = 6.0;     // distance from origin

// 4D perspective projection distance
static double projDist4D = 4.0;

// Mouse drag state
static bool mouseDown = false;
static double lastMouseX, lastMouseY;

// Window / framebuffer dimensions
static int winWidth = 1024, winHeight = 768;

// ======================================================================
// 4D rotation
// ======================================================================

// Rotate a 4D vector in the plane of two coordinate axes
static Vec4 rotate4D(const Vec4& v, int axis1, int axis2, double angle) {
	double c = std::cos(angle), s = std::sin(angle);
	double coords[4] = {v.x, v.y, v.z, v.w};
	double a = coords[axis1], b = coords[axis2];
	coords[axis1] = a * c - b * s;
	coords[axis2] = a * s + b * c;
	return {coords[0], coords[1], coords[2], coords[3]};
}

// Apply combined 4D rotation using incommensurate speeds for non-repeating motion
static Vec4 applyRotation(const Vec4& v, double t) {
	Vec4 r = v;
	r = rotate4D(r, 0, 3, t * 0.50);  // XW plane
	r = rotate4D(r, 1, 2, t * 0.35);  // YZ plane
	r = rotate4D(r, 0, 1, t * 0.22);  // XY plane
	return r;
}

// ======================================================================
// Projection (4D -> 3D perspective)
// ======================================================================

struct Vec3 {
	double x, y, z;
};

static Vec3 project4Dto3D(const Vec4& v, double dist) {
	double scale = dist / (dist - v.w);
	return {v.x * scale, v.y * scale, v.z * scale};
}

// ======================================================================
// Rendering
// ======================================================================

static void renderPolytope() {
	const Polytope& poly = polytopes[currentType];

	// Transform and project all vertices
	std::vector<Vec3> proj(poly.vertices.size());
	std::vector<double> wCoords(poly.vertices.size());

	for (size_t i = 0; i < poly.vertices.size(); i++) {
		Vec4 rv = rotating
			? applyRotation(poly.vertices[i], rotationTime)
			: poly.vertices[i];
		wCoords[i] = rv.w;
		proj[i] = project4Dto3D(rv, projDist4D);
	}

	// Adjust line/point size based on polytope complexity
	float lineW = (poly.vertices.size() > 200) ? 1.0f : 2.0f;
	float pointS = (poly.vertices.size() > 200) ? 2.0f : 4.0f;
	glLineWidth(lineW);

	// Draw edges with 4D-depth-based brightness
	double maxW = 1.5;
	glBegin(GL_LINES);
	for (const auto& e : poly.edges) {
		for (int k = 0; k < 2; k++) {
			int idx = (k == 0) ? e.a : e.b;
			double w = wCoords[idx];
			double brightness = 0.25 + 0.75 * (w + maxW) / (2.0 * maxW);
			brightness = std::max(0.15, std::min(1.0, brightness));
			glColor4f(
				(float)(poly.color[0] * brightness),
				(float)(poly.color[1] * brightness),
				(float)(poly.color[2] * brightness),
				(float)(0.3 + 0.7 * brightness));
			const Vec3& pt = proj[idx];
			glVertex3d(pt.x, pt.y, pt.z);
		}
	}
	glEnd();

	// Draw vertices as points
	glPointSize(pointS);
	glBegin(GL_POINTS);
	for (size_t i = 0; i < poly.vertices.size(); i++) {
		double w = wCoords[i];
		double brightness = 0.25 + 0.75 * (w + maxW) / (2.0 * maxW);
		brightness = std::max(0.15, std::min(1.0, brightness));
		glColor4f(
			(float)(poly.color[0] * brightness),
			(float)(poly.color[1] * brightness),
			(float)(poly.color[2] * brightness),
			(float)(0.4 + 0.6 * brightness));
		const Vec3& pt = proj[i];
		glVertex3d(pt.x, pt.y, pt.z);
	}
	glEnd();
}

static void renderHUD() {
	// Switch to 2D orthographic mode for overlay
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0, winWidth, 0, winHeight, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
	glDisable(GL_DEPTH_TEST);

	const Polytope& poly = polytopes[currentType];

	// Semi-transparent background bars for readability
	glColor4f(0.0f, 0.0f, 0.0f, 0.6f);
	glBegin(GL_QUADS);
	// Top bar
	glVertex2f(0, (float)winHeight);
	glVertex2f((float)winWidth, (float)winHeight);
	glVertex2f((float)winWidth, (float)winHeight - 70);
	glVertex2f(0, (float)winHeight - 70);
	// Bottom bar
	glVertex2f(0, 0);
	glVertex2f((float)winWidth, 0);
	glVertex2f((float)winWidth, 28);
	glVertex2f(0, 28);
	glEnd();

	// Polytope name (large text)
	glColor3f(1.0f, 1.0f, 1.0f);
	drawText(10, (float)winHeight - 12, 2.5f, poly.name.c_str());

	// Vertex and edge count
	char info[128];
	snprintf(info, sizeof(info), "V:%d  E:%d",
		(int)poly.vertices.size(), (int)poly.edges.size());
	glColor3f(0.7f, 0.7f, 0.7f);
	drawText(10, (float)winHeight - 38, 2.0f, info);

	// Rotation status
	if (rotating) {
		glColor3f(0.3f, 1.0f, 0.3f);
		drawText(10, (float)winHeight - 56, 2.0f, "ROTATING");
	} else {
		glColor3f(1.0f, 0.5f, 0.3f);
		drawText(10, (float)winHeight - 56, 2.0f, "PAUSED");
	}

	// Controls hint at bottom
	glColor3f(0.5f, 0.5f, 0.5f);
	drawText(10, 18, 1.5f, "1-6:SELECT  SPACE:ROTATE  ARROWS/MOUSE:VIEW  +/-:ZOOM  R:RESET  Q:QUIT");

	glEnable(GL_DEPTH_TEST);
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
}

// ======================================================================
// Input callbacks
// ======================================================================

static void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
	if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

	switch (key) {
		case GLFW_KEY_1: currentType = PENTACHORON; break;
		case GLFW_KEY_2: currentType = TESSERACT; break;
		case GLFW_KEY_3: currentType = HEXADECACHORON; break;
		case GLFW_KEY_4: currentType = ICOSITETRACHORON; break;
		case GLFW_KEY_5: currentType = HEXACOSICHORON; break;
		case GLFW_KEY_6: currentType = HECATONICOSACHORON; break;
		case GLFW_KEY_SPACE:
			rotating = !rotating;
			break;
		case GLFW_KEY_R:
			camTheta = 0.3;
			camPhi = 0.3;
			camDist = 6.0;
			rotationTime = 0.0;
			break;
		case GLFW_KEY_LEFT:  camTheta -= 0.1; break;
		case GLFW_KEY_RIGHT: camTheta += 0.1; break;
		case GLFW_KEY_UP:    camPhi += 0.1; break;
		case GLFW_KEY_DOWN:  camPhi -= 0.1; break;
		case GLFW_KEY_EQUAL:
		case GLFW_KEY_KP_ADD:
			camDist = std::max(2.0, camDist - 0.5);
			break;
		case GLFW_KEY_MINUS:
		case GLFW_KEY_KP_SUBTRACT:
			camDist = std::min(20.0, camDist + 0.5);
			break;
		case GLFW_KEY_PAGE_UP:
			projDist4D = std::max(2.5, projDist4D - 0.5);
			break;
		case GLFW_KEY_PAGE_DOWN:
			projDist4D = std::min(10.0, projDist4D + 0.5);
			break;
		case GLFW_KEY_Q:
		case GLFW_KEY_ESCAPE:
			glfwSetWindowShouldClose(window, GLFW_TRUE);
			break;
	}

	// Clamp vertical camera angle to avoid gimbal lock
	camPhi = std::max(-M_PI / 2 + 0.01, std::min(M_PI / 2 - 0.01, camPhi));
}

static void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
	if (button == GLFW_MOUSE_BUTTON_LEFT) {
		mouseDown = (action == GLFW_PRESS);
		if (mouseDown)
			glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
	}
}

static void cursorPosCallback(GLFWwindow* /*window*/, double xpos, double ypos) {
	if (mouseDown) {
		double dx = xpos - lastMouseX;
		double dy = ypos - lastMouseY;
		camTheta += dx * 0.005;
		camPhi -= dy * 0.005;
		camPhi = std::max(-M_PI / 2 + 0.01, std::min(M_PI / 2 - 0.01, camPhi));
		lastMouseX = xpos;
		lastMouseY = ypos;
	}
}

static void scrollCallback(GLFWwindow* /*window*/, double /*xoffset*/, double yoffset) {
	camDist -= yoffset * 0.5;
	camDist = std::max(2.0, std::min(20.0, camDist));
}

static void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height) {
	if (width > 0 && height > 0) {
		winWidth = width;
		winHeight = height;
		glViewport(0, 0, width, height);
	}
}

// ======================================================================
// Main
// ======================================================================

int main() {
	if (!glfwInit()) {
		std::fprintf(stderr, "Error: failed to initialize GLFW\n");
		return 1;
	}

	// Request multisampled framebuffer for anti-aliased lines
	glfwWindowHint(GLFW_SAMPLES, 4);

	GLFWwindow* window = glfwCreateWindow(
		winWidth, winHeight, "Geo4 - 4D Regular Polytopes", nullptr, nullptr);
	if (!window) {
		std::fprintf(stderr, "Error: failed to create window\n");
		glfwTerminate();
		return 1;
	}

	glfwMakeContextCurrent(window);
	glfwSwapInterval(1); // enable vsync

	// Register input callbacks
	glfwSetKeyCallback(window, keyCallback);
	glfwSetMouseButtonCallback(window, mouseButtonCallback);
	glfwSetCursorPosCallback(window, cursorPosCallback);
	glfwSetScrollCallback(window, scrollCallback);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

	// OpenGL setup
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_LINE_SMOOTH);
	glEnable(GL_POINT_SMOOTH);
	glEnable(GL_BLEND);
	glEnable(GL_MULTISAMPLE);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glClearColor(0.02f, 0.02f, 0.06f, 1.0f);

	// Pre-generate all 6 polytopes
	std::printf("Generating 4D regular polytopes...\n");
	for (int i = 0; i < NUM_POLYTOPES; i++) {
		polytopes[i] = createPolytope((PolytopeType)i);
		std::printf("  [%d] %-32s %4d vertices, %5d edges\n",
			i + 1,
			polytopes[i].name.c_str(),
			(int)polytopes[i].vertices.size(),
			(int)polytopes[i].edges.size());
	}

	std::printf("\nControls:\n");
	std::printf("  1-6          Select polytope\n");
	std::printf("  Space        Toggle rotation\n");
	std::printf("  Arrows/Mouse Rotate 3D view\n");
	std::printf("  +/- / Scroll Zoom in/out\n");
	std::printf("  PgUp/PgDn    4D projection depth\n");
	std::printf("  R            Reset view\n");
	std::printf("  Q / Escape   Quit\n\n");
	std::fflush(stdout);

	// Get initial framebuffer size (may differ from window size on HiDPI)
	glfwGetFramebufferSize(window, &winWidth, &winHeight);
	glViewport(0, 0, winWidth, winHeight);

	double lastTime = glfwGetTime();

	// ---- Main loop ----
	while (!glfwWindowShouldClose(window)) {
		double now = glfwGetTime();
		double dt = now - lastTime;
		lastTime = now;

		if (rotating)
			rotationTime += dt;

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// Setup perspective projection matrix (column-major for OpenGL)
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		{
			double aspect = (double)winWidth / std::max(1, winHeight);
			double fovy = 45.0;
			double f = 1.0 / std::tan(fovy * M_PI / 360.0);
			double zNear = 0.1, zFar = 100.0;
			double m[16] = {0};
			m[0]  = f / aspect;
			m[5]  = f;
			m[10] = (zFar + zNear) / (zNear - zFar);
			m[11] = -1.0;
			m[14] = (2.0 * zFar * zNear) / (zNear - zFar);
			glLoadMatrixd(m);
		}

		// Setup orbiting camera (modelview)
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		glTranslated(0, 0, -camDist);
		glRotated(camPhi * 180.0 / M_PI, 1, 0, 0);
		glRotated(camTheta * 180.0 / M_PI, 0, 1, 0);

		renderPolytope();
		renderHUD();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
