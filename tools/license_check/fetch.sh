#!/usr/bin/env bash
# Download the sources listed in repos.txt, for license_check.py.
#   fetch.sh CORPUS_FOLDER [all]     without «all», only what is missing
# One archive per project, never extracted: nothing of theirs can run by
# mistake, and the disk does not get tens of thousands of files.
set -uo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export CORPUS="${1:?usage: fetch.sh CORPUS_FOLDER [all]}" ALL="${2:-}"
mkdir -p "$CORPUS/tar"
get() {
  local host=${1%%/*} r=${1#*/} out sha url
  out="$CORPUS/tar/${r//\//__}"
  [[ -z "$ALL" && -s "$out.tar.gz" ]] && return 0
  if [[ $host == gitlab.com ]]; then
    sha=$(curl -sSf -m 30 "https://gitlab.com/api/v4/projects/${r//\//%2F}/repository/commits?per_page=1" |
      python3 -c 'import json,sys; print(json.load(sys.stdin)[0]["id"])')
    url="https://gitlab.com/$r/-/archive/$sha/a.tar.gz"
  else
    sha=$(git ls-remote "https://github.com/$r.git" HEAD | cut -f1)
    url="https://codeload.github.com/$r/tar.gz/$sha"
  fi
  if [[ -n "$sha" ]] && curl -sSfL --retry 2 -o "$out.part" "$url"; then
    mv "$out.part" "$out.tar.gz"; echo "$sha" > "$out.sha"; echo "ok   $r"
  else
    rm -f "$out.part"; echo "FAIL $r"; return 1
  fi
}
export -f get
grep -v '^#' "$HERE/repos.txt" | awk 'NF{print $1}' | xargs -P 4 -I{} bash -c 'get {}'
