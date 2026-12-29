#pragma once

#include "Gameplay/Behaviour.h"

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <vector>

namespace Gameplay
{
	// How to make one kind of behaviour
	struct BehaviourType
	{
		std::string m_id;    // in the json files
		std::string m_label; // in the editor
		std::type_index m_class;
		std::function<std::unique_ptr<Behaviour>()> m_create;
		std::function<std::unique_ptr<Behaviour>(const Behaviour&)> m_copy;
	};

	// The list of all the behaviours, and the factory that creates them from their id
	class BehaviourRegistry
	{
	public:
		template<class T>
		void Add(const std::string& id, const std::string& label)
		{
			if (Find(id) != nullptr)
				throw std::logic_error("two behaviours have the id " + id);

			m_types.push_back({ id, label, typeid(T),
				[] { return std::make_unique<T>(); },
				[](const Behaviour& other) { return std::make_unique<T>(static_cast<const T&>(other)); } });
		}

		const BehaviourType* Find(const std::string& id) const; // nullptr if it does not exist
		const BehaviourType& Find(std::type_index type) const;
		const std::vector<BehaviourType>& GetTypes() const { return m_types; }

	private:
		std::vector<BehaviourType> m_types;
	};

	// Filled once by RegisterBehaviours, and never changed after
	const BehaviourRegistry& GetBehaviourRegistry();
}
