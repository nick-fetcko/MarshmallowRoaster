#include "Roaster.hpp"

#include <chrono>
#include <thread>

#include "Utils/Base64.hpp"

#include "third_party/html_coder/html_coder.hpp"

using namespace std::chrono_literals;

Roaster::Roaster(const std::string &destination) : client(true), destination(destination) {

}

void Roaster::ConcatenateLines() {
	line.erase(line.end() - 1);

	std::string subline;
	while (std::getline(inFile, subline)) {
		if (subline.empty()) break;

		if (*subline.rbegin() != '=') {
			line += subline;
			break;
		} else {
			subline.erase(subline.end() - 1);
			line += subline;
		}
	}
}

void Roaster::ParseDate() {
	if (filePath.size())
		++orphans;

	if (!messageFilePath.empty()) {
		if (filePath.size())
			LogWarning("Found orphaned e-mail (no image, no message)! Likely the \"Thank you for signing up for Marshmallow!\" message.");

		orphanedMessages.emplace_back(localTimeString);
	}

	const auto comma = line.find_first_of(',');
	const auto plus = line.find_last_of('+');

	const auto date = line.substr(comma + 1, plus - comma - 2);

	std::tm tm;
	std::istringstream stream(date);
	stream >> std::get_time(&tm, "%d %b %Y %H:%M:%S");

	if (!stream.fail()) {
		LogInfo(line);

		const auto utc = _mkgmtime(&tm);

		Fetcko::tm localTm;

		localtime_s(&localTm, &utc);

		{
			std::stringstream localTimeStream;
			localTimeStream << std::put_time(&localTm, "%Y-%m-%d %H-%M-%S");
			localTimeString = localTimeStream.str();
		}

		if (lastLocalTm == localTm) {
			++index;
			LogWarning("Found multiple e-mails from the same time (", localTimeString, ")! Appending \"", index, "\".");
		} else index = 0;

		lastLocalTm = localTm;

		std::stringstream filePathStream;
		filePathStream << destination << "/" << localTimeString << (index == 0 ? "" : " ");
		if (index != 0)
			filePathStream << index;
		filePathStream << ".png";

		filePath = filePathStream.str();

		messageFilePath = std::filesystem::path(filePath).replace_extension(".txt");
	}
}

bool Roaster::ParseImageInLine() {
	if (auto start = line.find(target); start != std::string::npos) {
		auto end = start;
		for (; line[end] != '\"'; ++end);

		if (end != start) {
			if (std::filesystem::exists(filePath)) {
				LogInfo("Found existing file ", filePath);
				filePath.clear();
				++existing;
				return true;
			}

			std::string link = line.substr(start, end - start);
			LogInfo("link = ", link);

			switch (Download(link)) {
			case DownloadStatus::Ok:
				++downloaded;
				break;
			case DownloadStatus::Duplicate:
				++existing;
				break;
			default:
				++failed;
				break;
			}

			filePath.clear();

			return true;
		}
	}

	return false;
}

bool Roaster::ParseBase64(Parse parse) {
	if (line.find(base64Target) != std::string::npos) {
		const auto pos = inFile.tellg();

		std::string base64;
		std::string base64Line;
		bool started = false;

		// Only decode base64
		if (std::getline(inFile, base64Line) && std::getline(inFile, base64Line) && base64Line.find("Content-Transfer-Encoding: base64") != std::string::npos) {
			while (std::getline(inFile, base64Line)) {
				if (base64Line.empty()) {
					if (!started) started = true;
					else {
						started = false;
						break;
					}
				}

				if (started)
					base64 += base64Line;
			}
		}

		inFile.seekg(pos, std::ios::beg);

		// If we have valid base64
		if (base64.size())
			return parse == Parse::Image ? ParseImageInBase64(base64) : ParseMessageInBase64(base64);
	}

	return false;
}

bool Roaster::ParseImageInBase64(const std::string &base64) {
	const auto decoded = Base64::Decode(base64);
	const auto view = std::string_view(reinterpret_cast<const char *>(decoded.data()), decoded.size());
	if (auto start = view.find(target); start != std::string::npos) {
		auto end = start;
		for (; view[end] != '\"'; ++end);

		if (end != start) {
			if (std::filesystem::exists(filePath)) {
				LogInfo("Found existing file ", filePath);
				filePath.clear();
				++existing;
			} else {
				auto link = std::string{ view.substr(start, end - start) };
				LogInfo("link = ", link);

				switch (Download(link)) {
				case DownloadStatus::Ok:
					++downloaded;
					break;
				case DownloadStatus::Duplicate:
					++existing;
					break;
				default:
					++failed;
					break;
				}

				filePath.clear();
			}
		}

		return true;
	}

	return false;
}

