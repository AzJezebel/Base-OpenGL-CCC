#pragma once

#include <string>

namespace Gameplay { class Showroom; }

namespace UI
{
	// To write the titles of a shelf. Draw returns true when the user closes it.
	class BookPanel
	{
	public:
		void Open(); // before the first Draw
		bool Draw(Gameplay::Showroom& showroom, const std::string& shelf, const std::string& label);

	private:
		std::string m_newTitle;
		bool m_mustFocus = false;
	};
}
