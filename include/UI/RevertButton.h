#pragma once

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace UI
{
	// "0.35", "on"... for the tooltip
	std::string GetValueText(bool value);
	std::string GetValueText(int value);
	std::string GetValueText(float value);
	std::string GetValueText(const std::string& value);
	std::string GetValueText(const glm::vec3& value);
	std::string GetValueText(const std::vector<std::string>& value);

	// Small button on the right of the last widget. True when it is clicked.
	bool DrawRevertButton(const std::string& savedText);

	// Call after the widget of "value" (and after its tooltip): if the value is not the saved one,
	// shows a button that puts the saved one back. Returns true if it did.
	template<class T>
	bool DrawRevert(T& value, const T& saved)
	{
		if (value == saved || !DrawRevertButton(GetValueText(saved)))
			return false;
		value = saved;
		return true;
	}

	// The same for the members of a struct: Reverter revert(light, &savedLight); revert(&Light::m_ambient);
	// Without saved version (an object that was just added), it shows nothing.
	template<class S>
	class Reverter
	{
	public:
		Reverter(S& current, const S* saved) : m_current(current), m_saved(saved) {}

		template<class T, class Owner>
		bool operator()(T Owner::* member) const
		{
			return m_saved != nullptr && DrawRevert(m_current.*member, m_saved->*member);
		}

	private:
		S& m_current;
		const S* m_saved;
	};
}
