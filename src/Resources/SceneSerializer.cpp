#include "Resources/SceneSerializer.h"

#include "Core/JsonFields.h"
#include "Core/Paths.h"
#include "Resources/ObjectSerializer.h"
#include "Resources/ResourcesManager.h"
#include "Resources/Scene.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <stdexcept>
#include <type_traits>

namespace Resources::SceneSerializer
{
	using Core::Json;
	using Core::Read;
	using Core::Round;
	using Core::ToJson;

	static constexpr int VERSION = 1;

	// ---- Settings ----------------------------------------------------------

	// The only list of the settings in the file, for writing and for reading.
	// "Settings" is const when writing.
	template<class Settings, class Visitor>
	static void VisitMovement(Settings& settings, Visitor&& visit)
	{
		visit("maxSpeed", settings.m_maxSpeed);
		visit("walkFactor", settings.m_walkFactor);
		visit("sprintFactor", settings.m_sprintFactor);
		visit("crouchFactor", settings.m_crouchFactor);
		visit("groundAccel", settings.m_groundAccel);
		visit("friction", settings.m_friction);
		visit("stopSpeed", settings.m_stopSpeed);
		visit("airAccel", settings.m_airAccel);
		visit("airSpeedCap", settings.m_airSpeedCap);
		visit("gravity", settings.m_gravity);
		visit("jumpSpeed", settings.m_jumpSpeed);
		visit("stepHeight", settings.m_stepHeight);
		visit("strictBhop", settings.m_strictBhop);
		visit("autoBhop", settings.m_autoBhop);
		visit("strictSpeedLimit", settings.m_strictSpeedLimit);
		visit("landingFatigue", settings.m_landingFatigue);
		visit("fatigueDuration", settings.m_fatigueDuration);
	}

	template<class Settings, class Visitor>
	static void VisitCamera(Settings& settings, Visitor&& visit)
	{
		visit("dynamic", settings.m_enabled);
		visit("landingDip", settings.m_landingDip);
		visit("bobHeight", settings.m_bobHeight);
		visit("bobStride", settings.m_bobStride);
		visit("strafeRoll", settings.m_strafeRoll);
		visit("speedFov", settings.m_speedFov);
		visit("sprintFov", settings.m_sprintFov);
	}

	template<class Settings, class Visitor>
	static void VisitFootsteps(Settings& settings, Visitor&& visit)
	{
		visit("file", settings.m_file);
		visit("volume", settings.m_volume);
		visit("pitchVariation", settings.m_pitchVariation);
		visit("followSpeed", settings.m_followSpeed);
	}

	template<class Settings, class Visitor>
	static void VisitRetro(Settings& settings, Visitor&& visit)
	{
		visit("enabled", settings.m_enabled);
		visit("lowResolution", settings.m_lowResolution);
		visit("lines", settings.m_lines);
		visit("colorLoss", settings.m_colorLoss);
		visit("colorLevels", settings.m_colorLevels);
		visit("dithering", settings.m_dithering);
		visit("ditherStrength", settings.m_ditherStrength);
		visit("bloom", settings.m_bloom);
		visit("bloomThreshold", settings.m_bloomThreshold);
		visit("bloomIntensity", settings.m_bloomIntensity);
		visit("bloomSize", settings.m_bloomSize);
		visit("lampGlow", settings.m_lampGlow);
		visit("lens", settings.m_lens);
		visit("lensFocus", settings.m_lensFocus);
		visit("lensStrength", settings.m_lensStrength);
		visit("grading", settings.m_grading);
		visit("saturation", settings.m_saturation);
		visit("contrast", settings.m_contrast);
		visit("vignette", settings.m_vignette);
		visit("interlacing", settings.m_interlacing);
		visit("interlacingIntensity", settings.m_interlacingIntensity);
		visit("tvBlur", settings.m_tvBlur);
		visit("tvBlurIntensity", settings.m_tvBlurIntensity);
		visit("textureLoss", settings.m_textureLoss);
		visit("textureSize", settings.m_textureSize);
		visit("textureColors", settings.m_textureColors);
		visit("mipBias", settings.m_mipBias);
		visit("pixelTextures", settings.m_pixelTextures);
		visit("vertexLighting", settings.m_vertexLighting);
		visit("fog", settings.m_fog);
		visit("fogStart", settings.m_fogStart);
		visit("fogEnd", settings.m_fogEnd);
		visit("fogIntensity", settings.m_fogIntensity);
		visit("wobble", settings.m_wobble);
		visit("wobbleSize", settings.m_wobbleSize);
		visit("textureWarp", settings.m_textureWarp);
		visit("textureWarpAmount", settings.m_textureWarpAmount);
	}

