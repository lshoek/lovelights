#pragma once
#include "primitivemesh.h"

namespace nap
{
	class NAPAPI PointMesh : public PrimitiveMesh
	{
		RTTI_ENABLE(PrimitiveMesh)
	public:
		PointMesh(Core& core);

		bool init(utility::ErrorState& errorState) override;

		ResourcePtr<IMesh> mMesh; ///< Property: 'Mesh' The source mesh, every vertex becomes a point.
	};
}
