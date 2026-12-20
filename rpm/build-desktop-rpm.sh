#!/bin/sh
set -e

cd "$(dirname "$0")/.."

ref=${1:-HEAD}
spec=rpm/musikilo-desktop.spec
version=$(sed -n 's/^Version:[[:space:]]*//p' "$spec")
name=musikilo-$version

sources=$(mktemp -d)
trap 'rm -rf "$sources"' EXIT

git archive --prefix="$name/" -o "$sources/$name.tar" "$ref"
git ls-tree -r "$ref" | awk '$2 == "commit" { print $3, $4 }' | while read -r commit path; do
    git -C "$path" archive --prefix="$name/$path/" -o "$sources/submodule.tar" "$commit"
    tar -Af "$sources/$name.tar" "$sources/submodule.tar"
done
rm -f "$sources/submodule.tar"
bzip2 "$sources/$name.tar"

rpmbuild -ba --define "_sourcedir $sources" "$spec"
