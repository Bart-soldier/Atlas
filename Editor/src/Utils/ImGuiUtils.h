#pragma once

#include "Atlas/src/Core/Base.h"
#include "Atlas/src/Renderer/Texture.h"
#include "Atlas/src/ImGui/ImGuiLayer.h"

#include "Editor/src/Utils/ImGuiImage.h"

#include <string>

#include <imgui.h>
#include <imgui_internal.h>

namespace Atlas
{
	namespace Utils
	{
		template <typename T>
		constexpr ImGuiDataType GetImGuiDataType()
		{
			if      constexpr (std::is_same_v<T, float>)     return ImGuiDataType_Float;
			else if constexpr (std::is_same_v<T, double>)    return ImGuiDataType_Double;
			else if constexpr (std::is_same_v<T, int8_t>)    return ImGuiDataType_S8;
			else if constexpr (std::is_same_v<T, int16_t>)   return ImGuiDataType_S16;
			else if constexpr (std::is_same_v<T, int32_t>)   return ImGuiDataType_S32;
			else if constexpr (std::is_same_v<T, int64_t>)   return ImGuiDataType_S64;
			else if constexpr (std::is_same_v<T, uint8_t>)   return ImGuiDataType_U8;
			else if constexpr (std::is_same_v<T, uint16_t>)  return ImGuiDataType_U16;
			else if constexpr (std::is_same_v<T, uint32_t>)  return ImGuiDataType_U32;
			else if constexpr (std::is_same_v<T, uint64_t>)  return ImGuiDataType_U64;

			else if constexpr (std::is_same_v<T, glm::vec2>)  return ImGuiDataType_Float;
			else if constexpr (std::is_same_v<T, glm::vec3>)  return ImGuiDataType_Float;
			else if constexpr (std::is_same_v<T, glm::vec4>)  return ImGuiDataType_Float;
			else if constexpr (std::is_same_v<T, glm::dvec2>) return ImGuiDataType_Double;
			else if constexpr (std::is_same_v<T, glm::dvec3>) return ImGuiDataType_Double;
			else if constexpr (std::is_same_v<T, glm::dvec4>) return ImGuiDataType_Double;
			else if constexpr (std::is_same_v<T, glm::ivec2>) return ImGuiDataType_S32;
			else if constexpr (std::is_same_v<T, glm::ivec3>) return ImGuiDataType_S32;
			else if constexpr (std::is_same_v<T, glm::ivec4>) return ImGuiDataType_S32;
			else if constexpr (std::is_same_v<T, glm::uvec2>) return ImGuiDataType_U32;
			else if constexpr (std::is_same_v<T, glm::uvec3>) return ImGuiDataType_U32;
			else if constexpr (std::is_same_v<T, glm::uvec4>) return ImGuiDataType_U32;

			else static_assert(!sizeof(T), "Unsupported type for ImGuiUtils::Drag");
		}

		template <typename T>
		constexpr const char* GetDefaultFormat()
		{
			if      constexpr (std::is_floating_point_v<T>)  return "%.2f";

			else if constexpr (std::is_same_v<T, glm::vec2>)  return "%.2f";
			else if constexpr (std::is_same_v<T, glm::vec3>)  return "%.2f";
			else if constexpr (std::is_same_v<T, glm::vec4>)  return "%.2f";
			else if constexpr (std::is_same_v<T, glm::dvec2>) return "%.2f";
			else if constexpr (std::is_same_v<T, glm::dvec3>) return "%.2f";
			else if constexpr (std::is_same_v<T, glm::dvec4>) return "%.2f";
			else if constexpr (std::is_same_v<T, glm::ivec2>) return "%d";
			else if constexpr (std::is_same_v<T, glm::ivec3>) return "%d";
			else if constexpr (std::is_same_v<T, glm::ivec4>) return "%d";
			else if constexpr (std::is_same_v<T, glm::uvec2>) return "%u";
			else if constexpr (std::is_same_v<T, glm::uvec3>) return "%u";
			else if constexpr (std::is_same_v<T, glm::uvec4>) return "%u";

			else if constexpr (std::is_same_v<T, uint64_t>)  return "%llu";
			else if constexpr (std::is_same_v<T, int64_t>)   return "%lld";
			else if constexpr (std::is_unsigned_v<T>)        return "%u";

			else                                             return "%d";
		}
	}

