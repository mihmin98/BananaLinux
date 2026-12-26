#!/bin/sh
# The fork's sources, looked at without building anything: its shell scripts parse, the vendored C libraries are their
# pinned versions' files, the stand-in RetroAchievements server compiles. Run by kiwami/tests/ci.sh, or by hand:
#   kiwami/tests/sources.sh
set -e
cd "$(dirname "$0")/../.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

# the fork's shell scripts parse
for f in $(find kiwami -name '*.sh') $(find kiwami/rootfs -type f \( -path '*/init.d/*' -o -path '*/bin/*' -o -path '*/libexec/*' -o -path '*/sleep.d/*' \)) kiwami/tests/bin/*; do
    sh -n "$f"
done

# the vendored C libraries are each their pinned version's files, unchanged
for d in ui/src/kiwami/third_party/*/; do (cd "$d" && sha256sum -c --quiet SHA256SUMS) || { echo "third_party: $d differs from its SHA256SUMS" >&2; exit 1; }; done
echo "third_party: $(ls -d ui/src/kiwami/third_party/*/ | wc -l) vendored libraries checked"

# the stand-in RetroAchievements server the UI tests run against (its bytecode in $T, not beside it)
PYTHONPYCACHEPREFIX="$T" python3 -m py_compile kiwami/tests/ra-server.py
