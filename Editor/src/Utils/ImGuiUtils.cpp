#include "Editor/src/Utils/ImGuiUtils.h"

#include "Atlas/src/ImGui/ImGuiLayer.h"

#include <imgui.h>
#include <imgui_internal.h>

namespace Atlas
{
	bool ImGuiUtils::Checkbox(const std::string& label, bool& value)
	{
		bool valueChanged = false;

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		valueChanged = ImGui::Checkbox("##X", &value);

		ImGui::Columns(1);
		ImGui::PopID();

		return valueChanged;
	}

	bool ImGuiUtils::DragInt(const std::string& label, int& value, int resetValue, float speed, int min, int max, int uniqueID)
	{
		bool valueChanged = false;

		ImGuiIO& io = ImGui::GetIO();
		auto boldFont = io.Fonts->Fonts[0];
		float lineHeight = GImGui->Font->LegacySize + GImGui->Style.FramePadding.y * 2.0f;
		ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - buttonSize.x + ImGui::GetStyle().FramePadding.x);
		valueChanged = ImGui::DragInt(uniqueID == -1 ? "##X" : ("##" + std::to_string(uniqueID)).c_str(), &value, speed, min, max, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::PopItemWidth();
		ImGui::Columns(1);

		ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - buttonSize.x);

		ImGui::PushFont(boldFont);
		if (ImGui::Button("R", buttonSize))
		{
			value = resetValue;
			valueChanged = true;
		}
		ImGui::PopFont();

		ImGui::PopID();

