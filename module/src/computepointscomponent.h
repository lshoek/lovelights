/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */
#pragma once

#include <computecomponent.h>
#include <pointmesh.h>

namespace nap
{
	class ComputePointsComponentInstance;

	/**
	 * ComputePointsComponent
	 */
	class NAPAPI ComputePointsComponent : public ComputeComponent
	{
		RTTI_ENABLE(ComputeComponent)
		DECLARE_COMPONENT(ComputePointsComponent, ComputePointsComponentInstance)
	public:
		ResourcePtr<PointMesh> mPointMesh;				//< Property 'PointMesh': the points to move
		float mVelocity = 0.05f;						//< Property 'Velocity': distance a point moves per second
	};


	/**
	 * ComputePointsComponentInstance
	 */
	class NAPAPI ComputePointsComponentInstance : public ComputeComponentInstance
	{
		RTTI_ENABLE(ComputeComponentInstance)
	public:
		ComputePointsComponentInstance(EntityInstance& entity, Component& resource);

		/**
		 * Initializes this component
		 */
		bool init(utility::ErrorState& errorState) override;

		/**
		 * Updates uniforms
		 */
		void update(double deltaTime) override;

		/**
		 * Binds buffers and dispatches
		 */
		void onCompute(VkCommandBuffer commandBuffer, uint numInvocations) override;

		/**
		 * @return the point mesh
		 */
		PointMesh& getPointMesh() const { return *mPointMesh; }

	protected:
		PointMesh* mPointMesh = nullptr;
		float mVelocity = 0.05f;
	};
}
