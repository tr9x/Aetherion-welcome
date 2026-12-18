#!/usr/bin/env bash
# Builds or updates a pacman repository directory from finished packages.
#
#   tools/make-repo.sh <repo-dir> <package.pkg.tar.zst>...
#
# Set AETHERION_GPG_KEY to a key id to sign the packages and the database.
# Publish <repo-dir> on any HTTPS server; see "Własne repozytorium" in README.md.
set -euo pipefail

NAME=aetherion

if [ "$#" -lt 2 ]; then
    echo "usage: ${0##*/} <repo-dir> <package.pkg.tar.zst>..." >&2
    exit 2
fi
repo_dir=$1
shift

command -v repo-add >/dev/null || { echo "repo-add not found (package: pacman)" >&2; exit 1; }
mkdir -p -- "$repo_dir"

key=${AETHERION_GPG_KEY:-}
for package in "$@"; do
    [ -f "$package" ] || { echo "no such file: $package" >&2; exit 1; }
    case $package in
        *.pkg.tar.zst | *.pkg.tar.xz) ;;
        *) echo "not a package: $package" >&2; exit 1 ;;
    esac
    cp -f -- "$package" "$repo_dir/"
    if [ -n "$key" ]; then
        gpg --batch --yes --detach-sign --no-armor --local-user "$key" \
            --output "$repo_dir/${package##*/}.sig" -- "$repo_dir/${package##*/}"
    fi
done

args=()
[ -n "$key" ] && args+=(--sign --key "$key")
# --remove drops the older version of every package that is added again.
repo-add --remove "${args[@]}" "$repo_dir/$NAME.db.tar.zst" "$@" >/dev/null
# repo-add keeps symlinks next to the database; a plain web server needs real files.
for suffix in db files; do
    ln -sf -- "$NAME.$suffix.tar.zst" "$repo_dir/$NAME.$suffix" 2>/dev/null || true
done
echo "Repository ready: $repo_dir"
