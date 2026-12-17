#!/bin/bash
# Round trip of Haiku file attributes through "tar --xattrs" (Haiku #12203).
# Usage: attr-roundtrip.sh [path to tar]   (default: tar from PATH)
# Needs addattr, listattr and catattr, and a work folder on a file system
# with attributes (BFS). Exits 0 when every attribute of a file, a folder
# and a symlink comes back with the same name, type and data.
tar=${1:-tar}
case $tar in */*) tar=$(cd "$(dirname "$tar")" && pwd)/$(basename "$tar") ;; esac
work=$(mktemp -d "${TMPDIR:-/tmp}/tar-attr.XXXXXX") || exit 1
trap 'rm -rf "$work"' EXIT
cd "$work" || exit 1

mkdir -p src/dir
echo "file contents" > src/file
ln -s file src/link
head -c 3000 /dev/urandom > blob
addattr -t mime BEOS:TYPE text/plain src/file
addattr -t string "META:comment" "attribute with spaces = and %" src/file
addattr -t int32 Media:Rating 7 src/file
addattr -t bool flag 1 src/file
addattr -t raw -f blob raw:blob src/file
addattr -c 'MICN' icon:fake "not an icon" src/file
addattr -t string dir:attr "on a folder" src/dir
addattr -P -t string link:attr "on a symlink" src/link

# listattr -l of every entry, plus the raw data of every attribute
dump()
{
	local f a
	for f in file dir link; do
		echo "== $f"
		listattr -l "$1/$f" | sed 1d
		listattr "$1/$f" | sed -n 's/^.*"\(.*\)"$/\1/p' | sort |
		while read -r a; do
			echo "-- $a"
			catattr -P -r "$a" "$1/$f" | od -An -tx1
		done
	done
}

dump src > before.txt
grep -q '"raw:blob"' before.txt || { echo "test setup failed"; exit 1; }

"$tar" --xattrs -cf t.tar src 2> create.err
if [ -s create.err ]; then
	echo "FAIL: tar --xattrs -c printed:"; cat create.err
	exit 1
fi
mkdir out
(cd out && "$tar" --xattrs -xf ../t.tar) 2> extract.err
if [ -s extract.err ]; then
	echo "FAIL: tar --xattrs -x printed:"; cat extract.err
	exit 1
fi
dump out/src > after.txt
if ! cmp -s before.txt after.txt; then
	echo "FAIL: attributes differ after the round trip:"
	diff before.txt after.txt | head -40
	exit 1
fi
echo "PASS: $(grep -c '^-- ' before.txt) attributes on a file, a folder" \
	"and a symlink survive tar --xattrs -c / -x"
