#!/usr/bin/env bash
# Sets the release notes of a version's GitHub Release, which sync:github made
# with only the installers' checksums. The notes are reviewed by hand each
# time, so nothing writes them automatically: the manual github:release-notes
# job on main runs this, played with SYNC_TAG=vX.Y.Z and RELEASE_NOTES (the
# Markdown to show). The installers' checksum table is kept under the notes;
# running it again replaces the notes.
#
# Environment: GITHUB_REPOSITORY (owner/name), GITHUB_PUSH_TOKEN, SYNC_TAG,
# RELEASE_NOTES.

set -euo pipefail

fail() {
	echo "error: $*" >&2
	exit 1
}

: "${GITHUB_REPOSITORY:?GITHUB_REPOSITORY (owner/name) is not set}"
: "${GITHUB_PUSH_TOKEN:?GITHUB_PUSH_TOKEN is not set}"
[[ "$GITHUB_REPOSITORY" =~ ^[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+$ ]] || fail "GITHUB_REPOSITORY must be owner/name"
TAG="${SYNC_TAG:-}"
[[ "$TAG" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail "play this job with SYNC_TAG=vX.Y.Z (got '${TAG}')"
notes="$(printf '%s' "${RELEASE_NOTES:-}" | tr -d '\r')"
[ -n "$(tr -d '[:space:]' <<<"$notes")" ] || fail "play this job with RELEASE_NOTES set to the release notes (Markdown)"

GH_API="https://api.github.com/repos/$GITHUB_REPOSITORY"
TMP="$(mktemp)"
trap 'rm -f "$TMP"' EXIT

gh() {
	printf 'header = "Authorization: Bearer %s"\n' "$GITHUB_PUSH_TOKEN" |
		curl -K - -sS -o "$TMP" -w '%{http_code}' -H 'Accept: application/vnd.github+json' \
			-H 'X-GitHub-Api-Version: 2022-11-28' "$@"
}

status="$(gh "$GH_API/releases/tags/$TAG")"
[ "$status" = 200 ] || fail "GitHub: reading release $TAG returned HTTP $status (sync:github makes it): $(cat "$TMP")"
release_id="$(jq -r .id "$TMP")"
url="$(jq -r .html_url "$TMP")"

# What sync:github wrote, from the line naming the tag down: the checksums.
installers="$(jq -r .body "$TMP" | tr -d '\r' | sed -n '/^The installers are built from the source at tag /,$p')"
[ -n "$installers" ] || fail "GitHub: release $TAG has no installer checksums in its notes; it was not made by sync:github"

body="$(printf '%s\n\n%s\n' "$notes" "$installers")"
status="$(gh -X PATCH -d "$(jq -n --arg body "$body" '{body: $body}')" "$GH_API/releases/$release_id")"
[ "$status" = 200 ] || fail "GitHub: updating release $TAG returned HTTP $status: $(cat "$TMP")"
echo "GitHub: release notes of $TAG set: $url"
echo "----"
echo "$body"
