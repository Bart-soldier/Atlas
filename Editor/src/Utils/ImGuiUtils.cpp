#include "Editor/src/Utils/ImGuiUtils.h"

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