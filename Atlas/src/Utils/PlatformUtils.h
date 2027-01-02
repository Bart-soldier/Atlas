#pragma once

namespace Atlas
{
	class FileHelpers
	{
	public:
		static void CreateDirectoryIfNeeded(const std::filesystem::path directoryName)
		{
			if (directoryName.empty())
			{
				return;
			}

			if (!std::filesystem::exists(directoryName))
			{
				std::filesystem::create_directories(directoryName);
			}
		}

		static std::filesystem::path GetExecutableDirectory();
	};

	class FileDialogs
	{
	public:
		// These return empty strings if cancelled
		static std::string OpenFile(const char* filter);
		static std::string SaveFile(const char* filter);
	};

	class Time
	{
	public:
		static float GetTime();
	};
}