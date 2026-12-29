#pragma once

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace Gameplay
{
	// Name and limits of one setting of a behaviour
	struct Field
	{
		const char* m_id = "";      // in the json file: never change it, or saved levels lose the value
		const char* m_label = "";   // in the editor
		const char* m_tooltip = "";
		float m_min = 0.f;          // no limit when m_min and m_max are equal
		float m_max = 0.f;
		bool m_isLong = false;      // a text with several lines
		bool m_isSlider = false;    // a number moved between its limits
		bool m_isSound = false;     // a text that is a file of resources/sounds

		static Field Slider(const char* id, const char* label, const char* tooltip, float min, float max) { return { id, label, tooltip, min, max, false, true, false }; }
		static Field Sound(const char* id, const char* label, const char* tooltip) { return { id, label, tooltip, 0.f, 0.f, false, false, true }; }

		bool HasLimits() const { return m_min < m_max; }
	};

	struct Choice
	{
		const char* m_id = "";
		const char* m_label = "";
	};

	// Goes through the settings of a behaviour, to save them, load them or show them in the editor.
	// By default each function does nothing, so a visitor only writes the ones it needs.
	class FieldVisitor
	{
	public:
		virtual ~FieldVisitor() = default;

		virtual void Add(const Field& /*field*/, bool& /*value*/) {}
		virtual void Add(const Field& /*field*/, int& /*value*/) {}
		virtual void Add(const Field& /*field*/, float& /*value*/) {}
		virtual void Add(const Field& /*field*/, std::string& /*value*/) {}
		virtual void Add(const Field& /*field*/, glm::vec3& /*value*/) {}

		// "index" is the position in "choices"
		virtual void AddChoice(const Field& /*field*/, const std::vector<Choice>& /*choices*/, int& /*index*/) {}

		// Ids of other objects of the level
		virtual void AddTargets(const Field& /*field*/, std::vector<std::string>& /*ids*/) {}

		// Settings between the two are in their own { } in the json file, written only if "used"
		virtual void BeginGroup(const char* /*id*/, bool /*used*/) {}
		virtual void EndGroup() {}
	};
}
