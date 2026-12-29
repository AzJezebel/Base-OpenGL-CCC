#include "Gameplay/BehaviourRegistry.h"

#include "Gameplay/Behaviours/AdjustableHeight.h"
#include "Gameplay/Behaviours/Blessing.h"
#include "Gameplay/Behaviours/Bookshelf.h"
#include "Gameplay/Behaviours/Collectible.h"
#include "Gameplay/Behaviours/CustomImage.h"
#include "Gameplay/Behaviours/Door.h"
#include "Gameplay/Behaviours/ExpandZone.h"
#include "Gameplay/Behaviours/FitPicture.h"
#include "Gameplay/Behaviours/Hover.h"
#include "Gameplay/Behaviours/InfoPanel.h"
#include "Gameplay/Behaviours/Interactable.h"
#include "Gameplay/Behaviours/LampSource.h"
#include "Gameplay/Behaviours/Nameplate.h"
#include "Gameplay/Behaviours/Repeat.h"
#include "Gameplay/Behaviours/SoundSource.h"
#include "Gameplay/Behaviours/Trigger.h"

#include <algorithm>

namespace Gameplay
{
	// Add new behaviours here. The order is the one of the editor and of the files.
	static void RegisterBehaviours(BehaviourRegistry& registry)
	{
		registry.Add<Collectible>("collectible", "Collectible");
		registry.Add<Door>("door", "Door");
		registry.Add<Interactable>("interactable", "Interactable");
		registry.Add<Trigger>("trigger", "Trigger");
		registry.Add<Repeat>("repeat", "Expandable block");
		registry.Add<ExpandZone>("expandZone", "Expand zone");
		registry.Add<CustomImage>("customImage", "Image of the player");
		registry.Add<LampSource>("lamp", "Lamp");
		registry.Add<Bookshelf>("bookshelf", "Bookshelf");
		registry.Add<Nameplate>("nameplate", "Nameplate");
		registry.Add<InfoPanel>("infoPanel", "Information panel");
		registry.Add<Blessing>("blessing", "Blessing");
		registry.Add<FitPicture>("fitPicture", "Fit the picture");
		registry.Add<AdjustableHeight>("adjustableHeight", "Adjustable height");
		registry.Add<Hover>("hover", "Hover");
		registry.Add<SoundSource>("sound", "Sound");
	}

	const BehaviourRegistry& GetBehaviourRegistry()
	{
		static const BehaviourRegistry REGISTRY = []
		{
			BehaviourRegistry registry;
			RegisterBehaviours(registry);
			return registry;
		}();
		return REGISTRY;
	}

	const BehaviourType* BehaviourRegistry::Find(const std::string& id) const
	{
		const auto it = std::find_if(m_types.begin(), m_types.end(), [&id](const BehaviourType& type) { return type.m_id == id; });
		return it != m_types.end() ? &*it : nullptr;
	}

	const BehaviourType& BehaviourRegistry::Find(std::type_index wanted) const
	{
		const auto it = std::find_if(m_types.begin(), m_types.end(), [wanted](const BehaviourType& type) { return type.m_class == wanted; });
		if (it == m_types.end())
			throw std::logic_error(std::string("behaviour not registered: ") + wanted.name());
		return *it;
	}
}
