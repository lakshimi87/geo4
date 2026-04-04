// ======================================================================
// Geo4 - 4D Regular Polytope Viewer (Three.js version)
// ======================================================================

"use strict";

// ======== Mathematical constants ========

const PHI = (1 + Math.sqrt(5)) / 2;          // golden ratio ~1.618
const INV_PHI = 1 / PHI;                     // 1/phi ~0.618
const PHI_SQ = PHI * PHI;                    // phi^2 ~2.618
const INV_PHI_SQ = INV_PHI * INV_PHI;        // 1/phi^2 ~0.382
const SQRT5 = Math.sqrt(5);

// ======== Permutation tables ========

// All 24 permutations of [0,1,2,3]
const ALL_PERMS = [
	[0,1,2,3],[0,1,3,2],[0,2,1,3],[0,2,3,1],[0,3,1,2],[0,3,2,1],
	[1,0,2,3],[1,0,3,2],[1,2,0,3],[1,2,3,0],[1,3,0,2],[1,3,2,0],
	[2,0,1,3],[2,0,3,1],[2,1,0,3],[2,1,3,0],[2,3,0,1],[2,3,1,0],
	[3,0,1,2],[3,0,2,1],[3,1,0,2],[3,1,2,0],[3,2,0,1],[3,2,1,0]
];

// 12 even permutations of [0,1,2,3] (alternating group A4)
const EVEN_PERMS = [
	[0,1,2,3],[0,2,3,1],[0,3,1,2],
	[1,0,3,2],[1,2,0,3],[1,3,2,0],
	[2,0,1,3],[2,1,3,0],[2,3,0,1],
	[3,0,2,1],[3,1,0,2],[3,2,1,0]
];

// ======== Vertex generation helpers ========

// Squared distance between two 4D points
function distSq4D(a, b) {
	const dx = a[0] - b[0], dy = a[1] - b[1];
	const dz = a[2] - b[2], dw = a[3] - b[3];
	return dx * dx + dy * dy + dz * dz + dw * dw;
}

// Check if vertex v already exists in the list
function isDuplicate(verts, v) {
	const eps2 = 1e-12;
	for (let i = 0; i < verts.length; i++) {
		if (distSq4D(verts[i], v) < eps2) return true;
	}
	return false;
}

// Add vertex if not duplicate
function addVertex(verts, v) {
	if (!isDuplicate(verts, v))
		verts.push(v);
}

// Add all 16 sign combinations of [a, b, c, d]
function addWithSigns(verts, a, b, c, d) {
	for (let mask = 0; mask < 16; mask++) {
		const sa = (mask & 1) ? -1 : 1;
		const sb = (mask & 2) ? -1 : 1;
		const sc = (mask & 4) ? -1 : 1;
		const sd = (mask & 8) ? -1 : 1;
		addVertex(verts, [a * sa, b * sb, c * sc, d * sd]);
	}
}

// Generate all 24 permutations of vals with all sign combinations
function addAllPermsWithSigns(verts, vals) {
	for (const p of ALL_PERMS) {
		addWithSigns(verts, vals[p[0]], vals[p[1]], vals[p[2]], vals[p[3]]);
	}
}

// Generate 12 even permutations of vals with all sign combinations
function addEvenPermsWithSigns(verts, vals) {
	for (const p of EVEN_PERMS) {
		addWithSigns(verts, vals[p[0]], vals[p[1]], vals[p[2]], vals[p[3]]);
	}
}

// ======== Edge computation ========

// Find edges by connecting vertex pairs at minimum pairwise distance
function computeEdges(vertices) {
	let minDistSq = Infinity;
	const n = vertices.length;

	// First pass: find minimum pairwise distance
	for (let i = 0; i < n; i++) {
		for (let j = i + 1; j < n; j++) {
			const d2 = distSq4D(vertices[i], vertices[j]);
			if (d2 > 1e-8 && d2 < minDistSq)
				minDistSq = d2;
		}
	}

	// Second pass: collect all pairs at minimum distance
	const edges = [];
	const tol = minDistSq * 0.02;
	for (let i = 0; i < n; i++) {
		for (let j = i + 1; j < n; j++) {
			if (Math.abs(distSq4D(vertices[i], vertices[j]) - minDistSq) < tol)
				edges.push([i, j]);
		}
	}
	return edges;
}

// Scale all vertices to a target circumradius
function normalizeVertices(vertices, targetRadius) {
	let maxDist = 0;
	for (const v of vertices) {
		const d = Math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
		if (d > maxDist) maxDist = d;
	}
	if (maxDist > 1e-8) {
		const scale = targetRadius / maxDist;
		for (let i = 0; i < vertices.length; i++) {
			vertices[i] = [
				vertices[i][0] * scale,
				vertices[i][1] * scale,
				vertices[i][2] * scale,
				vertices[i][3] * scale
			];
		}
	}
}

