#pragma once

#include "Gameplay/BehaviourRegistry.h"

#include <memory>
#include <vector>

namespace Gameplay
{
	// The behaviours of one object, at most one of each kind. Copying it copies the behaviours.
	class BehaviourList
	{
	public:
		struct Entry
		{
			const BehaviourType* m_type = nullptr;
			std::unique_ptr<Behaviour> m_behaviour;
		};

		BehaviourList() = default;
		BehaviourList(const BehaviourList& other);
		BehaviourList& operator=(const BehaviourList& other);
		BehaviourList(BehaviourList&&) noexcept = default;
		BehaviourList& operator=(BehaviourList&&) noexcept = default;

		Behaviour& Add(const BehaviourType& type); // returns the existing one if there is one
		void Remove(const BehaviourType& type);
		Behaviour* Find(const BehaviourType& type) const;

		template<class T>
		T& Add() { return static_cast<T&>(Add(GetBehaviourRegistry().Find(typeid(T)))); }
		template<class T>
		T* Get() const { return static_cast<T*>(Find(GetBehaviourRegistry().Find(typeid(T)))); }

		bool IsEmpty() const { return m_entries.empty(); }
		std::vector<Entry>::const_iterator begin() const { return m_entries.begin(); }
		std::vector<Entry>::const_iterator end() const { return m_entries.end(); }

	private:
		std::vector<Entry> m_entries; // in the order of the registry
	};
}
