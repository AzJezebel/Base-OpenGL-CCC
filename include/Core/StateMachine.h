#pragma once

#include <map>
#include <memory>
#include <optional>
#include <utility>

namespace Core
{
	// One state of a state machine. Id is an enum that names the states.
	template<class Id>
	class State
	{
	public:
		virtual ~State() = default;

		virtual void OnEnter(std::optional<Id> /*from*/) {} // empty for the very first state
		virtual void OnExit(Id /*to*/) {}
		virtual void Update(float /*deltaTime*/) {}
		virtual void DrawUI() {}
	};

	// Exactly one state is active. Reusable: the app uses it for its screens,
	// and the player can use another one for abilities (ladder, dash...).
	template<class Id>
	class StateMachine
	{
	public:
		void Add(Id id, std::unique_ptr<State<Id>> state) { m_states[id] = std::move(state); }

		// The change waits for ApplyRequest, so a state can safely ask for it from its own Update
		void Request(Id id) { m_requested = id; }

		// Call once per frame, outside of any state. True if the state changed.
		bool ApplyRequest()
		{
			if (!m_requested)
				return false;

			const Id next = *m_requested;
			m_requested.reset();
			if (m_current == next)
				return false;

			const std::optional<Id> previous = m_current;
			if (previous)
				m_states.at(*previous)->OnExit(next);

			m_current = next;
			m_states.at(next)->OnEnter(previous);
			return true;
		}

		void Update(float deltaTime)
		{
			if (m_current)
				m_states.at(*m_current)->Update(deltaTime);
		}

		void DrawUI()
		{
			if (m_current)
				m_states.at(*m_current)->DrawUI();
		}

		bool Is(Id id) const { return m_current == id; }

	private:
		std::map<Id, std::unique_ptr<State<Id>>> m_states;
		std::optional<Id> m_current;
		std::optional<Id> m_requested;
	};
}
