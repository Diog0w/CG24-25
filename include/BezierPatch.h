#ifndef BEZIERPATCH_H
#define BEZIERPATCH_H

#include "Figure.h"
#include <vector>
#include <string>

class BezierPatch : public Figure {
private:
	std::vector<std::vector<int>> patchIndices;
	std::vector<Point> controlPoints;
	int tessellation;

	Point getControlPoint(int patchIndex, int u, int v);

	Point calculateBezierPoint(float u, float v, int patchIndex);

public:
	BezierPatch();
	~BezierPatch() override = default;

	bool parsePatchFile(const std::string& filename);

	void generatePatch(int tess);

	void generateTexCoords();

	std::pair<Point, Point> calculateDerivatives(float, float, int);

	void save(const char*);
	void load(const char*);

	void debug();

	void debugPatch(int,bool);

};

#endif // BEZIERPATCH_H