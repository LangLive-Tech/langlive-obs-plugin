#pragma once

#include <langlive/obsplugin/core/client_info.hpp>

namespace langlive::obsplugin::obs {

// This plugin, the running OBS (not the one it was built against), the
// system's version and the architecture OBS runs as. The architecture is the
// one this plugin was built for: OBS loads the slice of the universal macOS
// plugin that matches itself, so an Intel OBS under Rosetta reports x86_64.
core::ClientInfo CurrentClientInfo(const char *pluginVersion);

} // namespace langlive::obsplugin::obs
