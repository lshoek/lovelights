#include "primitivemesh.h"

#include <nap/core.h>
#include <mesh.h>
#include <renderglobals.h>
#include <renderservice.h>
#include <glm/gtc/constants.hpp>

RTTI_BEGIN_CLASS_NO_DEFAULT_CONSTRUCTOR(nap::PrimitiveMesh)
	RTTI_PROPERTY("Usage", &nap::PrimitiveMesh::mUsage, nap::rtti::EPropertyMetaData::Default)
RTTI_END_CLASS

namespace nap
{
	static bool uploadVec3ToVec4(const std::vector<glm::vec3>& src, VertexBufferVec4& dst, float w, utility::ErrorState& errorState)
	{
		std::vector<glm::vec4> tmp;
		tmp.reserve(src.size());
		for (const auto& v : src)
			tmp.emplace_back(v.x, v.y, v.z, w);
		return dst.setData(tmp, errorState);
	}


	static uint swapBufferIndex(uint index)
	{
		return (index + 1) % 2;
	}


	/**
	 * PrimitiveMesh
	 */
	PrimitiveMesh::PrimitiveMesh(Core& core) :
		mRenderService(*core.getService<RenderService>()),
		mPositionBuffer({std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core)}),
		mNormalBuffer({std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core)}),
		mUVBuffer({std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core)}),
		mColorBuffer({std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core), std::make_unique<VertexBufferVec4>(core)})
	{ }


	bool PrimitiveMesh::initPrimitive(MeshInstance& source, uint numVertices, EDrawMode drawMode, EPolygonMode polygonMode, const std::vector<uint>& indices, utility::ErrorState& errorState)
	{
		const uint count = source.getNumVertices();

		// Create resources
		const std::vector buffers = { &mPositionBuffer, &mNormalBuffer, &mUVBuffer, &mColorBuffer };
		for (const auto* quad_buffer : buffers)
		{
			for (uint i = 0; i < QUAD_BUFFER_COUNT; i++)
			{
				auto& buf = (*quad_buffer)[i];
				switch (static_cast<EBufferRank>(i))
				{
					case EBufferRank::Original:
						buf->mMemoryUsage = EMemoryUsage::Static;
						buf->mClear = false;
						break;
					case EBufferRank::Readback:
						buf->mMemoryUsage = EMemoryUsage::DynamicRead;
						buf->mClear = false;
						break;
					default:
						buf->mMemoryUsage = EMemoryUsage::Static;
						buf->mClear = true;
				}
				buf->mCount = count;
				if (!buf->init(errorState))
					return false;
			}
		}

		// Create mesh instance
		mMeshInstance = std::make_unique<MeshInstance>(mRenderService);
		mMeshInstance->setNumVertices(numVertices);
		mMeshInstance->setUsage(mUsage);
		mMeshInstance->setDrawMode(drawMode);
		mMeshInstance->setPolygonMode(polygonMode);
		mMeshInstance->setCullMode(ECullMode::None);

		// Upload initial data for all vertex buffers from the source attributes
		const auto& pos_attr = source.getOrCreateAttribute<glm::vec3>(vertexid::position);
		const auto& nor_attr = source.getOrCreateAttribute<glm::vec3>(vertexid::normal);
		const auto& uv_attr = source.getOrCreateAttribute<glm::vec3>(vertexid::uv);
		const auto& col_attr = source.getOrCreateAttribute<glm::vec4>(vertexid::color);

		const std::vector<uint> copy_indices = { 0, 1, ORIGINAL_BUFFER_INDEX };
		for (const uint i : copy_indices)
		{
			if (!uploadVec3ToVec4(pos_attr.getData(), *mPositionBuffer[i], 1.0f, errorState))
				return false;

			if (!uploadVec3ToVec4(nor_attr.getData(), *mNormalBuffer[i], 0.0f, errorState))
				return false;

			if (!uploadVec3ToVec4(uv_attr.getData(), *mUVBuffer[i], 0.0f, errorState))
				return false;

			if (!mColorBuffer[i]->setData(col_attr.getData(), errorState))
				return false;
		}

		// Attributes
		const std::vector position_buffer(count, glm::zero<glm::vec4>());
		mMeshInstance->getOrCreateAttribute<glm::vec4>(vertexid::position).setData(position_buffer);

		const std::vector normal_buffer(count, glm::zero<glm::vec4>());
		mMeshInstance->getOrCreateAttribute<glm::vec4>(vertexid::normal).setData(normal_buffer);

		const std::vector uv_buffer(count, glm::zero<glm::vec4>());
		mMeshInstance->getOrCreateAttribute<glm::vec4>(vertexid::getUVName(0)).setData(uv_buffer);

		const std::vector color_buffer(count, glm::one<glm::vec4>());
		mMeshInstance->getOrCreateAttribute<glm::vec4>(vertexid::getColorName(0)).setData(color_buffer);

		auto& shape = mMeshInstance->createShape();
		shape.setIndices(const_cast<uint32*>(indices.data()), indices.size());

		return mMeshInstance->init(errorState);
	}


	void PrimitiveMesh::readback()
	{
		// Copy to readback
		assert(mRenderService.getCurrentCommandBuffer() != VK_NULL_HANDLE);
		const uint vert_count = mMeshInstance->getNumVertices();
		const VkBufferCopy region = { 0, 0, vert_count*sizeof(glm::vec4) };
		vkCmdCopyBuffer(mRenderService.getCurrentCommandBuffer(), getPositionBuffer(EBufferRank::Read).getBuffer(), getPositionBuffer(EBufferRank::Readback).getBuffer(), 1, &region);
		vkCmdCopyBuffer(mRenderService.getCurrentCommandBuffer(), getColorBuffer(EBufferRank::Read).getBuffer(), getColorBuffer(EBufferRank::Readback).getBuffer(), 1, &region);

		// Queue download
		getPositionBuffer(EBufferRank::Readback).asyncGetData([this, count = vert_count](const void *data, size_t size)
		{
			const size_t copy_bytes = count*sizeof(glm::vec4); assert(copy_bytes <= size);
			mPositionsLocal.resize(count);
			std::memcpy(mPositionsLocal.data(), data, copy_bytes);
		});

		// Queue download
		getColorBuffer(EBufferRank::Readback).asyncGetData([this, count = vert_count](const void *data, size_t size)
		{
			const size_t copy_bytes = count*sizeof(glm::vec4); assert(copy_bytes <= size);
			mColorsLocal.resize(count);
			std::memcpy(mColorsLocal.data(), data, copy_bytes);
		});
	}


	void PrimitiveMesh::reset()
	{
		mResetPositions = true;
		mResetNormals = true;
		mResetUVs = true;
		mResetColors = true;
	}


	VertexBufferVec4& PrimitiveMesh::getPositionBuffer(EBufferRank rank) const
	{
		return *mPositionBuffer[getBufferIndex(rank, mPositionBufferIndex, mResetPositions)];
	}


	VertexBufferVec4& PrimitiveMesh::getNormalBuffer(EBufferRank rank) const
	{
		return *mNormalBuffer[getBufferIndex(rank, mNormalBufferIndex, mResetNormals)];
	}


	VertexBufferVec4& PrimitiveMesh::getUVBuffer(EBufferRank rank) const
	{
		return *mUVBuffer[getBufferIndex(rank, mUVBufferIndex, mResetUVs)];
	}


	VertexBufferVec4& PrimitiveMesh::getColorBuffer(EBufferRank rank) const
	{
		return *mColorBuffer[getBufferIndex(rank, mColorBufferIndex, mResetColors)];
	}


	void PrimitiveMesh::swapPositionBuffer()
	{
		mResetPositions = false;
		mPositionBufferIndex = swapBufferIndex(mPositionBufferIndex);
	}


	void PrimitiveMesh::swapNormalBuffer()
	{
		mResetNormals = false;
		mNormalBufferIndex = swapBufferIndex(mNormalBufferIndex);
	}


	void PrimitiveMesh::swapUVBuffer()
	{
		mResetUVs = false;
		mUVBufferIndex = swapBufferIndex(mUVBufferIndex);
	}


	void PrimitiveMesh::swapColorBuffer()
	{
		mResetColors = false;
		mColorBufferIndex = swapBufferIndex(mColorBufferIndex);
	}


	uint PrimitiveMesh::getBufferIndex(EBufferRank rank, uint index, bool reset) const
	{
		switch(rank)
		{
			case EBufferRank::Read:
				return !reset ? swapBufferIndex(index) : ORIGINAL_BUFFER_INDEX;
			case EBufferRank::Write:
				return index;
			case EBufferRank::Original:
				return ORIGINAL_BUFFER_INDEX;
			case EBufferRank::Readback:
				return READBACK_BUFFER_INDEX;
			default:
				assert(false);
				return ORIGINAL_BUFFER_INDEX;
		}
	}
}
