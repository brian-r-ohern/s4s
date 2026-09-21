#!/usr/bin/env bash
set -euo pipefail

version="${1:?usage: ./make_source_distro.sh VERSION [GIT_REF]}"
ref="${2:-v${version}}"
root="stanag4607-software-toolkit-v${version}"
archive="${root}-source.zip"

if [[ -n "$(git status --porcelain)" ]]; then
    echo "ERROR: working tree is not clean" >&2
    exit 1
fi

git rev-parse --verify "${ref}^{commit}" >/dev/null

mkdir -p dist

git archive \
    --format=zip \
    --prefix="${root}/" \
    --output="dist/${archive}" \
    "${ref}"

(
    cd dist
    sha256sum "${archive}" > "${archive}.sha256"
)

unzip -t "dist/${archive}" >/dev/null

if unzip -Z1 "dist/${archive}" |
   grep -Eq '(^|/)([.]git|build|dist|target)/'; then
    echo "ERROR: prohibited directory found in archive" >&2
    exit 1
fi

echo "Archive: dist/${archive}"
echo "SHA-256:"
cat "dist/${archive}.sha256"
