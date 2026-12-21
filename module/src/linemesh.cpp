#include "linemesh.h"

#include <nap/core.h>

RTTI_BEGIN_CLASS_NO_DEFAULT_CONSTRUCTOR(nap::LineMesh)
	RTTI_CONSTRUCTOR(nap::Core&)
	RTTI_PROPERTY("PolyLine", &nap::LineMesh::mPolyLine, nap::rtti::EPropertyMetaData::Required)
RTTI_END_CLASS

namespace nap
{
	LineMesh::LineMesh(Core& core) : PrimitiveMesh(core) { }

	bool LineMesh::init(utility::ErrorState& errorState)
	{
		auto& poly = mPolyLine->getMeshInstance();
		const uint count = poly.getNumVertices();
		return initPrimitive(poly, std::max<uint>(count, 2), EDrawMode::LineStrip, EPolygonMode::Line, poly.getShape(0).getIndices(), errorState);
	}
}
