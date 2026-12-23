#!/bin/bash
# Intel Macs only: install from homebrew-core as it was on 2026-08-28.
#
# Homebrew stopped building Intel bottles in September 2026. With the current
# formulae dozens of libraries (python, openssl, llvm...) are compiled from
# source: hours of build, and it fails as soon as one download times out. On
# 2026-08-28 every formula we install, dependencies included, still had an
# Intel bottle (111 out of 111, checked on 2026-12-23), and the bottles are
# still on ghcr.io.
#
# Apple Silicon does not need this: its bottles are still being built.
set -euo pipefail

CORE_COMMIT=270745e99bcdbc7278990d8eb34a4a25c86bbcd1

if [ "$(uname -m)" != "x86_64" ]; then
  echo "Not an Intel Mac: Homebrew left as it is."
  exit 0
fi

CORE="$(brew --repository)/Library/Taps/homebrew/homebrew-core"
rm -rf "$CORE"
mkdir -p "$CORE"
git -C "$CORE" init -q
git -C "$CORE" remote add origin https://github.com/Homebrew/homebrew-core
for attempt in 1 2 3; do
  git -C "$CORE" fetch -q --depth 1 origin "$CORE_COMMIT" && break
  [ "$attempt" = 3 ] && { echo "homebrew-core not reachable"; exit 1; }
  sleep 10
done
git -C "$CORE" checkout -q FETCH_HEAD

# Without this brew ignores the tap and asks its web API for today's formulae.
export HOMEBREW_NO_INSTALL_FROM_API=1
if [ -n "${GITHUB_ENV:-}" ]; then
  echo "HOMEBREW_NO_INSTALL_FROM_API=1" >> "$GITHUB_ENV"
fi

# Stop here, and not after hours, if the pin did not take: on 2026-08-28
# tesseract was 5.5.3 and still had its Intel bottle.
brew info --json=v2 tesseract | python3 -c '
import json, sys
f = json.load(sys.stdin)["formulae"][0]
files = f["bottle"].get("stable", {}).get("files", {})
print("tesseract", f["versions"]["stable"], sorted(files))
sys.exit(0 if f["versions"]["stable"] == "5.5.3" and "sonoma" in files else 1)'
echo "homebrew-core pinned to $CORE_COMMIT"
