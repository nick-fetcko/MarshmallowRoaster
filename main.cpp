#include "Roaster.hpp"

#include <IXNetSystem.h>

#include "Utils/Filesystem.hpp"

using namespace Fetcko;

static bool Init() {
	Filesystem::SetAppName("MarshmallowRoaster");

	return true;
}
static bool initialized = Init();

int main(int argc, char *argv[]) {
	LoggableClass logger("main");

	const auto prompt = [&logger] {
		logger.LogDebug("Usage: MarshmallowRoaster [.mbox file] [destination folder] [-v] (optional)");
	};

	if (argc < 3) {
		prompt();
	} else {
		const std::filesystem::path mbox(argv[1]);
		const std::filesystem::path destination(argv[2]);

		if (mbox.extension() != ".mbox" || !std::filesystem::exists(mbox)) {
			logger.LogDebug("Argument 1 is not a valid .mbox file!");
			prompt();
		} else if (!std::filesystem::exists(destination) || !std::filesystem::is_directory(destination)) {
			logger.LogDebug("Argument 2 is not a valid directory!");
			prompt();
		} else {
			ix::initNetSystem();

			if (argc >= 4 && std::string(argv[3]) == "-v")
				Logger::logLevel = LogLevel::Info;

			Roaster roaster(argv[2]);

			roaster.Scan(argv[1]);

			ix::uninitNetSystem();
		}
	}

	Logger::Flush();

	return 0;
}