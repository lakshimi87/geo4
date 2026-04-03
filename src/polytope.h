#pragma once

#include <vector>
#include <string>
#include <cmath>

// 4D vector
struct Vec4 {
	double x, y, z, w;

	Vec4() : x(0), y(0), z(0), w(0) {}
	Vec4(double x, double y, double z, double w) : x(x), y(y), z(z), w(w) {}

	double lengthSq() const { return x * x + y * y + z * z + w * w; }
	double length() const { return std::sqrt(lengthSq()); }

	Vec4 operator*(double s) const { return {x * s, y * s, z * s, w * s}; }
	Vec4 operator+(const Vec4& o) const { return {x + o.x, y + o.y, z + o.z, w + o.w}; }
	Vec4 operator-(const Vec4& o) const { return {x - o.x, y - o.y, z - o.z, w - o.w}; }
};

// Edge connecting two vertices by index
struct Edge {
	int a, b;
};

// A 4D regular polytope
struct Polytope {
	std::string name;
	std::vector<Vec4> vertices;
	std::vector<Edge> edges;
	float color[3]; // RGB base color
};

// The 6 convex regular 4-polytopes
enum PolytopeType {
	PENTACHORON = 0,       // 5-cell (4-simplex)
	TESSERACT = 1,         // 8-cell (hypercube)
	HEXADECACHORON = 2,    // 16-cell (4-orthoplex)
	ICOSITETRACHORON = 3,  // 24-cell
	HEXACOSICHORON = 4,    // 600-cell
	HECATONICOSACHORON = 5,// 120-cell
	NUM_POLYTOPES = 6
};

// Create a polytope of the given type, normalized to circumradius 1.5
Polytope createPolytope(PolytopeType type);