bool Roaster::ParseMessageInBase64(const std::string &base64) {
	const auto decoded = Base64::Decode(base64);
	const auto view = std::string_view(reinterpret_cast<const char *>(decoded.data()), decoded.size());
	if (auto [start, size] = FindMessageTarget(view); start != std::string::npos) {
		if (std::filesystem::exists(messageFilePath)) {
			++messages;
			messageFilePath.clear();
			return true;
		}

		start += size;

		auto end = start;
		for (; view[end] != '\"'; ++end);

		auto message = std::string{ view.substr(start, end - start) };
		
		std::ofstream textFile(messageFilePath);

		// Decode HTML entities
		fb::HtmlCoder decoder;
		decoder.decode(message);

		textFile.write(message.data(), message.size());
		messageFilePath.clear();
		++messages;

		return true;
	}

	return false;
}

bool Roaster::ParseMessageInLine() {
	if (auto [start, size] = FindMessageTarget(line); start != std::string::npos) {
		if (std::filesystem::exists(messageFilePath)) {
			++messages;
			messageFilePath.clear();
			return true;
		}

		const auto filePos = inFile.tellg();

		auto end = start + size;
		std::string message;

		// Grab full message contents (potentially multiple lines)
		while (line[end] != '\"') {
			if (end >= line.size()) {
				end = 0;
				std::getline(inFile, line);

				// Line is split
				if (line.size() && *line.rbegin() == '=')
					ConcatenateLines();
			} else {
				message += line[end];
				++end;
			}
		}

		std::ofstream textFile(messageFilePath);

		// Decode HTML entities
		fb::HtmlCoder decoder;
		decoder.decode(message);

		// Parse UTF-8 (=XX sequences)
		const auto decoded = DecodeByteSequences(message);

		textFile.write(decoded.data(), decoded.size());
		messageFilePath.clear();
		inFile.seekg(filePos, std::ios::beg);
		++messages;

		return true;
	}

	return false;
}

std::string Roaster::DecodeByteSequences(const std::string &message) {
	std::string decoded;
	for (std::size_t i = 0; i < message.size(); ++i) {
		if (message[i] == '=' && i < message.size() - 2 && std::isxdigit(message[i + 1]) && std::isxdigit(message[i + 2])) {
			std::string hex = { message[i + 1], message[i + 2] };

			// Ignore additional newlines
			if (hex != "0D")
				decoded += std::stoi(hex, 0, 16);

			i += 2;
		} else decoded += message[i];
	}

	return decoded;
}

Roaster::DownloadStatus Roaster::Download(
	const std::string &link
) {
	const auto args = client.createRequest(link);
	bool downloaded = false;
	DownloadStatus ret = DownloadStatus::Failed;
	client.performRequest(args, [&](const ix::HttpResponsePtr &response) {
		if (response->statusCode == 200) {
			if (std::filesystem::exists(filePath)) {
				LogInfo("Found duplicate file ", filePath);

				ret = DownloadStatus::Duplicate;
			} else {
				std::ofstream outFile(filePath, std::ios::out | std::ios::binary);
				outFile.write(response->body.data(), response->body.size());
				ret = DownloadStatus::Ok;
			}

		} else LogError("Could not download image at ", link);

		downloaded = true;
	});

	while (!downloaded) std::this_thread::sleep_for(1ms);

	return ret;
}

void Roaster::Scan(const std::string &mbox) {
	LogDebug("Working...");

	inFile.open(mbox, std::ios::in);

	while (std::getline(inFile, line)) {
		// Line is split
		if (line.size() && *line.rbegin() == '=')
			ConcatenateLines();

		// Line contains a date
		if (line.size() > date.size() && line.compare(0, date.size(), date) == 0)
			ParseDate();

		// Only search for links if we've not already found a file
		if (filePath.empty())
			continue;

		// '=' signs are often encoded as "=3D"
		line = DecodeByteSequences(line);

		// Is the line HTML with an image link?
		if (!ParseImageInLine()) {
			// Is the line base64 data?
			ParseBase64();
		}

		// Save message as UTF-8 .txt file
		if (!messageFilePath.empty()) {
			// Is our message on this line?
			if (!ParseMessageInLine()) {
				// Is our message base64 data?
				ParseBase64(Parse::Message);
			}
		}
	}

	const auto total = downloaded + existing + failed;

	LogDebug("Found ", total, " links (", downloaded, " Downloaded, ", existing, " Already Existed, ", failed, " Failed, ", orphans, " Orphaned, not included in total)");
	LogDebug("Found ", messages, " companion messages (", static_cast<float>(messages) / total * 100.0f, "% of images)");

	LogDebug("Orphaned messages (", orphanedMessages.size(), ") : ");
	for (const auto &message : orphanedMessages)
		LogDebug("\t", message);

	LogDebug(static_cast<float>(downloaded + existing) / total * 100.0f, "% completed");
}