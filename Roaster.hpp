#pragma once

#include <filesystem>

#include "Utils/Logger.hpp"
#include "Utils/Tm.hpp"

#include <IxHttpClient.h>

using namespace Fetcko;

class Roaster : public LoggableClass {
private:
	constexpr static std::string_view target = "https://media.marshmallow-qa.com/";
	constexpr static std::string_view base64Target = "----==_mimepart_";
	constexpr static std::string_view date = "Date: ";

	constexpr static std::string_view messageTargets[] = {
		"<img style=\"width: 100%;\" alt=\"",
		"<img class=\"message-image\" alt=\""
	};

public:
	Roaster(const std::string &destination);

	void Scan(const std::string &mbox);
private:
	void ConcatenateLines();
	void ParseDate();

	bool ParseImageInLine();
	bool ParseMessageInLine();

	enum class Parse {
		Image,
		Message
	};
	bool ParseBase64(Parse parse = Parse::Image);

	bool ParseImageInBase64(const std::string &base64);
	bool ParseMessageInBase64(const std::string &base64);

	// Template to work with both string and string_view
	template<typename T>
	std::pair<std::size_t, std::size_t> FindMessageTarget(const T &line) {
		for (const auto &target : messageTargets) {
			if (auto start = line.find(target); start != std::string::npos)
				return { start, target.size() };
		}

		return { std::string::npos, 0 };
	}

	std::string DecodeByteSequences(const std::string &message);

	enum class DownloadStatus {
		Ok,
		Duplicate,
		Failed
	};
	DownloadStatus Download(const std::string &link);

	std::ifstream inFile;

	ix::HttpClient client;

	std::string destination;

	std::string line;
	std::size_t existing = 0;
	std::size_t downloaded = 0;
	std::size_t failed = 0;
	std::size_t orphans = 0;

	std::size_t messages = 0;
	std::vector<std::string> orphanedMessages;

	std::string filePath;
	std::filesystem::path messageFilePath;

	std::string localTimeString;
	Fetcko::tm lastLocalTm = { 0 };
	std::size_t index = 0;
};