		return valueChanged;
	}

	bool ImGuiUtils::DragFloat(const std::string& label, float& value, float resetValue, float speed, float min, float max, int uniqueID)
	{
		bool valueChanged = false;

		ImGuiIO& io = ImGui::GetIO();
		auto boldFont = io.Fonts->Fonts[0];
		float lineHeight = GImGui->Font->LegacySize + GImGui->Style.FramePadding.y * 2.0f;
		ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - buttonSize.x + ImGui::GetStyle().FramePadding.x);
		valueChanged = ImGui::DragFloat(uniqueID == -1 ? "##X" : ("##" + std::to_string(uniqueID)).c_str(), &value, speed, min, max, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::PopItemWidth();
		ImGui::Columns(1);

		ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - buttonSize.x);

		ImGui::PushFont(boldFont);
		if (ImGui::Button("R", buttonSize))
		{
			value = resetValue;
			valueChanged = true;
		}
		ImGui::PopFont();

		ImGui::PopID();

		return valueChanged;
	}

	bool ImGuiUtils::DragFloat2(const std::string& label, glm::vec2& values, float resetValue, float speed, float min, float max)
	{
		bool valueChanged = false;

		ImGuiIO& io = ImGui::GetIO();
		auto boldFont = io.Fonts->Fonts[0];

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		float lineHeight = GImGui->Font->LegacySize + GImGui->Style.FramePadding.y * 2.0f;
		ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };

		ImGui::PushMultiItemsWidths(2, ImGui::GetContentRegionAvail().x - 2 * buttonSize.x + 2 * ImGui::GetStyle().FramePadding.x);
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 });

		ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Red);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().RedDark);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Red);
		ImGui::PushFont(boldFont);
		if (ImGui::Button("X", buttonSize))
		{
			values.x = resetValue;
			valueChanged = true;
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);

		ImGui::SameLine();
		if (ImGui::DragFloat("##X", &values.x, speed, min, max, "%.2f", ImGuiSliderFlags_AlwaysClamp))
		{
			valueChanged = true;
		}
		ImGui::PopItemWidth();
		ImGui::SameLine();

		ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Green);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().GreenDark);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Green);
		ImGui::PushFont(boldFont);
		if (ImGui::Button("Y", buttonSize))
		{
			values.y = resetValue;
			valueChanged = true;
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);

		ImGui::SameLine();
		if (ImGui::DragFloat("##Y", &values.y, speed, min, max, "%.2f", ImGuiSliderFlags_AlwaysClamp))
		{
			valueChanged = true;
		}
		ImGui::PopItemWidth();

		ImGui::PopStyleVar();
		ImGui::Columns(1);
		ImGui::PopID();

		return valueChanged;
	}

	bool ImGuiUtils::DragFloat3(const std::string& label, glm::vec3& values, float resetValue, float speed, float min, float max)
	{
		bool valueChanged = false;

		ImGuiIO& io = ImGui::GetIO();
		auto boldFont = io.Fonts->Fonts[0];

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		float lineHeight = GImGui->Font->LegacySize + GImGui->Style.FramePadding.y * 2.0f;
		ImVec2 buttonSize = { lineHeight + 3.0f, lineHeight };

		ImGui::PushMultiItemsWidths(3, ImGui::GetContentRegionAvail().x - 3 * buttonSize.x + 3 * ImGui::GetStyle().FramePadding.x);
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 });

		ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Red);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().RedDark);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Red);
		ImGui::PushFont(boldFont);
		if (ImGui::Button("X", buttonSize))
		{
			values.x = resetValue;
			valueChanged = true;
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);

		ImGui::SameLine();
		if (ImGui::DragFloat("##X", &values.x, speed, min, max, "%.2f", ImGuiSliderFlags_AlwaysClamp))
		{
			valueChanged = true;
		}
		ImGui::PopItemWidth();
		ImGui::SameLine();

		ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Green);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().GreenDark);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Green);
		ImGui::PushFont(boldFont);
		if (ImGui::Button("Y", buttonSize))
		{
			values.y = resetValue;
			valueChanged = true;
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);

		ImGui::SameLine();
		if (ImGui::DragFloat("##Y", &values.y, speed, min, max, "%.2f", ImGuiSliderFlags_AlwaysClamp))
		{
			valueChanged = true;
		}
		ImGui::PopItemWidth();
		ImGui::SameLine();

		ImGui::PushStyleColor(ImGuiCol_Button,        ImGuiLayer::GetColorPalette().Blue);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGuiLayer::GetColorPalette().BlueDark);
		ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImGuiLayer::GetColorPalette().Blue);
		ImGui::PushFont(boldFont);
		if (ImGui::Button("Z", buttonSize))
		{
			values.z = resetValue;
			valueChanged = true;
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);

		ImGui::SameLine();
		if (ImGui::DragFloat("##Z", &values.z, speed, min, max, "%.2f", ImGuiSliderFlags_AlwaysClamp))
		{
			valueChanged = true;
		}
		ImGui::PopItemWidth();

		ImGui::PopStyleVar();
		ImGui::Columns(1);
		ImGui::PopID();

		return valueChanged;
	}

	bool ImGuiUtils::ColorEdit3(const std::string& label, float& value)
	{
		bool valueChanged = false;

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x + ImGui::GetStyle().FramePadding.x);
		valueChanged = ImGui::ColorEdit3("##Color", &value);
		ImGui::PopItemWidth();

		ImGui::Columns(1);
		ImGui::PopID();

		return valueChanged;
	}

	bool ImGuiUtils::ColorEdit4(const std::string& label, float& value)
	{
		bool valueChanged = false;

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x + ImGui::GetStyle().FramePadding.x);
		valueChanged = ImGui::ColorEdit4("##Color", &value);
		ImGui::PopItemWidth();

		ImGui::Columns(1);
		ImGui::PopID();

		return valueChanged;
	}

	bool ImGuiUtils::BeginCombo(const std::string& label, const char& value, float maxWidth, int uniqueID)
	{
		bool valueChanged = false;

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		float width = ImGui::GetContentRegionAvail().x + ImGui::GetStyle().FramePadding.x;
		if (maxWidth >= 0)
		{
			width = std::min(width, maxWidth - labelSize - ImGui::GetStyle().FramePadding.x);
		}

		ImGui::PushItemWidth(width);
		valueChanged = ImGui::BeginCombo(uniqueID == -1 ? "##X" : ("##" + std::to_string(uniqueID)).c_str(), &value);

		if (!valueChanged)
		{
			ImGui::PopItemWidth();
			ImGui::Columns(1);
		}

		return valueChanged;
	}

	void ImGuiUtils::EndCombo()
	{
		ImGui::EndCombo();

		ImGui::PopItemWidth();
		ImGui::Columns(1);
	}

	void ImGuiUtils::BeginTextureViewer(const std::string& label, const std::shared_ptr<ImGuiImage>& texture, float desiredWidth, float desiredHeight, bool flipped)
	{
		// Texture UV
		ImVec2 uv_min;                                   // Top-left
		ImVec2 uv_max;                                   // Lower-right
		if (flipped)
		{
			uv_min = ImVec2(0.0f, 1.0f);                 // Top-left
			uv_max = ImVec2(1.0f, 0.0f);                 // Lower-right
		}
		else
		{
			uv_min = ImVec2(0.0f, 0.0f);                 // Top-left
			uv_max = ImVec2(1.0f, 1.0f);                 // Lower-right
		}

		// Colors
		ImVec4 tint_col = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);   // No tint
		ImVec4 border_col = ImGui::GetStyleColorVec4(ImGuiCol_Border);

		float labelSize = ImGui::GetContentRegionAvail().x / 3;

		ImGui::PushID(label.c_str());

		ImGui::Columns(2, 0, false);
		ImGui::SetColumnWidth(0, labelSize);

		ImGui::Text(label.c_str());
		ImGui::NextColumn();

		ImTextureID textureID    = (ImTextureID)texture->GetHandle();
		float textureWidth       = (float)      texture->GetWidth();
		float textureHeight      = (float)      texture->GetHeight();

		if (textureWidth * textureHeight == 1)
		{
			ImTextureID textureID = (ImTextureID)texture->GetHandle();
			ImGui::Image(textureID, ImVec2(desiredWidth, desiredHeight), uv_min, uv_max, tint_col, border_col);
		}
		else
		{
			float resizeFactorWidth  = textureWidth  / desiredWidth;
			float resizeFactorHeight = textureHeight / desiredHeight;

			{
				ImVec2 uiWindowPos = ImGui::GetCursorScreenPos();

				ImGui::Image(textureID, ImVec2(desiredWidth, desiredHeight), uv_min, uv_max, tint_col, border_col);
				if (ImGui::BeginItemTooltip())
				{
					float regionSize = 32.0f;
					float zoom = 4.0f;

					float regionX = ImGui::GetIO().MousePos.x - uiWindowPos.x - regionSize * 0.5f;
					if (regionX < 0.0f)
					{
						regionX = 0.0f;
					}
					else if (regionX > desiredWidth - regionSize)
					{
						regionX = desiredWidth - regionSize;
					}

					float regionY = ImGui::GetIO().MousePos.y - uiWindowPos.y - regionSize * 0.5f;
					if (regionY < 0.0f)
					{
						regionY = 0.0f;
					}
					else if (regionY > desiredHeight - regionSize)
					{
						regionY = desiredHeight - regionSize;
					}

					float flippedY = desiredHeight - regionSize - regionY;

					if (flipped)
					{
						ImGui::Text("Max: (%d, %d)", (int)((regionX + regionSize) * resizeFactorWidth), (int)((flippedY + regionSize) * resizeFactorHeight));
						ImGui::Text("Min: (%d, %d)", (int) (regionX               * resizeFactorWidth), (int) (flippedY               * resizeFactorHeight));
					}
					else
					{
						ImGui::Text("Max: (%d, %d)", (int)((regionX + regionSize) * resizeFactorWidth), (int)((flippedY + regionSize) * resizeFactorHeight));
						ImGui::Text("Min: (%d, %d)", (int) (regionX               * resizeFactorWidth), (int) (flippedY               * resizeFactorHeight));
					}

					ImVec2 uv0;
					ImVec2 uv1;
					if (flipped)
					{
						uv0 = ImVec2((regionX)              / desiredWidth, (flippedY + regionSize) / desiredHeight);
						uv1 = ImVec2((regionX + regionSize) / desiredWidth, (flippedY)              / desiredHeight);
					}
					else
					{
						uv0 = ImVec2((regionX)              / desiredWidth, (regionY)              / desiredHeight);
						uv1 = ImVec2((regionX + regionSize) / desiredWidth, (regionY + regionSize) / desiredHeight);
					}

					ImGui::Image(textureID, ImVec2(regionSize * zoom, regionSize * zoom), uv0, uv1, tint_col, border_col);
					ImGui::EndTooltip();
				}
			}
		}
	}

	bool ImGuiUtils::EndTextureViewer(const std::shared_ptr<Texture2D>& texture)
	{
		bool deleteTexture = false;

		if (texture != nullptr)
		{
			float nextY = ImGui::GetCursorPosY();
			ImGui::SameLine();
			float posX = ImGui::GetCursorPosX();
			float posY = ImGui::GetCursorPosY();
			float buttonSize = 25.0f;
			float padding = ImGui::GetStyle().FramePadding.y;

			ImGui::SetCursorPosX(posX + padding);
			if (ImGui::Button("X", ImVec2(buttonSize, buttonSize)))
			{
				deleteTexture = true;
			}

			ImGui::SetCursorPosX(posX + padding);
			ImGui::SetCursorPosY(posY + ImGui::GetTextLineHeightWithSpacing());
			ImGui::Text(texture->GetPath().filename().string().c_str());

			ImGui::SetCursorPosX(posX + padding);
			ImGui::SetCursorPosY(posY + ImGui::GetTextLineHeightWithSpacing());
			ImGui::Text("\n%dx%d", texture->GetWidth(), texture->GetHeight());

			ImGui::SetCursorPosY(nextY);
			ImGui::NewLine();
		}

		ImGui::Columns(1);

		ImGui::PopID();

		return deleteTexture;
	}
}