// ======== Polytope definitions ========

const POLYTOPE_DEFS = [
	{
		name: "5-CELL (PENTACHORON)",
		color: [0.0, 1.0, 1.0],
		threeColor: 0x00ffff,
		build: function () {
			// 4D simplex: 5 vertices, 10 edges (complete graph K5)
			const s = 1 / Math.sqrt(5);
			const vertices = [
				[1, 1, 1, -s],
				[1, -1, -1, -s],
				[-1, 1, -1, -s],
				[-1, -1, 1, -s],
				[0, 0, 0, 4 * s]
			];
			// Every pair is an edge
			const edges = [];
			for (let i = 0; i < 5; i++)
				for (let j = i + 1; j < 5; j++)
					edges.push([i, j]);
			return { vertices, edges };
		}
	},
	{
		name: "8-CELL (TESSERACT)",
		color: [0.2, 1.0, 0.2],
		threeColor: 0x33ff33,
		build: function () {
			// Hypercube: 16 vertices at all sign combinations of (1,1,1,1)
			const vertices = [];
			for (let mask = 0; mask < 16; mask++) {
				vertices.push([
					(mask & 1) ? 1 : -1,
					(mask & 2) ? 1 : -1,
					(mask & 4) ? 1 : -1,
					(mask & 8) ? 1 : -1
				]);
			}
			return { vertices, edges: computeEdges(vertices) };
		}
	},
	{
		name: "16-CELL (HEXADECACHORON)",
		color: [1.0, 1.0, 0.0],
		threeColor: 0xffff00,
		build: function () {
			// 4D orthoplex: 8 vertices on axes
			const vertices = [
				[1, 0, 0, 0], [-1, 0, 0, 0],
				[0, 1, 0, 0], [0, -1, 0, 0],
				[0, 0, 1, 0], [0, 0, -1, 0],
				[0, 0, 0, 1], [0, 0, 0, -1]
			];
			return { vertices, edges: computeEdges(vertices) };
		}
	},
	{
		name: "24-CELL (ICOSITETRACHORON)",
		color: [1.0, 0.5, 0.0],
		threeColor: 0xff8800,
		build: function () {
			// Self-dual: all permutations of (+-1, +-1, 0, 0)
			const vertices = [];
			addAllPermsWithSigns(vertices, [1, 1, 0, 0]);
			return { vertices, edges: computeEdges(vertices) };
		}
	},
	{
		name: "600-CELL (HEXACOSICHORON)",
		color: [1.0, 0.3, 0.3],
		threeColor: 0xff4d4d,
		build: function () {
			// 120 vertices, 720 edges
			const vertices = [];
			// 8 vertices: permutations of (+-1, 0, 0, 0)
			addAllPermsWithSigns(vertices, [1, 0, 0, 0]);
			// 16 vertices: all signs of (0.5, 0.5, 0.5, 0.5)
			addWithSigns(vertices, 0.5, 0.5, 0.5, 0.5);
			// 96 vertices: even permutations of (phi/2, 0.5, 1/(2*phi), 0)
			addEvenPermsWithSigns(vertices, [PHI / 2, 0.5, INV_PHI / 2, 0]);
			return { vertices, edges: computeEdges(vertices) };
		}
	},
	{
		name: "120-CELL (HECATONICOSACHORON)",
		color: [1.0, 0.0, 1.0],
		threeColor: 0xff00ff,
		build: function () {
			// 600 vertices, 1200 edges (dual of 600-cell)
			const vertices = [];
			// Set 1 (24): all permutations of (0, 0, +-2, +-2)
			addAllPermsWithSigns(vertices, [0, 0, 2, 2]);
			// Set 2 (64): all permutations of (+-1, +-1, +-1, +-sqrt5)
			addAllPermsWithSigns(vertices, [1, 1, 1, SQRT5]);
			// Set 3 (64): all permutations of (+-phi^-2, +-phi, +-phi, +-phi)
			addAllPermsWithSigns(vertices, [INV_PHI_SQ, PHI, PHI, PHI]);
			// Set 4 (64): all permutations of (+-phi^-1, +-phi^-1, +-phi^-1, +-phi^2)
			addAllPermsWithSigns(vertices, [INV_PHI, INV_PHI, INV_PHI, PHI_SQ]);
			// Set 5 (96): even permutations of (0, +-phi^-2, +-1, +-phi^2)
			addEvenPermsWithSigns(vertices, [0, INV_PHI_SQ, 1, PHI_SQ]);
			// Set 6 (96): even permutations of (0, +-phi^-1, +-phi, +-sqrt5)
			addEvenPermsWithSigns(vertices, [0, INV_PHI, PHI, SQRT5]);
			// Set 7 (192): even permutations of (+-phi^-1, +-1, +-phi, +-2)
			addEvenPermsWithSigns(vertices, [INV_PHI, 1, PHI, 2]);
			return { vertices, edges: computeEdges(vertices) };
		}
	}
];

