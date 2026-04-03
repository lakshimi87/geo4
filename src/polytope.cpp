#include "polytope.h"
#include <cmath>
#include <algorithm>

static const double PHI = (1.0 + std::sqrt(5.0)) / 2.0;       // golden ratio ~1.618
static const double INV_PHI = 1.0 / PHI;                       // 1/phi ~0.618
static const double PHI_SQ = PHI * PHI;                        // phi^2 ~2.618
static const double INV_PHI_SQ = INV_PHI * INV_PHI;            // 1/phi^2 ~0.382
static const double SQRT5 = std::sqrt(5.0);

// ======== Vertex generation helpers ========

// Check if vertex already exists in the list
static bool isDuplicate(const std::vector<Vec4>& verts, const Vec4& v) {
	const double eps = 1e-6;
	for (const auto& u : verts) {
		if ((u - v).lengthSq() < eps * eps)
			return true;
	}
	return false;
}

// Add vertex if not already present
static void addVertex(std::vector<Vec4>& verts, const Vec4& v) {
	if (!isDuplicate(verts, v))
		verts.push_back(v);
}

// Add a vertex with all 16 sign combinations (duplicates from zeros are filtered)
static void addWithSigns(std::vector<Vec4>& verts, double a, double b, double c, double d) {
	for (int mask = 0; mask < 16; mask++) {
		double sa = (mask & 1) ? -1.0 : 1.0;
		double sb = (mask & 2) ? -1.0 : 1.0;
		double sc = (mask & 4) ? -1.0 : 1.0;
		double sd = (mask & 8) ? -1.0 : 1.0;
		addVertex(verts, {a * sa, b * sb, c * sc, d * sd});
	}
}

// All 24 permutations of 4 indices
static const int allPerms[24][4] = {
	{0,1,2,3},{0,1,3,2},{0,2,1,3},{0,2,3,1},{0,3,1,2},{0,3,2,1},
	{1,0,2,3},{1,0,3,2},{1,2,0,3},{1,2,3,0},{1,3,0,2},{1,3,2,0},
	{2,0,1,3},{2,0,3,1},{2,1,0,3},{2,1,3,0},{2,3,0,1},{2,3,1,0},
	{3,0,1,2},{3,0,2,1},{3,1,0,2},{3,1,2,0},{3,2,0,1},{3,2,1,0}
};

// 12 even permutations of 4 indices (alternating group A4)
static const int evenPerms[12][4] = {
	{0,1,2,3},{0,2,3,1},{0,3,1,2},
	{1,0,3,2},{1,2,0,3},{1,3,2,0},
	{2,0,1,3},{2,1,3,0},{2,3,0,1},
	{3,0,2,1},{3,1,0,2},{3,2,1,0}
};

// Add vertices for all permutations of base values, with all sign combinations
static void addAllPermsWithSigns(std::vector<Vec4>& verts, const double vals[4]) {
	for (int p = 0; p < 24; p++) {
		addWithSigns(verts,
			vals[allPerms[p][0]], vals[allPerms[p][1]],
			vals[allPerms[p][2]], vals[allPerms[p][3]]);
	}
}

// Add vertices for even permutations of base values, with all sign combinations
static void addEvenPermsWithSigns(std::vector<Vec4>& verts, const double vals[4]) {
	for (int p = 0; p < 12; p++) {
		addWithSigns(verts,
			vals[evenPerms[p][0]], vals[evenPerms[p][1]],
			vals[evenPerms[p][2]], vals[evenPerms[p][3]]);
	}
}

// ======== Edge computation ========

// Find edges by connecting vertex pairs at minimum pairwise distance
static void computeEdges(Polytope& p) {
	double minDistSq = 1e36;
	int n = (int)p.vertices.size();

	// First pass: find minimum pairwise distance
	for (int i = 0; i < n; i++) {
		for (int j = i + 1; j < n; j++) {
			double d2 = (p.vertices[i] - p.vertices[j]).lengthSq();
			if (d2 > 1e-8 && d2 < minDistSq)
				minDistSq = d2;
		}
	}

	// Second pass: add edges at minimum distance (with tolerance)
	double tol = minDistSq * 0.02;
	for (int i = 0; i < n; i++) {
		for (int j = i + 1; j < n; j++) {
			double d2 = (p.vertices[i] - p.vertices[j]).lengthSq();
			if (std::fabs(d2 - minDistSq) < tol)
				p.edges.push_back({i, j});
		}
	}
}

// ======== Normalization ========

// Scale all vertices so the circumradius equals targetRadius
static void normalize(Polytope& p, double targetRadius = 1.5) {
	double maxDist = 0;
	for (const auto& v : p.vertices) {
		double d = v.length();
		if (d > maxDist) maxDist = d;
	}
	if (maxDist > 1e-8) {
		double scale = targetRadius / maxDist;
		for (auto& v : p.vertices)
			v = v * scale;
	}
}

// ======== Individual polytope constructors ========

// 5-cell: 4D simplex, 5 vertices, 10 edges (complete graph K5)
static Polytope createPentachoron() {
	Polytope p;
	p.name = "5-CELL (PENTACHORON)";
	p.color[0] = 0.0f; p.color[1] = 1.0f; p.color[2] = 1.0f;

	// Regular tetrahedron in xyz-hyperplane, plus 5th vertex along w
	double s = 1.0 / std::sqrt(5.0);
	p.vertices = {
		{ 1,  1,  1, -s},
		{ 1, -1, -1, -s},
		{-1,  1, -1, -s},
		{-1, -1,  1, -s},
		{ 0,  0,  0,  4 * s}
	};

	// Complete graph: every pair of vertices is an edge
	for (int i = 0; i < 5; i++)
		for (int j = i + 1; j < 5; j++)
			p.edges.push_back({i, j});

	normalize(p);
	return p;
}

