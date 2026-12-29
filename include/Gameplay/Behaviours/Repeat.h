#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Part of a room that the player can make longer. At each expansion, the objects of the block
	// are copied one step further, and the objects of the end move one step further.
	class Repeat : public Behaviour
	{
	public:
		enum class Role
		{
			COPY, // part of the block
			MOVE  // part of the end: wall, expand zone...
		};

		void Describe(FieldVisitor& fields) override;
		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;

		// How many copies or steps after this number of expansions
		int GetCount(int expansions) const { return expansions / m_every; }

		Role m_role = Role::COPY;
		glm::vec3 m_step{ 0.f, 0.f, -6.f }; // length of the block, in its direction
		int m_every = 1;                    // expansions for one copy: a column every 3 blocks, for example
	};
}
