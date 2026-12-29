#pragma once

#include "Gameplay/FieldVisitor.h"
#include "Gameplay/Reading.h"
#include "LowRenderer/Lamp.h"

#include <optional>
#include <string>

namespace Resources { struct SceneObject; }

namespace Gameplay
{
	class GameSession;

	// For the objects the player can use by looking at them
	struct Usage
	{
		std::string m_prompt;
		float m_distance = 0.f; // reach, in meters
		bool m_facingIsEnough = false; // near it and turned towards it, even if something hides it
		bool m_onlyDetail = false; // look at the parts that keep their texture (see Material), not at the whole object
	};

	// A gameplay part of an object. To make a new one:
	//   1. a class in Gameplay/Behaviours, with its settings and the functions it needs below
	//   2. a line in RegisterBehaviours (BehaviourRegistry.cpp)
	// Saving, loading and the editor then work by themselves.
	//
	// The events are const: playing must never change the level. What changes during the game
	// goes in a small struct given by game.GetState<...>(object), see Door.
	class Behaviour
	{
	public:
		virtual ~Behaviour() = default;

		// Every setting, for saving, loading and the editor
		virtual void Describe(FieldVisitor& fields) = 0;

		// ---- What it does to the object ----
		virtual bool IsPassable() const { return false; }      // the player goes through it
		virtual bool IsZone() const { return false; }          // invisible in the game, outlined in the editor
		virtual bool ReceivesSignals() const { return false; } // can be the target of a button
		virtual bool NeedsId() const { return ReceivesSignals(); } // the object must have an id to work
		virtual std::optional<Usage> GetUsage() const { return std::nullopt; }
		virtual std::optional<LowRenderer::Lamp> GetLamp() const { return std::nullopt; } // direction relative to the object, position ignored
		virtual std::optional<Reading> Read(const GameSession& /*game*/, const Resources::SceneObject& /*object*/) const { return std::nullopt; }
		virtual bool IsGlowing() const { return false; }       // not darkened by the lack of light

		// ---- Events of the game ----
		virtual void OnStart(GameSession& /*game*/, const Resources::SceneObject& /*object*/) const {}
		virtual void OnUpdate(GameSession& /*game*/, const Resources::SceneObject& /*object*/, float /*dt*/) const {}
		virtual void OnTouch(GameSession& /*game*/, const Resources::SceneObject& /*object*/) const {}  // at each tick inside it
		virtual void OnUse(GameSession& /*game*/, const Resources::SceneObject& /*object*/) const {}
		virtual void OnSignal(GameSession& /*game*/, const Resources::SceneObject& /*object*/) const {}
	};
}
