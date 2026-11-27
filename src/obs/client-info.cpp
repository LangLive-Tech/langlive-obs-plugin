#include "obs/client-info.hpp"

#include <obs.h>

#include <QOperatingSystemVersion>
#include <QSysInfo>

namespace langlive::obsplugin::obs {

core::ClientInfo CurrentClientInfo(const char *pluginVersion)
{
	core::ClientInfo info;
	info.pluginVersion = pluginVersion ? pluginVersion : "";
	if (const char *obsVersion = obs_get_version_string())
		info.obsVersion = obsVersion;

	// QSysInfo::productVersion() drops the macOS patch and says "10" for
	// Windows 11, so read the numbers.
	const QOperatingSystemVersion os = QOperatingSystemVersion::current();
	const int micro = os.microVersion() < 0 ? 0 : os.microVersion();
	if (os.type() == QOperatingSystemVersion::MacOS)
		info.os = core::MacOsName(os.majorVersion(), os.minorVersion(), micro);
	else if (os.type() == QOperatingSystemVersion::Windows)
		info.os = core::WindowsName(os.majorVersion(), os.minorVersion(), micro);

	// The process's, not the machine's: currentCpuArchitecture() reports the
	// machine on some systems.
	info.osArch = QSysInfo::buildCpuArchitecture().toStdString();
	return info;
}

} // namespace langlive::obsplugin::obs
