#!/usr/bin/env bash
# Download what is missing and build the index again.
#   update.sh          update.sh all  (download everything again, newer)
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$HERE/../.."
corpus="$(git config --get ztoryc.licenseCorpus)" || { echo "set it first: git config ztoryc.licenseCorpus FOLDER"; exit 1; }
"$HERE/fetch.sh" "$corpus" "${1:-}"
# Tahoma2D and OpenToonz (BSD) are where our code comes from: not a match.
known=()
for remote in upstream opentoonz; do
  if git rev-parse -q --verify "$remote/master" >/dev/null; then
    known+=(--known "$(git merge-base HEAD "$remote/master")" --known "$remote/master")
  else
    echo "NOTE: no remote «$remote»: code inherited from it may show up as a match."
  fi
done
python3 -B "$HERE/license_check.py" index --corpus "$corpus" --repo . ${known[@]+"${known[@]}"}
