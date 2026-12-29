#include "UI/ShowroomPanels.h"

#include "Core/Platform.h"
#include "Gameplay/Behaviours/AdjustableHeight.h"
#include "Gameplay/Behaviours/CustomImage.h"
#include "Gameplay/Behaviours/Repeat.h"
#include "Gameplay/RoomStyle.h"
#include "Gameplay/Showroom.h"
#include "Resources/ImageImport.h"
#include "Resources/Scene.h"
#include "UI/GameStyle.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>

namespace UI
{
	// See Scaled
	static constexpr float PANEL_WIDTH = 440.f;
	static constexpr float PICTURE_SIZE = 130.f; // of the small images
	static constexpr float PATTERN_SIZE = 66.f;
	static constexpr float BUTTON_HEIGHT = 40.f;

	bool DrawExpandPanel(Gameplay::Showroom& showroom, const Resources::Scene& scene)
	{
		// Paintings in one block: the images that are not shared
		const auto paintings = std::count_if(scene.m_objects.begin(), scene.m_objects.end(), [](const Resources::SceneObject& object)
		{
			const auto* repeat = object.m_behaviours.Get<Gameplay::Repeat>();
			const auto* image = object.m_behaviours.Get<Gameplay::CustomImage>();
			return repeat != nullptr && repeat->m_role == Gameplay::Repeat::Role::COPY && image != nullptr && image->m_slot.empty();
		});

		bool close = false;
		BeginMenu("Expand the room");
		ImGui::TextUnformatted("Do you want to make the room longer?");
		ImGui::Text("This adds room for %d more paintings.", static_cast<int>(paintings));
		if (showroom.GetExpansions() > 0)
			ImGui::TextDisabled("Blocks already added: %d", showroom.GetExpansions());
		ImGui::Spacing();
		if (DrawMenuButton("Expand"))
		{
			showroom.Expand();
			close = true;
		}
		if (DrawMenuButton("Not now"))
			close = true;
		EndMenu();
		return close;
	}

	static void DrawThumbnail(const Resources::Texture* texture, const char* emptyText, float size)
	{
		if (texture == nullptr)
		{
			ImGui::BeginDisabled();
			ImGui::Button(emptyText, { size, size });
			ImGui::EndDisabled();
			return;
		}

		const float biggest = static_cast<float>(std::max(texture->GetWidth(), texture->GetHeight()));
		const ImVec2 area(static_cast<float>(texture->GetWidth()) * size / biggest, static_cast<float>(texture->GetHeight()) * size / biggest);
		ImGui::Image(static_cast<ImTextureID>(texture->GetID()), area, { 0.f, 1.f }, { 1.f, 0.f }); // OpenGL starts at the bottom
	}

	// "1024 x 1024 px": the short side is a power of two, and the long one fits in what is kept at the import
	static std::string GetBestSize(float proportions)
	{
		const float ratio = std::max(proportions, 1.f / proportions);
		int shortSide = 1024;
		while (static_cast<float>(shortSide) * ratio > static_cast<float>(Resources::MAX_IMAGE_SIZE) && shortSide > 64)
			shortSide /= 2;

		const std::string small = std::to_string(shortSide);
		const std::string big = std::to_string(std::lround(static_cast<float>(shortSide) * ratio));
		return (proportions >= 1.f ? big + " x " + small : small + " x " + big) + " px";
	}

	// What image to choose for this object
	static std::string GetAdvice(const Resources::SceneObject& object, const Gameplay::CustomImage& image)
	{
		const glm::vec3 bounds = object.GetBounds().m_max - object.GetBounds().m_min;
		const float width = std::max(bounds.x, bounds.z);

		if (image.m_isPicture)
			return "Biggest: " + GetBestSize(width / bounds.y) + "\nThe frame takes the shape of the image.";
		if (image.m_proportions > 0.f)
			return "Best size: " + GetBestSize(image.m_proportions) + "\nThe others are cut to this shape.";
		if (object.m_tiling <= 0.f)
			return "Best size: " + GetBestSize(1.f) + ", seamless\nRepeated along the room.";

		char text[128];
		std::snprintf(text, sizeof(text), "Best size: %s, seamless\nOne image covers %g x %g m.", GetBestSize(1.f).c_str(), object.m_tiling, object.m_tiling);
		return text;
	}

	// "textures/wood/wall_2_planks.png" -> "planks"
	static std::string GetChoiceName(const std::string& file, const std::string& start)
	{
		std::string name = file.substr(start.size(), file.rfind('.') - start.size());
		name.erase(0, name.find_first_not_of("0123456789_"));
		std::replace(name.begin(), name.end(), '_', ' ');
		return name;
	}