	class ImGuiUtils
	{
	public:
		static bool Checkbox  (const std::string& label, bool&      value);
		static bool ColorEdit3(const std::string& label, float&     value);
		static bool ColorEdit4(const std::string& label, float&     value);

		static bool BeginCombo(const std::string& label, const char& value, float maxWidth = -1, int uniqueID = -1);
		static void EndCombo();

		static void BeginTextureViewer(const std::string& label, const std::shared_ptr<ImGuiImage>& texture, float desiredWidth, float desiredHeight, bool flipped);
		static bool EndTextureViewer(const std::shared_ptr<Texture2D>& texture);

		template <typename T>
        static bool DragScalar(
            const std::string& label,
                  T&           value,
                  T            resetValue = T{},
                  float        speed      = 1.0f,
                  T            min        = std::numeric_limits<T>::lowest(),
                  T            max        = std::numeric_limits<T>::max(),
                  int          uniqueID   = -1,
            const char*        format     = nullptr)
        {
            static_assert(std::is_arithmetic_v<T>, "ImGuiUtils::DragScalar requires an arithmetic type.");

            bool valueChanged = false;

            ImGuiIO& io       = ImGui::GetIO();
            ImFont*  boldFont = io.Fonts->Fonts.empty() ? nullptr : io.Fonts->Fonts[0];

            const float  lineHeight = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2.0f;
            const ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };
            const float  labelSize  = ImGui::GetContentRegionAvail().x / 3.0f;

            ImGui::PushID(label.c_str());
            if (uniqueID != -1)
            {
                ImGui::PushID(uniqueID);
            }

            ImGui::Columns(2, nullptr, false);
            ImGui::SetColumnWidth(0, labelSize);

            ImGui::Text(label.c_str());
            ImGui::NextColumn();

            const char*         effectiveFormat = format ? format : Utils::GetDefaultFormat<T>();
            const ImGuiDataType dataType        = Utils::GetImGuiDataType<T>();

            ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - buttonSize.x + ImGui::GetStyle().FramePadding.x);
            
            valueChanged |= ImGui::DragScalar(
                "##Value",
                dataType,
                &value,
                speed,
                &min,
                &max,
                effectiveFormat,
                ImGuiSliderFlags_AlwaysClamp);

            ImGui::PopItemWidth();

