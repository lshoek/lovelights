/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

// Local Includes
#include "computepointscomponent.h"

// External Includes
#include <entity.h>

RTTI_BEGIN_CLASS(nap::ComputePointsComponent)
	RTTI_PROPERTY("PointMesh",			&nap::ComputePointsComponent::mPointMesh,	nap::rtti::EPropertyMetaData::Required)
	RTTI_PROPERTY("Velocity",			&nap::ComputePointsComponent::mVelocity,		nap::rtti::EPropertyMetaData::Default)
RTTI_END_CLASS

RTTI_BEGIN_CLASS_NO_DEFAULT_CONSTRUCTOR(nap::ComputePointsComponentInstance)
	RTTI_CONSTRUCTOR(nap::EntityInstance&, nap::Component&)
RTTI_END_CLASS

namespace nap
{
	ComputePointsComponentInstance::ComputePointsComponentInstance(EntityInstance& entity, Component& resource) :
		ComputeComponentInstance(entity, resource)
	{ }


	bool ComputePointsComponentInstance::init(utility::ErrorState& errorState)
	{
		if (!ComputeComponentInstance::init(errorState))
			return false;

		auto* resource = getComponent<ComputePointsComponent>();
		mPointMesh = resource->mPointMesh.get();
		mVelocity = resource->mVelocity;

		setInvocations(mPointMesh->getMeshInstance().getNumVertices());
		return true;
	}


	void ComputePointsComponentInstance::update(double deltaTime)
	{
		if (!mEnabled)
			return;

		auto* ubo = getMaterialInstance().getOrCreateUniform("UBO"); assert(ubo != nullptr);
		ubo->getOrCreateUniform<UniformFloatInstance>("velocity")->setValue(mVelocity);
		ubo->getOrCreateUniform<UniformFloatInstance>("deltaTime")->setValue(static_cast<float>(deltaTime));
	}


	void ComputePointsComponentInstance::onCompute(VkCommandBuffer commandBuffer, uint numInvocations)
	{
		if (!mEnabled)
			return;

		auto* binding = getMaterialInstance().getOrCreateBuffer<BufferBindingVec4Instance>("InPositions");
		binding->setBuffer(mPointMesh->getPositionBuffer(PointMesh::EBufferRank::Read));

		binding = getMaterialInstance().getOrCreateBuffer<BufferBindingVec4Instance>("OutPositions");
		binding->setBuffer(mPointMesh->getPositionBuffer(PointMesh::EBufferRank::Write));

		mPointMesh->swapPositionBuffer();

		ComputeComponentInstance::onCompute(commandBuffer, numInvocations);
	}
}
