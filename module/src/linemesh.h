#pragma once

// Local includes
#include "primitivemesh.h"

// External includes
#include <polyline.h>

namespace nap
{
	class NAPAPI LineMesh : public PrimitiveMesh
	{
		RTTI_ENABLE(PrimitiveMesh)
	public:
		LineMesh(Core& core);

		bool init(utility::ErrorState& errorState) override;

		ResourcePtr<PolyLine> mPolyLine; ///< Property: 'PolyLine' The source polyline

	};
}