	// The textures of the game, then the images of the player
	static void DrawImageList(Gameplay::Showroom& showroom, const std::string& slot, const Gameplay::CustomImage& image)
	{
		const std::string current = showroom.GetImage(slot);
		std::string shown = current;
		if (current.empty())
			shown = image.m_choices.empty() ? "Already imported..." : "Choose...";
		else if (!image.m_choices.empty() && current.compare(0, image.m_choices.size(), image.m_choices) == 0)
			shown = GetChoiceName(current, image.m_choices);
		else
			shown = current.substr(current.rfind('/') + 1); // without the folder

		if (!ImGui::BeginCombo("##images", shown.c_str(), ImGuiComboFlags_HeightLarge))
			return;

		const float iconSize = Scaled(44.f);
		for (const std::string& file : image.FindChoices())
		{
			ImGui::PushID(file.c_str());
			const ImVec2 corner = ImGui::GetCursorPos();
			if (ImGui::Selectable("##choice", file == current, 0, { 0.f, iconSize }))
				showroom.SetImage(slot, file);
			const ImVec2 next = ImGui::GetCursorPos();

			ImGui::SetCursorPos(corner);
			DrawThumbnail(showroom.GetFileTexture(file, true).get(), "?", iconSize);
			ImGui::SetCursorPos({ corner.x + iconSize + 12.f, corner.y + (iconSize - ImGui::GetTextLineHeight()) * 0.5f });
			ImGui::TextUnformatted(GetChoiceName(file, image.m_choices).c_str());
			ImGui::SetCursorPos(next);
			ImGui::PopID();
		}
		if (!image.m_choices.empty())
			ImGui::SeparatorText("Your images");

		for (const std::string& file : showroom.GetFiles())
		{
			if (ImGui::Selectable(file.c_str(), file == current))
				showroom.SetImage(slot, file);
		}
		if (showroom.GetFiles().empty())
			ImGui::TextDisabled("Nothing yet");
		ImGui::EndCombo();
	}

	// Board between the painting and its frame
	static void DrawMargin(Gameplay::Showroom& showroom, const std::string& slot)
	{
		using Kind = Gameplay::Margin::Kind;
		static constexpr const char* NAMES[] = { "Normal", "One color", "Colors of the image edges" }; // same order as Kind

		Gameplay::Margin margin = showroom.GetMargin(slot);
		ImGui::PushID("margin");
		ImGui::SetNextItemWidth(Scaled(200.f));
		int kind = static_cast<int>(margin.m_kind);
		if (ImGui::Combo("Margin", &kind, NAMES, IM_ARRAYSIZE(NAMES)))
		{
			margin.m_kind = static_cast<Kind>(kind);
			showroom.SetMargin(slot, margin);
			showroom.SaveMargins();
		}
		ImGui::SetItemTooltip("The board between the painting and its frame.");

		if (margin.m_kind == Kind::COLOR)
		{
			ImGui::SetNextItemWidth(Scaled(200.f));
			if (ImGui::ColorPicker3("##color", &margin.m_color.x, ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoInputs))
				showroom.SetMargin(slot, margin);
			if (ImGui::IsItemDeactivatedAfterEdit())
				showroom.SaveMargins();
		}
		if (ImGui::Button("Same for all the paintings"))
			showroom.SetAllMargins(margin);
		ImGui::PopID();
	}

	static void ChooseFile(Gameplay::Showroom& showroom, const std::string& slot)
	{
		const std::filesystem::path file = Core::Platform::ChooseImage();
		if (!file.empty())
			showroom.Import(slot, file);
	}

	// The painting the player looks at
	static void DrawPicture(Gameplay::Showroom& showroom, const std::string& slot, const Resources::SceneObject& object, const Gameplay::CustomImage& image)
	{
		ImGui::PushID(slot.c_str());
		const bool isEmpty = showroom.GetImage(slot).empty();
		const float left = ImGui::GetCursorPosX();
		DrawThumbnail(showroom.GetTexture(slot, false).get(), isEmpty ? "No image" : "Missing file", Scaled(PICTURE_SIZE));
		ImGui::SameLine(left + Scaled(PICTURE_SIZE + 18.f));

		ImGui::BeginGroup();
		ImGui::SetNextItemWidth(Scaled(PANEL_WIDTH - PICTURE_SIZE - 18.f));
		DrawImageList(showroom, slot, image);
		if (Core::Platform::HasFileWindow())
		{
			if (ImGui::Button("Choose a file..."))
				ChooseFile(showroom, slot);
			ImGui::SameLine();
		}
		ImGui::BeginDisabled(isEmpty);
		if (ImGui::Button("Remove"))
			showroom.RemoveImage(slot);
		ImGui::EndDisabled();
		DrawMargin(showroom, slot);
		ImGui::EndGroup();

		ImGui::PushTextWrapPos(left + Scaled(PANEL_WIDTH));
		ImGui::TextDisabled("%s\nOr drop a png, jpg, jpeg or bmp file on the window.", GetAdvice(object, image).c_str());
		ImGui::PopTextWrapPos();
		ImGui::PopID();
	}

