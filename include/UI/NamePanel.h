#pragma once

#include <string>

namespace Gameplay { class Showroom; }

namespace UI
{
	// To write on a plate, or in an information panel. Draw returns true when the user closes it.
	class NamePanel
	{
	public:
		void Open(); // before the first Draw
		bool Draw(Gameplay::Showroom& showroom, const std::string& plate, const std::string& label, bool isPlate);

	private:
		bool m_mustFocus = false;
	};
}