// 8-cell: hypercube, 16 vertices, 32 edges
static Polytope createTesseract() {
	Polytope p;
	p.name = "8-CELL (TESSERACT)";
	p.color[0] = 0.2f; p.color[1] = 1.0f; p.color[2] = 0.2f;

	// All sign combinations of (1, 1, 1, 1)
	for (int mask = 0; mask < 16; mask++) {
		double x = (mask & 1) ? 1.0 : -1.0;
		double y = (mask & 2) ? 1.0 : -1.0;
		double z = (mask & 4) ? 1.0 : -1.0;
		double w = (mask & 8) ? 1.0 : -1.0;
		p.vertices.push_back({x, y, z, w});
	}

	computeEdges(p);
	normalize(p);
	return p;
}

// 16-cell: 4D orthoplex, 8 vertices, 24 edges
static Polytope createHexadecachoron() {
	Polytope p;
	p.name = "16-CELL (HEXADECACHORON)";
	p.color[0] = 1.0f; p.color[1] = 1.0f; p.color[2] = 0.0f;

	// Unit vectors along each axis and their negatives
	p.vertices = {
		{ 1, 0, 0, 0}, {-1, 0, 0, 0},
		{ 0, 1, 0, 0}, { 0,-1, 0, 0},
		{ 0, 0, 1, 0}, { 0, 0,-1, 0},
		{ 0, 0, 0, 1}, { 0, 0, 0,-1}
	};

	computeEdges(p);
	normalize(p);
	return p;
}

// 24-cell: self-dual, 24 vertices, 96 edges
static Polytope createIcositetrachoron() {
	Polytope p;
	p.name = "24-CELL (ICOSITETRACHORON)";
	p.color[0] = 1.0f; p.color[1] = 0.5f; p.color[2] = 0.0f;

	// All permutations of (+-1, +-1, 0, 0)
	double vals[4] = {1, 1, 0, 0};
	addAllPermsWithSigns(p.vertices, vals);

	computeEdges(p);
	normalize(p);
	return p;
}

// 600-cell: 120 vertices, 720 edges
static Polytope createHexacosichoron() {
	Polytope p;
	p.name = "600-CELL (HEXACOSICHORON)";
	p.color[0] = 1.0f; p.color[1] = 0.3f; p.color[2] = 0.3f;

	// 8 vertices: permutations of (+-1, 0, 0, 0)
	double v1[4] = {1, 0, 0, 0};
	addAllPermsWithSigns(p.vertices, v1);

	// 16 vertices: all sign combinations of (0.5, 0.5, 0.5, 0.5)
	addWithSigns(p.vertices, 0.5, 0.5, 0.5, 0.5);

	// 96 vertices: even permutations of (phi/2, 1/2, 1/(2*phi), 0)
	double v3[4] = {PHI / 2.0, 0.5, INV_PHI / 2.0, 0};
	addEvenPermsWithSigns(p.vertices, v3);

	computeEdges(p);
	normalize(p);
	return p;
}

// 120-cell: 600 vertices, 1200 edges (dual of 600-cell)
static Polytope createHecatonicosachoron() {
	Polytope p;
	p.name = "120-CELL (HECATONICOSACHORON)";
	p.color[0] = 1.0f; p.color[1] = 0.0f; p.color[2] = 1.0f;

	// Circumradius = 2*sqrt(2) for these coordinates.
	// 7 families of vertices totaling 600:

	// Set 1 (24): all permutations of (0, 0, +-2, +-2)
	double v1[4] = {0, 0, 2, 2};
	addAllPermsWithSigns(p.vertices, v1);

	// Set 2 (64): all permutations of (+-1, +-1, +-1, +-sqrt5)
	double v2[4] = {1, 1, 1, SQRT5};
	addAllPermsWithSigns(p.vertices, v2);

	// Set 3 (64): all permutations of (+-phi^-2, +-phi, +-phi, +-phi)
	double v3[4] = {INV_PHI_SQ, PHI, PHI, PHI};
	addAllPermsWithSigns(p.vertices, v3);

	// Set 4 (64): all permutations of (+-phi^-1, +-phi^-1, +-phi^-1, +-phi^2)
	double v4[4] = {INV_PHI, INV_PHI, INV_PHI, PHI_SQ};
	addAllPermsWithSigns(p.vertices, v4);

	// Set 5 (96): even permutations of (0, +-phi^-2, +-1, +-phi^2)
	double v5[4] = {0, INV_PHI_SQ, 1, PHI_SQ};
	addEvenPermsWithSigns(p.vertices, v5);

	// Set 6 (96): even permutations of (0, +-phi^-1, +-phi, +-sqrt5)
	double v6[4] = {0, INV_PHI, PHI, SQRT5};
	addEvenPermsWithSigns(p.vertices, v6);

	// Set 7 (192): even permutations of (+-phi^-1, +-1, +-phi, +-2)
	double v7[4] = {INV_PHI, 1, PHI, 2};
	addEvenPermsWithSigns(p.vertices, v7);

	computeEdges(p);
	normalize(p);
	return p;
}

// ======== Public interface ========

Polytope createPolytope(PolytopeType type) {
	switch (type) {
		case PENTACHORON:       return createPentachoron();
		case TESSERACT:         return createTesseract();
		case HEXADECACHORON:    return createHexadecachoron();
		case ICOSITETRACHORON:  return createIcositetrachoron();
		case HEXACOSICHORON:    return createHexacosichoron();
		case HECATONICOSACHORON:return createHecatonicosachoron();
		default:                return createTesseract();
	}
}