	// One line for a texture of the room: small image, name, choices, buttons
	static void DrawPattern(Gameplay::Showroom& showroom, const std::string& slot, const Resources::SceneObject& object, const Gameplay::CustomImage& image)
	{
		ImGui::PushID(slot.c_str());
		const bool isEmpty = showroom.GetImage(slot).empty();
		const std::shared_ptr<Resources::Texture> texture = isEmpty ? object.m_texture : showroom.GetTexture(slot, true);
		const float left = ImGui::GetCursorPosX();
		DrawThumbnail(texture.get(), "?", Scaled(PATTERN_SIZE));
		ImGui::SameLine(left + Scaled(PATTERN_SIZE + 14.f));

		ImGui::BeginGroup();
		ImGui::TextUnformatted(image.m_label.c_str());

		// The list takes what the buttons leave
		const ImGuiStyle& style = ImGui::GetStyle();
		const auto getWidth = [&style](const char* text) { return ImGui::CalcTextSize(text).x + 2.f * style.FramePadding.x + style.ItemSpacing.x; };
		const bool canImport = Core::Platform::HasFileWindow();
		ImGui::SetNextItemWidth(Scaled(PANEL_WIDTH - PATTERN_SIZE - 14.f) - getWidth("Default") - (canImport ? getWidth("File...") : 0.f));
		DrawImageList(showroom, slot, image);
		if (canImport)
		{
			ImGui::SameLine();
			if (ImGui::Button("File..."))
				ChooseFile(showroom, slot);
			ImGui::SetItemTooltip("Your own image.\n%s", GetAdvice(object, image).c_str());
		}
		ImGui::SameLine();
		ImGui::BeginDisabled(isEmpty);
		if (ImGui::Button("Default"))
			showroom.ResetImage(slot);
		ImGui::EndDisabled();
		ImGui::EndGroup();
		ImGui::PopID();
	}

	static void DrawStyles(Gameplay::Showroom& showroom, const std::vector<Gameplay::RoomStyle>& styles)
	{
		// The style whose textures are all in the room
		std::string current = "Choose...";
		for (const Gameplay::RoomStyle& style : styles)
		{
			if (std::all_of(style.m_images.begin(), style.m_images.end(),
				[&](const auto& image) { return showroom.GetImage(image.first) == image.second; }))
				current = style.m_name;
		}

		ImGui::SetNextItemWidth(Scaled(200.f));
		if (ImGui::BeginCombo("Style", current.c_str()))
		{
			for (const Gameplay::RoomStyle& style : styles)
			{
				if (ImGui::Selectable(style.m_name.c_str(), style.m_name == current))
					showroom.SetImages(style.m_images);
			}
			ImGui::EndCombo();
		}
		ImGui::SetItemTooltip("Changes all the textures below. The paintings stay.");
	}

	using Part = std::pair<const Resources::SceneObject*, const Gameplay::CustomImage*>;

	// The images shared by several objects: walls, floor... The added blocks are not in the scene,
	// but have the same shape as the others.
	static std::map<std::string, Part> FindSharedParts(const Resources::Scene& scene)
	{
		std::map<std::string, Part> shared; // by slot
		for (const Resources::SceneObject& object : scene.m_objects)
		{
			const auto* image = object.m_behaviours.Get<Gameplay::CustomImage>();
			if (image != nullptr && !image->m_slot.empty())
				shared.emplace(image->m_slot, Part(&object, image));
		}
		return shared;
	}

