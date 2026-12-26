// Linux stand-in for GLEW: libGL exports these functions directly.
#ifndef LINUX_GLEW_SHIM_H
#define LINUX_GLEW_SHIM_H
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glu.h>
static inline int glewInit() { return 0; }
#endif
