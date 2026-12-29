#include "Gameplay/Behaviours/FitPicture.h"

#include "Gameplay/Behaviours/CustomImage.h"
#include "Gameplay/GameSession.h"
#include "Gameplay/Margin.h"
#include "Gameplay/Showroom.h"

#include <memory>
#include <string>

namespace Gameplay
{
	struct FitPictureState
	{
		bool m_searched = false;
		unsigned int m_picture = 0; // handle, 0: none
		glm::vec3 m_pictureSize{ 0.f };
		std::string m_slot;                  // of the picture
		glm::vec3 m_reduction{ 0.f };        // of the current model

		// What the current margin was made from
		std::string m_margin = "normal";
		const Resources::Texture* m_image = nullptr;
		glm::vec2 m_inside{ 1.f };
	};

	void FitPicture::Describe(FieldVisitor& fields)
	{
		fields.Add({ "distance", "Distance", "The picture is searched around the object, in meters.", 0.f, 10.f }, m_distance);
		fields.Add({ "isMargin", "Margin", "Board around the picture: the player can choose its color, or the colors of the image." }, m_isMargin);
	}

	static void SetReduction(const Resources::SceneObject& object, Resources::ObjectState& result, const glm::vec3& reduction)
	{
		if (object.m_model->CanBeSmaller())
			result.m_model = glm::length(reduction) < 0.001f ? nullptr : object.m_model->MakeSmaller(reduction);
		else
			result.m_scale = glm::vec3(1.f) - 2.f * reduction / glm::max(object.m_model->GetSize(), glm::vec3(0.001f));
	}

	static void UpdateMargin(GameSession& game, const Resources::SceneObject& object, FitPictureState& state, Resources::ObjectState& result)
	{
		const Resources::ObjectState& picture = game.GetObjectState(state.m_picture);
		const std::string margin = game.GetShowroom()->GetMargin(state.m_slot).ToText();
		const Resources::Texture* image = picture.m_texture.get();

		// Part of the board covered by the picture. They are flat along x or z.
		const glm::vec3 covered = state.m_pictureSize * picture.m_scale / glm::max(object.m_transform.m_scale * result.m_scale, glm::vec3(0.001f));
		const glm::vec2 inside(state.m_pictureSize.x < state.m_pictureSize.z ? covered.z : covered.x, covered.y);

		if (margin == state.m_margin && image == state.m_image && glm::length(inside - state.m_inside) < 0.001f)
			return;
		state.m_margin = margin;
		state.m_image = image;
		state.m_inside = inside;
		result.m_texture = CreateMargin(Margin::FromText(margin), image, inside);
		result.m_fullBright = result.m_texture != nullptr; // like the painting
	}

	void FitPicture::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		FitPictureState& state = game.GetState<FitPictureState>(object);
		if (!state.m_searched)
		{
			state.m_searched = true;
			const auto isPicture = [](const Resources::SceneObject& other)
			{
				const CustomImage* image = other.m_behaviours.Get<CustomImage>();
				return image != nullptr && image->m_isPicture;
			};
			if (const Resources::SceneObject* picture = game.FindClosest(object.m_transform.m_position, m_distance, isPicture))
			{
				state.m_picture = picture->m_handle;
				state.m_pictureSize = picture->m_transform.m_scale;
				state.m_slot = picture->m_behaviours.Get<CustomImage>()->GetSlot(*picture);
			}
		}
		if (state.m_picture == 0)
			return;

		// The space that the picture leaves on each side
		const glm::vec3 space = state.m_pictureSize * (glm::vec3(1.f) - game.GetObjectState(state.m_picture).m_scale) * 0.5f;
		const glm::vec3 reduction = space / glm::max(glm::abs(object.m_transform.m_scale), glm::vec3(0.001f));

		Resources::ObjectState& result = game.GetObjectState(object);
		if (glm::length(reduction - state.m_reduction) >= 0.001f) // only when the image changes
		{
			state.m_reduction = reduction;
			SetReduction(object, result, reduction);
		}
		if (m_isMargin && game.GetShowroom() != nullptr)
			UpdateMargin(game, object, state, result);
	}
}
