#pragma once

#include "app/ports.hpp"

#include <string>

namespace langlive::obsplugin::obs {

// The login's secret part as one secure-storage item (see secure-store.hpp):
// JSON {"token", "refresh_token", "issued_at"}. One item, written at once, so
// the token and the refresh token that replaces it never get out of step.
// Versions up to 1.0.11 stored the bare token.
std::string EncodeLoginSecret(const SavedSession &session);
// Fills the token, refresh token and issue time of `session` from a stored
// item; a bare token (not JSON) has no refresh token. False if no token.
bool DecodeLoginSecret(const std::string &secret, SavedSession *session);

} // namespace langlive::obsplugin::obs
