#pragma once

namespace Atlas
{
	class FileHelpers
	{
	public:
		static void CreateDirectoryIfNeeded(const std::filesystem::path directoryName)
		{
			if (!std::filesystem::exists(directoryName))
			{
				std::filesystem::create_directories(directoryName);
			}
		}

		static void CleanDirectory(const std::filesystem::path directory)
		{
			std::error_code errorCode;
			std::filesystem::remove_all(directory, errorCode);
		}

		static void CopyFileIfMissing(const std::string& filename, const std::filesystem::path srcDirectory, const std::filesystem::path dstDirectory)
		{
			std::filesystem::path src = srcDirectory / filename;
			std::filesystem::path dst = dstDirectory / filename;
			if (std::filesystem::exists(src) && !std::filesystem::exists(dst))
			{
				std::filesystem::copy_file(src, dst);
			}
		}

		static std::string TrimString(std::string string)
		{
			while (!string.empty() &&
				   (string.back() == '\r' || string.back() == '\n' || string.back() == ' ' || string.back() == '\t'))
			{
				string.pop_back();
			}

			size_t start = 0;
			while (start < string.size() &&
				  (string[start] == ' ' || string[start] == '\t'))
			{
				++start;
			}

			return string.substr(start);
		}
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