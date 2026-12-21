#include "pointmesh.h"

// External includes
#include <numeric>
#include <nap/core.h>

RTTI_BEGIN_CLASS_NO_DEFAULT_CONSTRUCTOR(nap::PointMesh)
	RTTI_CONSTRUCTOR(nap::Core&)
	RTTI_PROPERTY("Mesh", &nap::PointMesh::mMesh, nap::rtti::EPropertyMetaData::Required)
RTTI_END_CLASS

namespace nap
{
	PointMesh::PointMesh(Core& core) : PrimitiveMesh(core) { }

	bool PointMesh::init(utility::ErrorState& errorState)
	{
		auto& src = mMesh->getMeshInstance();
		const uint count = src.getNumVertices();

		// One index per vertex
		std::vector<uint> indices(count);
		std::iota(indices.begin(), indices.end(), 0);
		return initPrimitive(src, count, EDrawMode::Points, EPolygonMode::Point, indices, errorState);
	}
}