	// One slider for each group of objects that can be moved up and down
	static void DrawHeights(Gameplay::Showroom& showroom, const Resources::Scene& scene)
	{
		std::map<std::string, std::pair<const Resources::SceneObject*, const Gameplay::AdjustableHeight*>> groups; // by slot
		for (const Resources::SceneObject& object : scene.m_objects)
		{
			if (const auto* height = object.m_behaviours.Get<Gameplay::AdjustableHeight>())
				groups.emplace(height->m_slot, std::make_pair(&object, height));
		}

		for (const auto& [slot, group] : groups)
		{
			const auto& [object, height] = group;
			const float inLevel = object->m_transform.m_position.y;

			ImGui::PushID(slot.c_str());
			float current = inLevel + showroom.GetRaise(slot);
			ImGui::SetNextItemWidth(Scaled(200.f));
			if (ImGui::SliderFloat(height->m_label.c_str(), &current, height->m_minimum, height->m_maximum, "%.2f m", ImGuiSliderFlags_AlwaysClamp))
				showroom.SetRaise(slot, current - inLevel);
			if (ImGui::IsItemDeactivatedAfterEdit())
				showroom.SaveRaises();
			ImGui::SameLine();
			if (ImGui::Button("Default"))
				showroom.ResetRaise(slot);
			ImGui::PopID();
		}
	}

	static void DrawRoom(Gameplay::Showroom& showroom, const std::vector<Gameplay::RoomStyle>& styles, const Resources::Scene& scene,
		const std::map<std::string, Part>& shared)
	{
		DrawHeights(showroom, scene);
		if (!styles.empty())
			DrawStyles(showroom, styles);
		if (!shared.empty())
			ImGui::Separator();
		for (const auto& [slot, part] : shared)
			DrawPattern(showroom, slot, *part.first, *part.second);
	}

	static void DrawStatus(const Gameplay::Showroom& showroom)
	{
		if (showroom.GetStatus().empty())
			return;

		const ImVec4 color = showroom.IsStatusError() ? ImVec4(1.f, 0.45f, 0.4f, 1.f) : ImVec4(0.6f, 0.9f, 0.6f, 1.f);
		ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + Scaled(PANEL_WIDTH));
		ImGui::TextColored(color, "%s", showroom.GetStatus().c_str());
		ImGui::PopTextWrapPos();
	}

	// On the side the first time, to see the room. Then where the player moved it.
	static void PlacePanel()
	{
		const ImVec2 display = ImGui::GetIO().DisplaySize;
		ImGui::SetNextWindowPos({ display.x - Scaled(24.f), display.y * 0.5f }, ImGuiCond_Once, { 1.f, 0.5f });
	}

	bool DrawImagesPanel(Gameplay::Showroom& showroom, const std::vector<Gameplay::RoomStyle>& styles, const Resources::Scene& scene,
		const std::string& slot, const std::string& label, std::string& dropSlot)
	{
		Part used;
		for (const Resources::SceneObject& object : scene.m_objects)
		{
			const auto* image = object.m_behaviours.Get<Gameplay::CustomImage>();
			if (image != nullptr && (image->m_slot.empty() || image->m_slot == slot) && image->m_label == label)
				used = Part(&object, image);
		}
		const std::map<std::string, Part> shared = FindSharedParts(scene);

		bool close = false;
		PlacePanel();
		BeginPanel("Images", ImGuiWindowFlags_AlwaysAutoResize);
		if (ImGui::BeginTabBar("Tabs"))
		{
			if (used.first != nullptr && ImGui::BeginTabItem((label + "###used").c_str()))
			{
				if (used.second->m_isPicture)
					DrawPicture(showroom, slot, *used.first, *used.second);
				else
					DrawPattern(showroom, slot, *used.first, *used.second);
				dropSlot = slot;
				ImGui::EndTabItem();
			}
			if (!shared.empty() && ImGui::BeginTabItem("Room"))
			{
				DrawRoom(showroom, styles, scene, shared);
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
		DrawStatus(showroom);
		if (ImGui::Button("Done", { Scaled(PANEL_WIDTH), Scaled(BUTTON_HEIGHT) }))
			close = true;
		EndPanel();
		return close;
	}

	bool HasRoomPanel(const Resources::Scene& scene)
	{
		return !FindSharedParts(scene).empty();
	}

	bool DrawRoomPanel(Gameplay::Showroom& showroom, const std::vector<Gameplay::RoomStyle>& styles, const Resources::Scene& scene,
		const std::string& help)
	{
		bool close = false;
		PlacePanel();
		BeginPanel("Room", ImGuiWindowFlags_AlwaysAutoResize);
		ImGui::TextDisabled("%s", help.c_str());
		ImGui::Separator();
		DrawRoom(showroom, styles, scene, FindSharedParts(scene));
		DrawStatus(showroom);
		if (ImGui::Button("Done", { Scaled(PANEL_WIDTH), Scaled(BUTTON_HEIGHT) }))
			close = true;
		EndPanel();
		return close;
	}
}