	// ---- Writing -----------------------------------------------------------

	// For the "Visit" functions above
	static auto WriteTo(Json& json)
	{
		return [&json](const char* key, auto value)
		{
			if constexpr (std::is_same_v<decltype(value), float>)
				json[key] = Round(value);
			else
				json[key] = value;
		};
	}

	static Json LightToJson(const LowRenderer::Light& light)
	{
		Json json;
		json["direction"] = ToJson(light.m_direction);
		json["color"] = ToJson(light.m_color);
		json["ambient"] = Round(light.m_ambient);
		json["diffuse"] = Round(light.m_diffuse);
		json["specular"] = Round(light.m_specular);
		return json;
	}

	static Json CrosshairToJson(const CrosshairSettings& crosshair)
	{
		Json json;
		json["shape"] = CrosshairSettings::SHAPE_IDS[static_cast<size_t>(crosshair.m_shape)];
		json["size"] = Round(crosshair.m_size);
		json["thickness"] = Round(crosshair.m_thickness);
		json["gap"] = Round(crosshair.m_gap);
		json["color"] = ToJson(crosshair.m_color);
		json["opacity"] = Round(crosshair.m_opacity);
		json["outline"] = crosshair.m_outline;
		return json;
	}

	Json ControllerToJson(const GameSettings& settings)
	{
		Json json;
		json["tickRate"] = settings.m_tickRate;
		json["fov"] = Round(settings.m_fov);
		VisitMovement(settings.m_movement, WriteTo(json["movement"]));
		VisitCamera(settings.m_camera, WriteTo(json["camera"]));
		return json;
	}

	Json LookToJson(const Scene& scene)
	{
		Json json;
		json["background"] = ToJson(scene.m_backgroundColor);
		json["light"] = LightToJson(scene.m_light);
		VisitRetro(scene.m_settings.m_retro, WriteTo(json["retro"]));
		return json;
	}

	// Every value is written, even the defaults: a level keeps its feel if the defaults change later
	static Json SettingsToJson(const GameSettings& settings)
	{
		Json json;
		json["tickRate"] = settings.m_tickRate;
		json["fov"] = Round(settings.m_fov);
		json["showSpeed"] = settings.m_showSpeed;
		json["crosshair"] = CrosshairToJson(settings.m_crosshair);
		VisitFootsteps(settings.m_footsteps, WriteTo(json["footsteps"]));
		VisitMovement(settings.m_movement, WriteTo(json["movement"]));
		VisitCamera(settings.m_camera, WriteTo(json["camera"]));
		VisitRetro(settings.m_retro, WriteTo(json["retro"]));
		return json;
	}

	std::string ToText(const Scene& scene, bool withPrefabs)
	{
		Json json;
		json["version"] = VERSION;
		json["name"] = scene.m_name;

		json["spawn"]["position"] = ToJson(scene.m_spawnPosition);
		json["spawn"]["yaw"] = Round(scene.m_spawnYaw);
		json["killHeight"] = Round(scene.m_killHeight);

		json["background"] = ToJson(scene.m_backgroundColor);
		json["light"] = LightToJson(scene.m_light);

		json["settings"] = SettingsToJson(scene.m_settings);

		json["objects"] = Json::array();
		for (const SceneObject& object : scene.m_objects)
			json["objects"].push_back(object.m_prefab.m_file.empty() ? ObjectSerializer::ToJson(object) : ObjectSerializer::ToLinkedJson(object));

		if (withPrefabs)
		{
			for (const SceneObject& object : scene.m_objects)
			{
				if (!object.m_prefab.m_file.empty())
					json["prefabs"][object.m_prefab.m_file] = *object.m_prefab.m_parent;
			}
		}

		return Core::JsonToText(json);
	}

