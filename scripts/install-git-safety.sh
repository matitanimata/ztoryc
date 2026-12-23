#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HOOKS_DIR="$REPO_ROOT/.githooks"

if [[ ! -d "$HOOKS_DIR" ]]; then
  echo "ERROR: hooks directory not found: $HOOKS_DIR"
  exit 1
fi

chmod +x "$HOOKS_DIR/pre-push"
git config --local core.hooksPath .githooks

# Driver "ours" per .gitattributes: nei merge da upstream (Tahoma2D) i file
# delle regole per gli agenti restano sempre quelli di Ztoryc.
git config --local merge.ours.driver true

# Confronto locale delle licenze: i sorgenti da confrontare (circa 900 MB) e
# l'indice stanno fuori dal repo, dove dice ztoryc.licenseCorpus.
if [[ -z "$(git config --get ztoryc.licenseCorpus || true)" ]]; then
  echo "NOTE: confronto locale delle licenze non attivo. Per attivarlo (serve numpy):"
  echo "      git config ztoryc.licenseCorpus /percorso/licence_corpus"
  echo "      tools/license_check/update.sh"
fi

echo "Installed repository git safety hooks."
echo "Active hooksPath: $(git config --local core.hooksPath)"
