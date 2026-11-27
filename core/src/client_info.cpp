#include "langlive/obsplugin/core/client_info.hpp"

#include <cstddef>

namespace langlive::obsplugin::core {

namespace {

constexpr std::size_t kMaxHeaderValueLength = 64;
constexpr int kFirstWindows11Build = 22000;

} // namespace

std::string MacOsName(int major, int minor, int patch)
{
	std::string name = "macOS " + std::to_string(major) + "." + std::to_string(minor);
	if (patch > 0)
		name += "." + std::to_string(patch);
	return name;
}

std::string WindowsName(int major, int minor, int build)
{
	const std::string version = std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(build);
	if (major == 10 && minor == 0)
		return std::string("Windows ") + (build >= kFirstWindows11Build ? "11 " : "10 ") + version;
	return "Windows " + version;
}

std::string ClientHeaderValue(const std::string &value)
{
	for (const char c : value)
		if (c < 0x20 || c > 0x7e)
			return {};
	const size_t first = value.find_first_not_of(' ');
	if (first == std::string::npos)
		return {};
	std::string trimmed = value.substr(first, value.find_last_not_of(' ') - first + 1);
	if (trimmed.size() > kMaxHeaderValueLength) {
		trimmed.resize(kMaxHeaderValueLength);
		trimmed.erase(trimmed.find_last_not_of(' ') + 1);
	}
	return trimmed;
}

std::vector<std::pair<std::string, std::string>> ClientHeaders(const ClientInfo &info)
{
	std::vector<std::pair<std::string, std::string>> headers;
	const std::pair<const char *, const std::string *> fields[] = {
		{"X-Plugin-Version", &info.pluginVersion},
		{"X-OBS-Version", &info.obsVersion},
		{"X-OS", &info.os},
		{"X-OS-Arch", &info.osArch},
	};
	for (const auto &[name, value] : fields) {
		std::string sent = ClientHeaderValue(*value);
		if (!sent.empty())
			headers.emplace_back(name, std::move(sent));
	}
	return headers;
}

} // namespace langlive::obsplugin::core