	// ---- Reading -----------------------------------------------------------

	// For the "Visit" functions above. Does nothing if the section is missing.
	template<class Settings, class VisitFunction>
	static void ReadSection(const Json& json, const char* name, Settings& settings, VisitFunction visitSettings)
	{
		const auto section = json.find(name);
		if (section != json.end())
			visitSettings(settings, [&section](const char* key, auto& value) { Read(*section, key, value); });
	}

	static void ReadMovement(const Json& json, Physics::MovementSettings& settings)
	{
		ReadSection(json, "movement", settings, [](auto& target, auto&& visit) { VisitMovement(target, visit); });
	}

	static void ReadCamera(const Json& json, LowRenderer::CameraEffectsSettings& settings)
	{
		ReadSection(json, "camera", settings, [](auto& target, auto&& visit) { VisitCamera(target, visit); });
	}

	static void ReadRetro(const Json& json, LowRenderer::RetroSettings& settings)
	{
		ReadSection(json, "retro", settings, [](auto& target, auto&& visit) { VisitRetro(target, visit); });
	}

	static void ReadLight(const Json& json, LowRenderer::Light& light)
	{
		const auto section = json.find("light");
		if (section == json.end())
			return;

		Read(*section, "direction", light.m_direction);
		Read(*section, "color", light.m_color);
		Read(*section, "ambient", light.m_ambient);
		Read(*section, "diffuse", light.m_diffuse);
		Read(*section, "specular", light.m_specular);
	}

	void ReadController(const Json& json, GameSettings& settings)
	{
		GameSettings changed = settings; // nothing changes if there is an error
		Read(json, "tickRate", changed.m_tickRate);
		Read(json, "fov", changed.m_fov);
		ReadMovement(json, changed.m_movement);
		ReadCamera(json, changed.m_camera);
		changed.Sanitize();
		settings = changed;
	}

	void ReadLook(const Json& json, Scene& scene)
	{
		glm::vec3 background = scene.m_backgroundColor;
		LowRenderer::Light light = scene.m_light;
		GameSettings settings = scene.m_settings;
		Read(json, "background", background);
		ReadLight(json, light);
		// An effect missing in an old preset did not exist: it must not stay from the previous look
		if (json.contains("retro"))
			settings.m_retro = LowRenderer::RetroSettings();
		ReadRetro(json, settings.m_retro);
		settings.Sanitize();

		scene.m_backgroundColor = background;
		scene.m_light = light;
		scene.m_settings = settings;
	}

	static void ReadCrosshair(const Json& json, CrosshairSettings& crosshair)
	{
		const auto it = json.find("crosshair");
		if (it == json.end())
			return;

		std::string shape;
		Read(*it, "shape", shape);
		for (size_t i = 0; i < std::size(CrosshairSettings::SHAPE_IDS); ++i)
		{
			if (shape == CrosshairSettings::SHAPE_IDS[i])
				crosshair.m_shape = static_cast<CrosshairSettings::Shape>(i);
		}
		Read(*it, "size", crosshair.m_size);
		Read(*it, "thickness", crosshair.m_thickness);
		Read(*it, "gap", crosshair.m_gap);
		Read(*it, "color", crosshair.m_color);
		Read(*it, "opacity", crosshair.m_opacity);
		Read(*it, "outline", crosshair.m_outline);
	}

	static void ReadSettings(const Json& json, GameSettings& settings)
	{
		Read(json, "showSpeed", settings.m_showSpeed);
		ReadCrosshair(json, settings.m_crosshair);
		if (const auto it = json.find("footsteps"); it != json.end())
			VisitFootsteps(settings.m_footsteps, [&it](const char* key, auto& value) { Read(*it, key, value); });
		ReadRetro(json, settings.m_retro);
		ReadController(json, settings);
	}