// ======== Build all polytopes ========

function buildAllPolytopes() {
	const polytopes = [];
	for (const def of POLYTOPE_DEFS) {
		const { vertices, edges } = def.build();
		normalizeVertices(vertices, 1.5);
		polytopes.push({
			name: def.name,
			color: def.color,
			threeColor: def.threeColor,
			vertices: vertices,
			edges: edges
		});
		console.log(`  ${def.name}: ${vertices.length} vertices, ${edges.length} edges`);
	}
	return polytopes;
}

// ======== 4D Rotation ========

// Rotate in a plane defined by two coordinate axes
function rotate4D(v, axis1, axis2, angle) {
	const c = Math.cos(angle), s = Math.sin(angle);
	const out = [v[0], v[1], v[2], v[3]];
	const a = out[axis1], b = out[axis2];
	out[axis1] = a * c - b * s;
	out[axis2] = a * s + b * c;
	return out;
}

// Apply combined 4D rotation with incommensurate speeds
function applyRotation(v, t) {
	let r = v;
	r = rotate4D(r, 0, 3, t * 0.50);  // XW plane
	r = rotate4D(r, 1, 2, t * 0.35);  // YZ plane
	r = rotate4D(r, 0, 1, t * 0.22);  // XY plane
	return r;
}

// ======== 4D -> 3D perspective projection ========

function project4Dto3D(v, dist) {
	const scale = dist / (dist - v[3]);
	return [v[0] * scale, v[1] * scale, v[2] * scale];
}

// ======== Simple orbit controls (mouse + touch) ========

class OrbitControls {
	constructor(camera, domElement) {
		this.camera = camera;
		this.domElement = domElement;
		this.theta = 0.5;
		this.phi = Math.PI / 2 - 0.3;
		this.distance = 6.0;
		this.targetTheta = this.theta;
		this.targetPhi = this.phi;
		this.targetDistance = this.distance;
		this._dragging = false;
		this._lastX = 0;
		this._lastY = 0;
		this._lastTouchDist = 0;

		// Mouse events
		domElement.addEventListener("mousedown", (e) => {
			this._dragging = true;
			this._lastX = e.clientX;
			this._lastY = e.clientY;
		});
		window.addEventListener("mousemove", (e) => {
			if (!this._dragging) return;
			const dx = e.clientX - this._lastX;
			const dy = e.clientY - this._lastY;
			this.targetTheta -= dx * 0.005;
			this.targetPhi = Math.max(0.1, Math.min(Math.PI - 0.1,
				this.targetPhi + dy * 0.005));
			this._lastX = e.clientX;
			this._lastY = e.clientY;
		});
		window.addEventListener("mouseup", () => {
			this._dragging = false;
		});
		domElement.addEventListener("wheel", (e) => {
			this.targetDistance *= 1 + e.deltaY * 0.001;
			this.targetDistance = Math.max(2, Math.min(20, this.targetDistance));
			e.preventDefault();
		}, { passive: false });

		// Touch events
		domElement.addEventListener("touchstart", (e) => {
			if (e.touches.length === 1) {
				this._dragging = true;
				this._lastX = e.touches[0].clientX;
				this._lastY = e.touches[0].clientY;
			} else if (e.touches.length === 2) {
				this._lastTouchDist = Math.hypot(
					e.touches[0].clientX - e.touches[1].clientX,
					e.touches[0].clientY - e.touches[1].clientY
				);
			}
			e.preventDefault();
		}, { passive: false });
		domElement.addEventListener("touchmove", (e) => {
			if (e.touches.length === 1 && this._dragging) {
				const dx = e.touches[0].clientX - this._lastX;
				const dy = e.touches[0].clientY - this._lastY;
				this.targetTheta -= dx * 0.005;
				this.targetPhi = Math.max(0.1, Math.min(Math.PI - 0.1,
					this.targetPhi + dy * 0.005));
				this._lastX = e.touches[0].clientX;
				this._lastY = e.touches[0].clientY;
			} else if (e.touches.length === 2) {
				const dist = Math.hypot(
					e.touches[0].clientX - e.touches[1].clientX,
					e.touches[0].clientY - e.touches[1].clientY
				);
				if (this._lastTouchDist > 0) {
					this.targetDistance *= this._lastTouchDist / dist;
					this.targetDistance = Math.max(2, Math.min(20, this.targetDistance));
				}
				this._lastTouchDist = dist;
			}
			e.preventDefault();
		}, { passive: false });
		domElement.addEventListener("touchend", () => {
			this._dragging = false;
			this._lastTouchDist = 0;
		});

		this.update(1);
	}

