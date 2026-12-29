#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// The object takes the shape of the picture next to it: its sides become shorter, not thinner. For a frame,
	// and the board behind the painting. Without an image it keeps its normal size.
	class FitPicture : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;

		float m_distance = 0.5f; // meters
		bool m_isMargin = false; // the board behind the painting: the player chooses its color
	};
}
