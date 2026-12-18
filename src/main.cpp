#include "chrono.hpp"

#include <sdk.hpp>
#include <Server/Components/Pawn/pawn.hpp>

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <string>

using namespace chrono;

namespace {

/**
 * Where the log goes: the core of open.mp for the component, `logprintf` for the plugin.
 */
struct Server {
	ICore* core = nullptr;
	void (*logprintf)(const char* format, ...) = nullptr;
};

Server& server() {
	static Server instance;
	return instance;
}

}

void chrono::log(Log level, const char* format, ...) {
	Server& s = server();
	char text[1024];
	va_list arguments;
	va_start(arguments, format);
	std::vsnprintf(text, sizeof text, format, arguments);
	va_end(arguments);

	if (s.core != nullptr) {
		if (level == Log::Error) {
			s.core->logLn(LogLevel::Error, "%s", text);
		} else if (level == Log::Warning) {
			s.core->logLn(LogLevel::Warning, "%s", text);
		} else {
			s.core->printLn("%s", text);
		}
	} else if (s.logprintf != nullptr) {
		s.logprintf("%s", text);
	}
}

class ChronoComponent final : public IComponent, public PawnEventHandler {
public:
	PROVIDE_UID(0x6368726f6e6f0001);

	StringView componentName() const override {
		return "Chrono";
	}

	SemanticVersion componentVersion() const override {
		return SemanticVersion(COMPONENT_VERSION_MAJOR, COMPONENT_VERSION_MINOR, COMPONENT_VERSION_PATCH, 0);
	}

	void provideConfiguration(ILogger& logger, IEarlyConfig& config, bool defaults) override {
		if (defaults || config.getType("chrono.time_zone") == ConfigOptionType_None) {
			config.setString("chrono.time_zone", "");
		}
	}

	void onLoad(ICore* core) override {
		server().core = core;
	}

	void onInit(IComponentList* components) override {
		ICore* core = server().core;
		pawn_ = components->queryComponent<IPawnComponent>();

		if (pawn_ != nullptr) {
			amx::use(pawn_->getAmxFunctions().data());
			pawn_->getEventDispatcher().addEventHandler(this);
		}

		StringView zone = core->getConfig().getString("chrono.time_zone");
		load(std::string_view(zone.data(), zone.size()));
	}

	void onAmxLoad(IPawnScript& script) override {
		registerNatives(script.GetAMX());
	}

	void onAmxUnload(IPawnScript& script) override {
	}

	void onFree(IComponent* component) override {
		if (component == pawn_ && pawn_ != nullptr) {
			pawn_->getEventDispatcher().removeEventHandler(this);
			pawn_ = nullptr;
			amx::use(nullptr);
		}
	}

	void reset() override {
	}

	void free() override {
		if (pawn_ != nullptr) {
			pawn_->getEventDispatcher().removeEventHandler(this);
		}

		server().core = nullptr;
		delete this;
	}

private:
	IPawnComponent* pawn_ = nullptr;
};

COMPONENT_ENTRY_POINT() {
	return new ChronoComponent();
}

#if defined _WIN32
	#define PLUGIN_CALL __stdcall
	#define PLUGIN_EXPORT extern "C"
#else
	#define PLUGIN_CALL
	#define PLUGIN_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace {

constexpr unsigned PluginVersion = 0x0200;
constexpr unsigned PluginNatives = 0x10000;
constexpr int PluginLog = 0x00;
constexpr int PluginAmxExports = 0x10;

const char* const ConfigFile = "scriptfiles/chrono/config.cfg";

std::string trimmed(const std::string& text) {
	size_t first = text.find_first_not_of(" \t\r\n");
	size_t last = text.find_last_not_of(" \t\r\n");
	return first == std::string::npos ? std::string() : text.substr(first, last - first + 1);
}

/**
 * The time zone `scriptfiles/chrono/config.cfg` names, one setting to a line as `time_zone
 * America/Sao_Paulo`, or an empty name for the zone of the machine. A line that starts with `#` is a
 * comment.
 */
std::string configuredZone() {
	std::ifstream file(ConfigFile);
	std::string line;
	std::string zone;

	while (std::getline(file, line)) {
		line = trimmed(line);
		size_t space = line.find_first_of(" \t");

		if (space == std::string::npos || line[0] == '#') {
			continue;
		}

		std::string key = line.substr(0, space);

		if (key == "time_zone") {
			zone = trimmed(line.substr(space));
		} else {
			log(Log::Warning, "[Chrono] %s: there is no setting %s.", ConfigFile, key.c_str());
		}
	}

	return zone;
}

}

PLUGIN_EXPORT unsigned int PLUGIN_CALL Supports() {
	return PluginVersion | PluginNatives;
}

PLUGIN_EXPORT bool PLUGIN_CALL Load(void** data) {
	amx::use(static_cast<void* const*>(data[PluginAmxExports]));
	server().logprintf = reinterpret_cast<void (*)(const char*, ...)>(data[PluginLog]);
	load(configuredZone());

	return true;
}

PLUGIN_EXPORT void PLUGIN_CALL Unload() {
	server().logprintf = nullptr;
}

PLUGIN_EXPORT int PLUGIN_CALL AmxLoad(AMX* amx) {
	registerNatives(amx);

	return AMX_ERR_NONE;
}

PLUGIN_EXPORT int PLUGIN_CALL AmxUnload(AMX* amx) {
	return AMX_ERR_NONE;
}
