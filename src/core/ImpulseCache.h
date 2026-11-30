#pragma once
#include "Contacts.h"
#include <cstdint>
#include <vector>

// used to keep each collision impulse between steps for warm starting
class ImpulseCache
{
public:
	void Clear();

	// save the impulses for each collision after each step
	void Store(const std::vector<PaddedChunkCollisions>& chunks, const std::vector<uint32_t>& ids);

	// load back the impulses
	void Load(PaddedChunkCollisions& chunk, const std::vector<uint32_t>& ids) const;

private:
	struct CachedImpulse
	{
		uint32_t otherId;
		float normalImpulse;
	};

	void CountPairs(const std::vector<CollisionManifold>& collisions, const std::vector<uint32_t>& ids);
	void StorePairs(const std::vector<CollisionManifold>& collisions, const std::vector<uint32_t>& ids);
	float FindPairImpulse(uint32_t idA, uint32_t idB) const;

	// warm starting data for sphere vs sphere
	std::vector<uint32_t> m_starts;
	std::vector<uint32_t> m_cursors;
	std::vector<CachedImpulse> m_pairImpulses;

	// warm starting data for sphere vs planes
	std::vector<float> m_planeImpulses;
};
