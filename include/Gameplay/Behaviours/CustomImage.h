#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Shows an image chosen by the player. The objects with the same slot share the same image
	// (all the walls), and an object without slot has its own (a painting).
	class CustomImage : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		bool NeedsId() const override { return m_slot.empty(); } // the save knows a painting by the id of its object
		std::optional<Usage> GetUsage() const override;

		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;
		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;

		const std::string& GetSlot(const Resources::SceneObject& object) const;

		std::string m_slot;
		std::string m_label = "Painting";
		std::string m_prompt = "Change the picture"; // empty: cannot be used by looking at it
		bool m_isPicture = true;                     // keeps its proportions and its real colors

		// Width / height of the surface where the texture is unrolled once (frame, column): the image is
		// cut instead of stretched. 0: a pattern repeated with the tiling of the object (wall, floor).
		float m_proportions = 0.f;

		// Start of the files the player can choose in resources/, for example textures/wood/wall_
		std::string m_choices;
		std::vector<std::string> FindChoices() const;
	};
}
