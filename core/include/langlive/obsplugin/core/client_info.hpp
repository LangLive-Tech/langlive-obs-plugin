#pragma once

#include <string>
#include <utility>
#include <vector>

namespace langlive::obsplugin::core {

// Where the plugin runs, sent to the backend with every API request so it can
// record, per live, which plugin, OBS and system went live (spec 7).
struct ClientInfo {
	std::string pluginVersion; // "1.0.8"
	std::string obsVersion;    // the running OBS, "31.1.2" (may carry a suffix, "32.0.0-beta1")
	std::string os;            // MacOsName / WindowsName
	std::string osArch;        // the architecture OBS runs as: "arm64", "x86_64"
};

// "macOS 15.6.1"; the patch is left out when 0, as Apple writes it ("macOS 26.0").
std::string MacOsName(int major, int minor, int patch);

// "Windows 11 10.0.26100": the product name, then the version with the build,
// which tells 24H2 from 23H2. Windows 11 still reports 10.0; build 22000 and
// later is Windows 11.
std::string WindowsName(int major, int minor, int build);

// A header value as sent: surrounding spaces trimmed, at most 64 characters.
// Empty when there is nothing to send or the value is not printable ASCII
// (it could not be a valid header, or could split the header line).
std::string ClientHeaderValue(const std::string &value);

// The headers for `info`, in a fixed order; a value that is empty after
// ClientHeaderValue is left out, so the backend gets no header rather than a
// placeholder:
//   X-Plugin-Version, X-OBS-Version, X-OS, X-OS-Arch
std::vector<std::pair<std::string, std::string>> ClientHeaders(const ClientInfo &info);

} // namespace langlive::obsplugin::core
