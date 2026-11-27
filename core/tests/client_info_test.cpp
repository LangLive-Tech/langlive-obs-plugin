#include "langlive/obsplugin/core/client_info.hpp"

#include <doctest/doctest.h>

using namespace langlive::obsplugin::core;

TEST_CASE("client info: macOS as Apple writes it")
{
	CHECK(MacOsName(15, 6, 1) == "macOS 15.6.1");
	CHECK(MacOsName(15, 6, 0) == "macOS 15.6");
	CHECK(MacOsName(26, 0, 0) == "macOS 26.0");
}

TEST_CASE("client info: Windows 10 or 11 by build, with the build")
{
	CHECK(WindowsName(10, 0, 26100) == "Windows 11 10.0.26100");
	CHECK(WindowsName(10, 0, 22631) == "Windows 11 10.0.22631");
	CHECK(WindowsName(10, 0, 22000) == "Windows 11 10.0.22000");
	CHECK(WindowsName(10, 0, 19045) == "Windows 10 10.0.19045");
	CHECK(WindowsName(6, 3, 9600) == "Windows 6.3.9600");
}

TEST_CASE("client info: header values are trimmed printable ASCII of at most 64 characters")
{
	CHECK(ClientHeaderValue("31.1.2") == "31.1.2");
	CHECK(ClientHeaderValue("  32.0.0-beta1 ") == "32.0.0-beta1");
	CHECK(ClientHeaderValue("") == "");
	CHECK(ClientHeaderValue("   ") == "");
	CHECK(ClientHeaderValue("31.1.2\r\nX-Injected: 1") == "");
	CHECK(ClientHeaderValue("31.1.2\t") == "");
	CHECK(ClientHeaderValue("caf\xc3\xa9 31") == ""); // UTF-8, not ASCII
	CHECK(ClientHeaderValue(std::string(80, 'a')) == std::string(64, 'a'));
	CHECK(ClientHeaderValue(std::string(63, 'a') + "  b") == std::string(63, 'a'));
}

TEST_CASE("client info: the headers in order, without empty values")
{
	using Headers = std::vector<std::pair<std::string, std::string>>;
	const Headers mac{
		{"X-Plugin-Version", "1.0.8"},
		{"X-OBS-Version", "31.1.2"},
		{"X-OS", "macOS 15.6.1"},
		{"X-OS-Arch", "arm64"},
	};
	CHECK(ClientHeaders({"1.0.8", "31.1.2", "macOS 15.6.1", "arm64"}) == mac);

	const Headers noObsVersion{
		{"X-Plugin-Version", "1.0.8"},
		{"X-OS", "Windows 11 10.0.26100"},
		{"X-OS-Arch", "x86_64"},
	};
	CHECK(ClientHeaders({"1.0.8", "", "Windows 11 10.0.26100", "x86_64"}) == noObsVersion);
	CHECK(ClientHeaders({}).empty());
}
