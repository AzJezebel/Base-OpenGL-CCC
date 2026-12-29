#include "Gameplay/Behaviours/CustomImage.h"

#include "Gameplay/GameSession.h"
#include "Gameplay/Showroom.h"
#include "Resources/ResourcesManager.h"

#include <algorithm>

namespace Gameplay
{
	static constexpr float REACH = 4.8f; // meters, a little more than half of a wide room

	void CustomImage::Describe(FieldVisitor& fields)
	{
		fields.Add({ "slot", "Slot", "The objects with the same slot share one image, for example wall.\nEmpty: this object has its own image." }, m_slot);
		fields.Add({ "label", "Label", "Name shown to the player." }, m_label);
		fields.Add({ "prompt", "Prompt", "Empty: the player cannot use the object by looking at it." }, m_prompt);
		fields.Add({ "isPicture", "Picture", "Keeps the proportions of the image inside the object, and its colors without light." }, m_isPicture);
		fields.Add({ "proportions", "Proportions", "Width / height of the surface, if the model shows the texture only once.\nThe image is then cut instead of stretched. 0: repeated pattern.", 0.f, 32.f }, m_proportions);
		fields.Add({ "choices", "Choices", "Textures of the game offered to the player: every file of the resources\nfolder that starts like this, for example textures/wood/wall_" }, m_choices);
	}

	std::optional<Usage> CustomImage::GetUsage() const
	{
		if (m_prompt.empty())
			return std::nullopt;
		return Usage{ m_prompt, REACH };
	}

	std::vector<std::string> CustomImage::FindChoices() const
	{
		if (m_choices.empty())
			return {};

		std::vector<std::string> files = Resources::ResourcesManager::FindTextures();
		files.erase(std::remove_if(files.begin(), files.end(),
			[this](const std::string& file) { return file.compare(0, m_choices.size(), m_choices) != 0; }), files.end());
		return files;
	}

	const std::string& CustomImage::GetSlot(const Resources::SceneObject& object) const
	{
		return m_slot.empty() ? object.m_id : m_slot;
	}

	void CustomImage::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		if (game.GetShowroom() == nullptr)
			return;

		Resources::ObjectState& state = game.GetObjectState(object);
		state.m_texture = game.GetShowroom()->GetTexture(GetSlot(object), !m_isPicture);
		state.m_fullBright = m_isPicture && state.m_texture != nullptr;
		state.m_scale = glm::vec3(1.f);

		state.m_texCoordScale = glm::vec2(1.f);
		if (!state.m_texture)
			return;

		const float imageShape = static_cast<float>(state.m_texture->GetWidth()) / static_cast<float>(state.m_texture->GetHeight());
		if (!m_isPicture)
		{
			// Only the middle of the image if its shape is different
			if (m_proportions > 0.f)
				state.m_texCoordScale = glm::vec2(std::min(m_proportions / imageShape, 1.f), std::min(imageShape / m_proportions, 1.f));
			return;
		}

		// The biggest picture that fits in the object. It is flat along x or z.
		glm::vec3 size = object.m_transform.m_scale;
		const int widthAxis = size.x < size.z ? 2 : 0;
		const float objectShape = size[widthAxis] / size.y;
		state.m_scale[widthAxis] = std::min(imageShape / objectShape, 1.f);
		state.m_scale.y = std::min(objectShape / imageShape, 1.f);
	}

	void CustomImage::OnUse(GameSession& game, const Resources::SceneObject& object) const
	{
		if (!m_prompt.empty())
			game.OpenPanel(Panel::IMAGES, GetSlot(object), m_label);
	}
}