	// The current version of the prefab, or the copy saved in the level if it does not exist anymore
	static PrefabLink FindPrefab(const Json& sceneJson, const std::string& file, ResourcesManager& resources)
	{
		if (const std::shared_ptr<const Json> parent = resources.GetPrefabs().Find(file))
			return { file, parent };

		if (!Core::IsStandalone())
			std::cerr << "[Scene] The prefab \"" << file << "\" is missing, its last known version is used" << std::endl;

		const auto copies = sceneJson.find("prefabs");
		if (copies != sceneJson.end() && copies->is_object() && copies->contains(file) && copies->at(file).is_object())
			return { file, std::make_shared<const Json>(copies->at(file)) };
		throw std::runtime_error("the prefab \"" + file + "\" does not exist");
	}

	// "Column north west" -> "column_north_west"
	static std::string MakeIdFromName(const std::string& name)
	{
		std::string id;
		for (const char c : name)
		{
			const unsigned char byte = static_cast<unsigned char>(c);
			if (std::isalnum(byte))
				id += static_cast<char>(std::tolower(byte));
			else if (!id.empty() && id.back() != '_')
				id += '_';
		}
		return id.empty() ? "object" : id;
	}

	std::unique_ptr<Scene> FromText(const std::string& text, ResourcesManager& resources)
	{
		const Json json = Core::JsonFromText(text);
		if (!json.is_object())
			throw std::runtime_error("the file must start with {");

		int version = VERSION;
		Read(json, "version", version);
		if (version > VERSION)
			throw std::runtime_error("this scene was made with a newer version of the app");

		auto scene = std::make_unique<Scene>();
		Read(json, "name", scene->m_name);
		Read(json, "killHeight", scene->m_killHeight);
		Read(json, "background", scene->m_backgroundColor);

		if (const auto it = json.find("spawn"); it != json.end())
		{
			Read(*it, "position", scene->m_spawnPosition);
			Read(*it, "yaw", scene->m_spawnYaw);
		}

		ReadLight(json, scene->m_light);

		// Scenes made before the settings existed use the defaults
		if (const auto it = json.find("settings"); it != json.end())
			ReadSettings(*it, scene->m_settings);

		if (const auto it = json.find("objects"); it != json.end())
		{
			for (size_t i = 0; i < it->size(); ++i)
			{
				try
				{
					const Json& objectJson = (*it)[i];
					std::string prefab;
					if (objectJson.is_object())
						Read(objectJson, "prefab", prefab);

					if (prefab.empty())
						ObjectSerializer::Read(objectJson, *scene, resources);
					else
						ObjectSerializer::ReadLinked(objectJson, FindPrefab(json, prefab, resources), *scene, resources);
					const SceneObject& object = scene->m_objects.back();

					std::string id;
					if (objectJson.contains("id") && objectJson["id"].is_string())
						Read(objectJson, "id", id);
					if (!id.empty() && object.m_id != id)
						std::cerr << "[Scene] The id \"" << id << "\" is used twice, renamed to \"" << object.m_id << "\"" << std::endl;
				}
				catch (const std::exception& error)
				{
					throw std::runtime_error("object number " + std::to_string(i + 1) + ": " + error.what());
				}
			}
		}

		// A prefab can receive a behaviour that needs an id, such as a bookshelf, after the level was saved.
		// The same objects always receive the same ids.
		for (SceneObject& object : scene->m_objects)
		{
			const bool needsId = std::any_of(object.m_behaviours.begin(), object.m_behaviours.end(),
				[](const Gameplay::BehaviourList::Entry& entry) { return entry.m_behaviour->NeedsId(); });
			if (needsId && object.m_id.empty())
				object.m_id = scene->MakeUniqueId(MakeIdFromName(object.m_name));
		}

		return scene;
	}
}
