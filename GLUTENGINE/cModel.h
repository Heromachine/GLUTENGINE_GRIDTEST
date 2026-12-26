#ifndef  CLASS_MODEL_H
#define CLASS_MODEL_H
#include "cTexture.h"
#include"cObjectLoader.h"

class Model3D
{
private: 

	string name; 
	ObjectLoader Loader;

	std::vector < glm::vec3 > vertices;
	std::vector < glm::vec2 > uvs;
	std::vector < glm::vec3 > normals;

	std::vector< unsigned int > vertexIndices;
	std::vector< unsigned int > uvIndices;
	std::vector< unsigned int > normalIndices;



public: 

	Model3D() {}
	Model3D(const char * meshPath)
	{
		Loader.loadOBJ02(meshPath, vertices, uvs, normals, vertexIndices, uvIndices, normalIndices);
	}

	// The first draw uploads the model to the graphics card; later draws reuse it.
	void DrawMesh()
	{
		if (!displayList)
			Upload();
		glCallList(displayList);
	}

	// Three points per triangle, for collision checks.
	std::vector<glm::vec3> GetCorners() const
	{
		std::vector<glm::vec3> corners;
		for (size_t i = 0; i < vertexIndices.size(); i++)
			corners.push_back(vertices.at(vertexIndices[i] - 1));
		return corners;
	}

private:

	GLuint displayList = 0;

	void Upload()
	{
		displayList = glGenLists(1);
		glNewList(displayList, GL_COMPILE);
		glBegin(GL_TRIANGLES);
		for (size_t i = 0; i + 2 < vertexIndices.size(); i += 3)
		{
			glm::vec3 p[3], n[3];
			for (int c = 0; c < 3; c++)
			{
				p[c] = vertices.at(vertexIndices[i + c] - 1);
				n[c] = normals.at(normalIndices[i + c] - 1);
			}
			// Some exporters list corners clockwise. Trust the normals, so the
			// outside of the model is always the side that gets drawn.
			bool flip = glm::dot(glm::cross(p[1] - p[0], p[2] - p[0]), n[0] + n[1] + n[2]) < 0;
			for (int c = 0; c < 3; c++)
			{
				int k = flip ? 2 - c : c;
				const glm::vec2 &uv = uvs.at(uvIndices[i + k] - 1);
				// glVertex sends the point, so its normal has to come first.
				glNormal3f(n[k].x, n[k].y, n[k].z);
				glTexCoord2f(uv.x, uv.y);
				glVertex3f(p[k].x, p[k].y, p[k].z);
			}
		}
		glEnd();
		glEndList();
	}

};



#endif // ! CLASS_MODEL_H

