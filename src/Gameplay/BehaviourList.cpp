#include "Gameplay/BehaviourList.h"

#include <algorithm>

namespace Gameplay
{
	BehaviourList::BehaviourList(const BehaviourList& other)
	{
		for (const Entry& entry : other.m_entries)
			m_entries.push_back({ entry.m_type, entry.m_type->m_copy(*entry.m_behaviour) });
	}

	BehaviourList& BehaviourList::operator=(const BehaviourList& other)
	{
		BehaviourList copy(other);
		m_entries.swap(copy.m_entries);
		return *this;
	}

	Behaviour* BehaviourList::Find(const BehaviourType& type) const
	{
		for (const Entry& entry : m_entries)
		{
			if (entry.m_type == &type)
				return entry.m_behaviour.get();
		}
		return nullptr;
	}

	Behaviour& BehaviourList::Add(const BehaviourType& type)
	{
		if (Behaviour* existing = Find(type))
			return *existing;

		// The types are in one array: their addresses follow the order of the registry
		const auto position = std::find_if(m_entries.begin(), m_entries.end(),
			[&type](const Entry& entry) { return entry.m_type > &type; });
		return *m_entries.insert(position, Entry{ &type, type.m_create() })->m_behaviour;
	}

	void BehaviourList::Remove(const BehaviourType& type)
	{
		m_entries.erase(std::remove_if(m_entries.begin(), m_entries.end(),
			[&type](const Entry& entry) { return entry.m_type == &type; }), m_entries.end());
	}
}