            ImGui::Columns(1);

            ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - buttonSize.x);

            if (boldFont)
            {
                ImGui::PushFont(boldFont);
            }

            if (ImGui::Button("R", buttonSize))
            {
                value = resetValue;
                valueChanged = true;
            }

            if (boldFont)
            {
                ImGui::PopFont();
            }

            if (uniqueID != -1)
            {
                ImGui::PopID();
            }
            ImGui::PopID();

            return valueChanged;
        }

		template <typename T>
        static bool DragScalar2(
            const std::string& label,
                  T&           values,
                  T            resetValue = T{},
                  float        speed      = 1.0f,
            const T*           min        = nullptr,
            const T*           max        = nullptr,
                  int          uniqueID   = -1,
            const char*        format     = nullptr)
		{
			bool valueChanged = false;

			ImGuiIO& io      = ImGui::GetIO();
			ImFont* boldFont = io.Fonts->Fonts.empty() ? nullptr : io.Fonts->Fonts[0];

			const float  lineHeight = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2.0f;
			const ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };
			const float  labelSize  = ImGui::GetContentRegionAvail().x / 3.0f;

            ImGui::PushID(label.c_str());
            if (uniqueID != -1)
            {
                ImGui::PushID(uniqueID);
            }

			ImGui::Columns(2, nullptr, false);
			ImGui::SetColumnWidth(0, labelSize);

			ImGui::Text(label.c_str());
			ImGui::NextColumn();

			ImGui::PushMultiItemsWidths(2, ImGui::GetContentRegionAvail().x - 2 * buttonSize.x + 2 * ImGui::GetStyle().FramePadding.x);
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 });

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Red);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().RedDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Red);
			
			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("X", buttonSize))
			{
				values.x = resetValue.x;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			const char*         effectiveFormat = format ? format : Utils::GetDefaultFormat<T>();
			const ImGuiDataType dataType        = Utils::GetImGuiDataType<T>();

			using Scalar = decltype(values.x);
			static const Scalar minLimit = std::numeric_limits<Scalar>::lowest();
			static const Scalar maxLimit = std::numeric_limits<Scalar>::max();

			valueChanged |= ImGui::DragScalar(
				"##X",
				dataType,
				&values.x,
				speed,
				min != nullptr ? static_cast<const void*>(&min->x) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->x) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();
			ImGui::SameLine();

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Green);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().GreenDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Green);
			
			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("Y", buttonSize))
			{
				values.y = resetValue.y;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			valueChanged |= ImGui::DragScalar(
				"##Y",
				dataType,
				&values.y,
				speed,
				min != nullptr ? static_cast<const void*>(&min->y) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->y) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();

			ImGui::PopStyleVar();
			ImGui::Columns(1);

			if (uniqueID != -1)
			{
				ImGui::PopID();
			}
			ImGui::PopID();

			return valueChanged;
		}

		template <typename T>
        static bool DragScalar3(
            const std::string& label,
                  T&           values,
                  T            resetValue = T{},
                  float        speed      = 1.0f,
            const T*           min        = nullptr,
            const T*           max        = nullptr,
                  int          uniqueID   = -1,
            const char*        format     = nullptr)
		{
			bool valueChanged = false;

			ImGuiIO& io      = ImGui::GetIO();
			ImFont* boldFont = io.Fonts->Fonts.empty() ? nullptr : io.Fonts->Fonts[0];

			const float  lineHeight = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2.0f;
			const ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };
			const float  labelSize  = ImGui::GetContentRegionAvail().x / 3.0f;

			ImGui::PushID(label.c_str());
			if (uniqueID != -1)
			{
				ImGui::PushID(uniqueID);
			}

			ImGui::Columns(2, nullptr, false);
			ImGui::SetColumnWidth(0, labelSize);

			ImGui::Text(label.c_str());
			ImGui::NextColumn();

			ImGui::PushMultiItemsWidths(3, ImGui::GetContentRegionAvail().x - 3 * buttonSize.x + 3 * ImGui::GetStyle().FramePadding.x);
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 });

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Red);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().RedDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Red);
			
			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("X", buttonSize))
			{
				values.x = resetValue.x;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			const char*         effectiveFormat = format ? format : Utils::GetDefaultFormat<T>();
			const ImGuiDataType dataType        = Utils::GetImGuiDataType<T>();

			using Scalar = decltype(values.x);
			static const Scalar minLimit = std::numeric_limits<Scalar>::lowest();
			static const Scalar maxLimit = std::numeric_limits<Scalar>::max();

			valueChanged |= ImGui::DragScalar(
				"##X",
				dataType,
				&values.x,
				speed,
				min != nullptr ? static_cast<const void*>(&min->x) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->x) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();
			ImGui::SameLine();

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Green);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().GreenDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Green);

			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("Y", buttonSize))
			{
				values.y = resetValue.y;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			valueChanged |= ImGui::DragScalar(
				"##Y",
				dataType,
				&values.y,
				speed,
				min != nullptr ? static_cast<const void*>(&min->y) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->y) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();
			ImGui::SameLine();

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Blue);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().BlueDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Blue);

			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("Z", buttonSize))
			{
				values.z = resetValue.z;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			valueChanged |= ImGui::DragScalar(
				"##Z",
				dataType,
				&values.z,
				speed,
				min != nullptr ? static_cast<const void*>(&min->z) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->z) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();

			ImGui::PopStyleVar();
			ImGui::Columns(1);

			if (uniqueID != -1)
			{
				ImGui::PopID();
			}
			ImGui::PopID();

			return valueChanged;
		}

		template <typename T>
        static bool DragScalar4(
            const std::string& label,
                  T&           values,
                  T            resetValue = T{},
                  float        speed      = 1.0f,
            const T*           min        = nullptr,
            const T*           max        = nullptr,
                  int          uniqueID   = -1,
            const char*        format     = nullptr)
		{
			bool valueChanged = false;

			ImGuiIO& io      = ImGui::GetIO();
			ImFont* boldFont = io.Fonts->Fonts.empty() ? nullptr : io.Fonts->Fonts[0];

			const float  lineHeight = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2.0f;
			const ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };
			const float  labelSize  = ImGui::GetContentRegionAvail().x / 3.0f;

			ImGui::PushID(label.c_str());
			if (uniqueID != -1)
			{
				ImGui::PushID(uniqueID);
			}

			ImGui::Columns(2, nullptr, false);
			ImGui::SetColumnWidth(0, labelSize);

			ImGui::Text(label.c_str());
			ImGui::NextColumn();

			ImGui::PushMultiItemsWidths(4, ImGui::GetContentRegionAvail().x - 4 * buttonSize.x + 4 * ImGui::GetStyle().FramePadding.x);
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 });

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Red);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().RedDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Red);
			
			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("X", buttonSize))
			{
				values.x = resetValue.x;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			const char*         effectiveFormat = format ? format : Utils::GetDefaultFormat<T>();
			const ImGuiDataType dataType        = Utils::GetImGuiDataType<T>();

			using Scalar = decltype(values.x);
			static const Scalar minLimit = std::numeric_limits<Scalar>::lowest();
			static const Scalar maxLimit = std::numeric_limits<Scalar>::max();

			valueChanged |= ImGui::DragScalar(
				"##X",
				dataType,
				&values.x,
				speed,
				min != nullptr ? static_cast<const void*>(&min->x) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->x) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();
			ImGui::SameLine();

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Green);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().GreenDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Green);

			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("Y", buttonSize))
			{
				values.y = resetValue.y;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			valueChanged |= ImGui::DragScalar(
				"##Y",
				dataType,
				&values.y,
				speed,
				min != nullptr ? static_cast<const void*>(&min->y) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->y) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();
			ImGui::SameLine();

			ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Blue);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().BlueDark);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Blue);

			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("Z", buttonSize))
			{
				values.z = resetValue.z;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::PopStyleColor(3);

			ImGui::SameLine();

			valueChanged |= ImGui::DragScalar(
				"##Z",
				dataType,
				&values.z,
				speed,
				min != nullptr ? static_cast<const void*>(&min->z) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->z) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();
			ImGui::SameLine();

			if (boldFont)
			{
				ImGui::PushFont(boldFont);
			}

			if (ImGui::Button("W", buttonSize))
			{
				values.w = resetValue.w;
				valueChanged = true;
			}

			if (boldFont)
			{
				ImGui::PopFont();
			}

			ImGui::SameLine();

			valueChanged |= ImGui::DragScalar(
				"##W",
				dataType,
				&values.w,
				speed,
				min != nullptr ? static_cast<const void*>(&min->w) : &minLimit,
				max != nullptr ? static_cast<const void*>(&max->w) : &maxLimit,
				effectiveFormat,
				ImGuiSliderFlags_AlwaysClamp);

			ImGui::PopItemWidth();

			ImGui::PopStyleVar();
			ImGui::Columns(1);

			if (uniqueID != -1)
			{
				ImGui::PopID();
			}
			ImGui::PopID();

			return valueChanged;
		}
	};
}