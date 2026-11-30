#include "ImpulseCache.h"
#include <algorithm>
#include "Profiler.h"

#include "TrackerMacros.h"

void ImpulseCache::Clear()
{
	m_starts.clear();
	m_pairImpulses.clear();
	m_planeImpulses.clear();
}

void ImpulseCache::Store(const std::vector<PaddedChunkCollisions>& chunks, const std::vector<uint32_t>& ids)
{
	PROFILE_SCOPE("Store Impulses");

	const size_t sphereCount = ids.size();

	m_planeImpulses.assign(sphereCount * kPlaneCount, 0.0f);
	m_starts.assign(sphereCount + 1, 0);

	// counting sort of the pairs by their lower id
	for (const PaddedChunkCollisions& chunk : chunks)
	{
		CountPairs(chunk.collisions, ids);
		CountPairs(chunk.crossingCollisions, ids);

		for (const PlaneContact& contact : chunk.planeContacts)
		{
			m_planeImpulses[ids[contact.sphere] * kPlaneCount + contact.plane] = contact.normalImpulse;
		}
	}

	for (size_t id = 0; id < sphereCount; id++)
	{
		m_starts[id + 1] += m_starts[id];
	}

	m_cursors.assign(m_starts.begin(), m_starts.end() - 1);
	m_pairImpulses.resize(m_starts[sphereCount]);

	for (const PaddedChunkCollisions& chunk : chunks)
	{
		StorePairs(chunk.collisions, ids);
		StorePairs(chunk.crossingCollisions, ids);
	}
}

void ImpulseCache::CountPairs(const std::vector<CollisionManifold>& collisions, const std::vector<uint32_t>& ids)
{
	for (const CollisionManifold& collision : collisions)
	{
		if (collision.normalImpulse <= 0.0f) continue; // spheres are not moving towards each other

		m_starts[std::min(ids[collision.sphereA], ids[collision.sphereB]) + 1]++;
	}
}

void ImpulseCache::StorePairs(const std::vector<CollisionManifold>& collisions, const std::vector<uint32_t>& ids)
{
	for (const CollisionManifold& collision : collisions)
	{
		if (collision.normalImpulse <= 0.0f) continue; // spheres are not moving towards each other

		const uint32_t target = m_cursors[std::min(ids[collision.sphereA], ids[collision.sphereB])]++;
		m_pairImpulses[target] = { std::max(ids[collision.sphereA], ids[collision.sphereB]), collision.normalImpulse };
	}
}

void ImpulseCache::Load(PaddedChunkCollisions& chunk, const std::vector<uint32_t>& ids) const
{
	for (CollisionManifold& collision : chunk.collisions)
	{
		collision.normalImpulse = FindPairImpulse(ids[collision.sphereA], ids[collision.sphereB]);
	}

	for (CollisionManifold& collision : chunk.crossingCollisions)
	{
		collision.normalImpulse = FindPairImpulse(ids[collision.sphereA], ids[collision.sphereB]);
	}

	for (PlaneContact& contact : chunk.planeContacts)
	{
		const size_t index = static_cast<size_t>(ids[contact.sphere]) * kPlaneCount + contact.plane;
		contact.normalImpulse = index < m_planeImpulses.size() ? m_planeImpulses[index] : 0.0f;
	}
}

float ImpulseCache::FindPairImpulse(uint32_t idA, uint32_t idB) const
{
	const uint32_t lowerId = std::min(idA, idB);
	const uint32_t higherId = std::max(idA, idB);

	// spheres added since the last step have nothing stored
	if (static_cast<size_t>(lowerId) + 1 >= m_starts.size())
	{
		return 0.0f;
	}

	for (uint32_t i = m_starts[lowerId]; i < m_starts[lowerId + 1]; i++)
	{
		if (m_pairImpulses[i].otherId == higherId)
		{
			return m_pairImpulses[i].normalImpulse;
		}
	}
	return 0.0f;
}