	// Reset to default view
	reset() {
		this.targetTheta = 0.5;
		this.targetPhi = Math.PI / 2 - 0.3;
		this.targetDistance = 6.0;
	}

	// Smooth interpolation update
	update(damping) {
		this.theta += (this.targetTheta - this.theta) * damping;
		this.phi += (this.targetPhi - this.phi) * damping;
		this.distance += (this.targetDistance - this.distance) * damping;

		this.camera.position.set(
			this.distance * Math.sin(this.phi) * Math.sin(this.theta),
			this.distance * Math.cos(this.phi),
			this.distance * Math.sin(this.phi) * Math.cos(this.theta)
		);
		this.camera.lookAt(0, 0, 0);
	}
}

// ======================================================================
// Application
// ======================================================================

(function () {
	// ---- State ----
	let currentType = 0;
	let rotating = true;
	let rotationTime = 0;
	const projDist4D = 4.0;
	let polytopes = [];

	// ---- Three.js scene setup ----
	const scene = new THREE.Scene();
	scene.background = new THREE.Color(0x020206);

	const camera = new THREE.PerspectiveCamera(
		45, window.innerWidth / window.innerHeight, 0.1, 100
	);

	const renderer = new THREE.WebGLRenderer({ antialias: true });
	renderer.setSize(window.innerWidth, window.innerHeight);
	renderer.setPixelRatio(window.devicePixelRatio);
	document.getElementById("canvas-container").appendChild(renderer.domElement);

	const controls = new OrbitControls(camera, renderer.domElement);

	// ---- Geometry buffers (pre-allocated for max polytope: 120-cell) ----
	const MAX_EDGES = 1200;
	const MAX_VERTS = 600;

	// Line segments for edges
	const linePositions = new Float32Array(MAX_EDGES * 6);
	const lineColors = new Float32Array(MAX_EDGES * 6);
	const lineGeometry = new THREE.BufferGeometry();
	lineGeometry.setAttribute("position", new THREE.BufferAttribute(linePositions, 3));
	lineGeometry.setAttribute("color", new THREE.BufferAttribute(lineColors, 3));
	const lineMaterial = new THREE.LineBasicMaterial({
		vertexColors: true,
		transparent: true,
		opacity: 0.85
	});
	const lineMesh = new THREE.LineSegments(lineGeometry, lineMaterial);
	scene.add(lineMesh);

	// Points for vertices
	const pointPositions = new Float32Array(MAX_VERTS * 3);
	const pointColors = new Float32Array(MAX_VERTS * 3);
	const pointGeometry = new THREE.BufferGeometry();
	pointGeometry.setAttribute("position", new THREE.BufferAttribute(pointPositions, 3));
	pointGeometry.setAttribute("color", new THREE.BufferAttribute(pointColors, 3));
	const pointMaterial = new THREE.PointsMaterial({
		vertexColors: true,
		size: 4,
		sizeAttenuation: false,
		transparent: true,
		opacity: 0.9
	});
	const pointMesh = new THREE.Points(pointGeometry, pointMaterial);
	scene.add(pointMesh);

	// ---- Update geometry from current polytope state ----
	function updateGeometry() {
		const poly = polytopes[currentType];
		if (!poly) return;

		const maxW = 1.5;

		// Compute rotated + projected vertices
		const projected = [];
		const wCoords = [];
		for (let i = 0; i < poly.vertices.length; i++) {
			const rv = rotating
				? applyRotation(poly.vertices[i], rotationTime)
				: poly.vertices[i];
			wCoords.push(rv[3]);
			projected.push(project4Dto3D(rv, projDist4D));
		}

		// Update edge line segments
		for (let i = 0; i < poly.edges.length; i++) {
			const [a, b] = poly.edges[i];
			const pa = projected[a], pb = projected[b];

			const idx = i * 6;
			linePositions[idx + 0] = pa[0];
			linePositions[idx + 1] = pa[1];
			linePositions[idx + 2] = pa[2];
			linePositions[idx + 3] = pb[0];
			linePositions[idx + 4] = pb[1];
			linePositions[idx + 5] = pb[2];

			// Depth-based coloring: brighter when w is larger (closer in 4D)
			for (let k = 0; k < 2; k++) {
				const w = wCoords[k === 0 ? a : b];
				const brightness = Math.max(0.15, Math.min(1.0,
					0.25 + 0.75 * (w + maxW) / (2.0 * maxW)));
				const ci = idx + k * 3;
				lineColors[ci + 0] = poly.color[0] * brightness;
				lineColors[ci + 1] = poly.color[1] * brightness;
				lineColors[ci + 2] = poly.color[2] * brightness;
			}
		}
		lineGeometry.setDrawRange(0, poly.edges.length * 2);
		lineGeometry.attributes.position.needsUpdate = true;
		lineGeometry.attributes.color.needsUpdate = true;

		// Update vertex points
		for (let i = 0; i < poly.vertices.length; i++) {
			const p = projected[i];
			const idx = i * 3;
			pointPositions[idx + 0] = p[0];
			pointPositions[idx + 1] = p[1];
			pointPositions[idx + 2] = p[2];

			const w = wCoords[i];
			const brightness = Math.max(0.15, Math.min(1.0,
				0.25 + 0.75 * (w + maxW) / (2.0 * maxW)));
			pointColors[idx + 0] = poly.color[0] * brightness;
			pointColors[idx + 1] = poly.color[1] * brightness;
			pointColors[idx + 2] = poly.color[2] * brightness;
		}
		pointGeometry.setDrawRange(0, poly.vertices.length);
		pointGeometry.attributes.position.needsUpdate = true;
		pointGeometry.attributes.color.needsUpdate = true;

		// Adjust point size based on complexity
		pointMaterial.size = poly.vertices.length > 200 ? 2 : 4;
	}

	// ---- UI updates ----
	function updateUI() {
		const poly = polytopes[currentType];
		if (!poly) return;

		// Update button states
		document.querySelectorAll(".poly-btn").forEach((btn) => {
			btn.classList.toggle("active", parseInt(btn.dataset.type) === currentType);
		});

		// Update info text
		document.getElementById("poly-name").textContent = poly.name;
		document.getElementById("vert-count").textContent = "V: " + poly.vertices.length;
		document.getElementById("edge-count").textContent = "E: " + poly.edges.length;

		// Update rotation button
		const rotBtn = document.getElementById("rotate-btn");
		if (rotating) {
			rotBtn.textContent = "\u25B6 Rotating";
			rotBtn.classList.remove("paused");
		} else {
			rotBtn.textContent = "\u275A\u275A Paused";
			rotBtn.classList.add("paused");
		}
	}

	function selectPolytope(type) {
		currentType = Math.max(0, Math.min(5, type));
		updateUI();
	}

	// ---- Event listeners ----
	document.querySelectorAll(".poly-btn").forEach((btn) => {
		btn.addEventListener("click", () => {
			selectPolytope(parseInt(btn.dataset.type));
		});
	});

	document.getElementById("rotate-btn").addEventListener("click", () => {
		rotating = !rotating;
		updateUI();
	});

	// Keyboard shortcuts
	window.addEventListener("keydown", (e) => {
		if (e.key >= "1" && e.key <= "6") {
			selectPolytope(parseInt(e.key) - 1);
		} else if (e.key === " " || e.code === "Space") {
			rotating = !rotating;
			updateUI();
			e.preventDefault();
		} else if (e.key === "r" || e.key === "R") {
			controls.reset();
			rotationTime = 0;
		}
	});

	// Window resize
	window.addEventListener("resize", () => {
		camera.aspect = window.innerWidth / window.innerHeight;
		camera.updateProjectionMatrix();
		renderer.setSize(window.innerWidth, window.innerHeight);
	});

	// ---- Animation loop ----
	let lastTime = performance.now();

	function animate() {
		requestAnimationFrame(animate);

		const now = performance.now();
		const dt = (now - lastTime) / 1000;
		lastTime = now;

		if (rotating) {
			rotationTime += dt;
		}

		// Smooth camera interpolation
		controls.update(0.1);

		updateGeometry();
		renderer.render(scene, camera);
	}

	// ---- Initialize ----
	console.log("Generating 4D regular polytopes...");
	polytopes = buildAllPolytopes();
	console.log("Done. " + polytopes.length + " polytopes ready.");

	// Hide loading overlay
	const loading = document.getElementById("loading");
	if (loading) {
		loading.classList.add("hidden");
		setTimeout(() => loading.remove(), 600);
	}

	updateUI();
	animate();
})();
