// CurrentClientInfo reads Qt and libobs, so it is checked here, on the CI
// runners' real macOS and Windows; libobs is stubbed (obs_stubs.cpp).

#include "obs/client-info.hpp"

#include <doctest/doctest.h>

#include <QRegularExpression>
#include <QString>
#include <QSysInfo>

using langlive::obsplugin::core::ClientHeaders;
using langlive::obsplugin::obs::CurrentClientInfo;

namespace {

bool Matches(const std::string &text, const char *pattern)
{
	return QRegularExpression(QString::fromLatin1(pattern)).match(QString::fromStdString(text)).hasMatch();
}

} // namespace

TEST_CASE("client info: this plugin, the running OBS, the system and the architecture")
{
	const auto info = CurrentClientInfo("1.0.8");
	INFO("os: ", info.os, ", arch: ", info.osArch);

	CHECK(info.pluginVersion == "1.0.8");
	CHECK(info.obsVersion == "31.1.2-test");

	// Checked against QSysInfo, which reads the system another way: the macOS
	// version it gives without the patch, the Windows product as 10 or 11.
	const std::string product = QSysInfo::productVersion().toStdString();
#if defined(Q_OS_MACOS)
	CHECK(Matches(info.os, R"(^macOS \d+\.\d+(\.\d+)?$)"));
	CHECK(info.os.rfind("macOS " + product, 0) == 0);
#elif defined(Q_OS_WIN)
	CHECK(Matches(info.os, R"(^Windows (10|11) 10\.0\.\d+$)"));
	CHECK(info.os.rfind("Windows " + product + " ", 0) == 0);
#else
	FAIL("only macOS and Windows are supported");
#endif

#if defined(Q_PROCESSOR_ARM_64)
	CHECK(info.osArch == "arm64");
#elif defined(Q_PROCESSOR_X86_64)
	CHECK(info.osArch == "x86_64");
#else
	FAIL("only arm64 and x86_64 are built");
#endif

	// All four go to the backend: none is empty or refused.
	const auto headers = ClientHeaders(info);
	REQUIRE(headers.size() == 4);
	CHECK(headers[0] == std::pair<std::string, std::string>{"X-Plugin-Version", "1.0.8"});
	CHECK(headers[1] == std::pair<std::string, std::string>{"X-OBS-Version", "31.1.2-test"});
	CHECK(headers[2] == std::pair<std::string, std::string>{"X-OS", info.os});
	CHECK(headers[3] == std::pair<std::string, std::string>{"X-OS-Arch", info.osArch});
}
