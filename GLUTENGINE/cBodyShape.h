#ifndef BODY_SHAPE_H
#define BODY_SHAPE_H
#include <vector>
#include <cmath>
#include <algorithm>
#include <glm/glm.hpp>

// The outline of a 3D model as the player sees it: every triangle of the model,
// turned and scaled like the drawing, then flattened onto the screen plane.
// Two bodies touch when any of their triangles overlap.
class BodyShape
{
private:
	struct Triangle { glm::vec2 p[3]; };
	std::vector<Triangle> triangles;
	float reach = 0; // distance from the middle to the farthest corner

	// Two convex shapes are apart if some edge of either has a clear gap beside it.
	static bool gapBeside(const glm::vec2 *a, int na, const glm::vec2 *b, int nb)
	{
		for (int i = 0; i < na; i++)
		{
			glm::vec2 edge = a[(i + 1) % na] - a[i];
			glm::vec2 side(-edge.y, edge.x);
			float aMin = 1e30f, aMax = -1e30f, bMin = 1e30f, bMax = -1e30f;
			for (int k = 0; k < na; k++) { float d = glm::dot(side, a[k]); aMin = std::min(aMin, d); aMax = std::max(aMax, d); }
			for (int k = 0; k < nb; k++) { float d = glm::dot(side, b[k]); bMin = std::min(bMin, d); bMax = std::max(bMax, d); }
			if (aMax < bMin || bMax < aMin) return true;
		}
		return false;
	}
	static bool overlap(const glm::vec2 *a, int na, const glm::vec2 *b, int nb)
	{
		return !gapBeside(a, na, b, nb) && !gapBeside(b, nb, a, na);
	}

public:
	// "corners" holds three points per triangle; "turn" is the model's rotation.
	void build(const std::vector<glm::vec3> &corners, const glm::mat3 &turn, float scale)
	{
		triangles.clear();
		reach = 0;
		for (size_t i = 0; i + 2 < corners.size(); i += 3)
		{
			Triangle t;
			for (int c = 0; c < 3; c++)
			{
				glm::vec3 v = turn * corners[i + c] * scale;
				t.p[c] = glm::vec2(v.x, v.y);
				reach = std::max(reach, glm::length(t.p[c]));
			}
			glm::vec2 u = t.p[1] - t.p[0], v = t.p[2] - t.p[0];
			if (std::abs(u.x * v.y - u.y * v.x) > 1e-6f) // skip triangles seen edge-on
				triangles.push_back(t);
		}
	}

	// Same rotation as glRotatef(degrees, axis).
	static glm::mat3 rotation(float degrees, glm::vec3 axis)
	{
		axis = glm::normalize(axis);
		float a = degrees * 3.14159265f / 180, c = cos(a), s = sin(a);
		glm::mat3 m;
		for (int i = 0; i < 3; i++)
		{
			glm::vec3 e(i == 0, i == 1, i == 2);
			m[i] = e * c + glm::cross(axis, e) * s + axis * glm::dot(axis, e) * (1 - c);
		}
		return m;
	}

	// "size" enlarges this body. Rather than resize every triangle, the other
	// shape is moved and shrunk to match.

	// A circle that moved in a straight line. (Same start and end: a still circle.)
	bool touchesPath(glm::vec2 at, float size, glm::vec2 from, glm::vec2 to, float radius) const
	{
		from = (from - at) / size;
		to = (to - at) / size;
		radius /= size;
		if (std::min(from.x, to.x) - radius > reach || std::max(from.x, to.x) + radius < -reach
			|| std::min(from.y, to.y) - radius > reach || std::max(from.y, to.y) + radius < -reach) return false;

		// The path is a capsule: half a circle at each end.
		const int HALF = 7;
		glm::vec2 path[HALF * 2];
		float facing = atan2(to.y - from.y, to.x - from.x) - 1.5707963f;
		for (int i = 0; i < HALF; i++)
		{
			float a = facing + 3.14159265f * i / (HALF - 1);
			glm::vec2 rim(cos(a) * radius, sin(a) * radius);
			path[i] = to + rim;
			path[HALF + i] = from - rim;
		}
		for (size_t i = 0; i < triangles.size(); i++)
			if (overlap(triangles[i].p, 3, path, HALF * 2)) return true;
		return false;
	}

	bool touches(glm::vec2 at, float size, const BodyShape &other, glm::vec2 otherAt) const
	{
		glm::vec2 offset = (otherAt - at) / size;
		if (glm::length(offset) > reach + other.reach / size) return false;
		for (size_t j = 0; j < other.triangles.size(); j++)
		{
			glm::vec2 b[3];
			for (int c = 0; c < 3; c++) b[c] = other.triangles[j].p[c] / size + offset;
			for (size_t i = 0; i < triangles.size(); i++)
				if (overlap(triangles[i].p, 3, b, 3)) return true;
		}
		return false;
	}
};
#endif
