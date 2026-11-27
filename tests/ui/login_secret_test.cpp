#include "obs/login-secret.hpp"

#include <doctest/doctest.h>

using namespace langlive::obsplugin;
using namespace langlive::obsplugin::obs;

TEST_CASE("login secret: token, refresh token and issue time round-trip")
{
	SavedSession saved;
	saved.token = "eyJhbGciOiJIUzI1NiJ9.payload.signature";
	saved.refreshToken = "opaque-refresh";
	saved.issuedAt = 1764201600;
	saved.nickname = "not stored here";

	SavedSession read;
	REQUIRE(DecodeLoginSecret(EncodeLoginSecret(saved), &read));
	CHECK(read.token == saved.token);
	CHECK(read.refreshToken == saved.refreshToken);
	CHECK(read.issuedAt == saved.issuedAt);
	CHECK(read.nickname.empty());
}

TEST_CASE("login secret: a bare token from an older version has no refresh token")
{
	SavedSession read;
	read.refreshToken = "left over";
	REQUIRE(DecodeLoginSecret("eyJhbGciOiJIUzI1NiJ9.payload.signature", &read));
	CHECK(read.token == "eyJhbGciOiJIUzI1NiJ9.payload.signature");
	CHECK(read.refreshToken.empty());
	CHECK(read.issuedAt == 0);
}

TEST_CASE("login secret: nothing usable is no login")
{
	SavedSession read;
	CHECK_FALSE(DecodeLoginSecret("", &read));
	CHECK_FALSE(DecodeLoginSecret("{not json", &read));
	CHECK_FALSE(DecodeLoginSecret("{\"refresh_token\":\"r\"}", &read));
}
