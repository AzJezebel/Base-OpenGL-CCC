#pragma once

#include "LowRenderer/Mesh.h"

// Basic shapes, centered on the origin, 1 unit wide
namespace LowRenderer::Primitives
{
	Mesh CreateCube();
	Mesh CreateSphere(int slices = 48, int stacks = 24);
	Mesh CreatePlane();
}
