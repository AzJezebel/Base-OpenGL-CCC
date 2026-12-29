#pragma once

#include <string>
#include <vector>

namespace Gameplay { class Showroom; struct RoomStyle; }
namespace Resources { class Scene; }

namespace UI
{
	// They return true when the panel must close

	// Asks before making the room longer
	bool DrawExpandPanel(Gameplay::Showroom& showroom, const Resources::Scene& scene);

	// Image of one slot (the painting the player looked at), then the ones shared by the room: walls, floor...
	// "dropSlot" becomes the slot that receives a file dropped on the window.
	bool DrawImagesPanel(Gameplay::Showroom& showroom, const std::vector<Gameplay::RoomStyle>& styles, const Resources::Scene& scene,
		const std::string& slot, const std::string& label, std::string& dropSlot);

	// The textures of the room and its size, while the player walks
	bool HasRoomPanel(const Resources::Scene& scene);
	bool DrawRoomPanel(Gameplay::Showroom& showroom, const std::vector<Gameplay::RoomStyle>& styles, const Resources::Scene& scene,
		const std::string& help);
}
