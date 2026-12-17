#!/bin/sh
# Tests the OrcaSlicer launcher script (additional-files/OrcaSlicer.sh)
# against a stub application:
# - on a fresh home without ~/.config the launcher creates it (OrcaSlicer
#   itself only creates ~/.config/OrcaSlicer and quits when the parent is
#   missing, haikuports#14758);
# - its arguments reach the application, file names made absolute because
#   the launcher changes to the application directory.
# Usage: wrapper-test.sh [path to OrcaSlicer.sh]
set -u
here=$(cd "$(dirname "$0")" && pwd)
launcher=${1:-$here/../additional-files/OrcaSlicer.sh}
work=$(mktemp -d "${TMPDIR:-/tmp}/orcaslicer-wrapper.XXXXXX")
trap 'rm -rf "$work"' EXIT

mkdir -p "$work/app/bin/lib" "$work/home" "$work/cwd"
cp "$launcher" "$work/app/OrcaSlicer"
chmod +x "$work/app/OrcaSlicer"
# the launcher preloads this library: give it an empty but valid one
printf 'int orcaslicer_wrapper_test;\n' > "$work/empty.c"
${CC:-cc} -shared -fPIC -o "$work/app/bin/lib/libfakelocaltime.so" "$work/empty.c" \
	|| exit 1
cat > "$work/app/bin/OrcaSlicer" <<'EOF'
#!/bin/sh
{
	echo "cwd=$(pwd)"
	for a in "$@"; do echo "arg=$a"; done
} > "$STUB_LOG"
EOF
chmod +x "$work/app/bin/OrcaSlicer"
: > "$work/cwd/cube.stl"

(
	cd "$work/cwd" &&
	HOME="$work/home" XDG_CONFIG_HOME= STUB_LOG="$work/stub.log" \
	LD_PRELOAD= "$work/app/OrcaSlicer" cube.stl --datadir "/some dir"
)
# the launcher starts the application in the background
for i in 1 2 3 4 5 6 7 8 9 10; do
	[ -s "$work/stub.log" ] && break
	sleep 1
done

fail=0
check() {
	if eval "$2"; then
		echo "ok   $1"
	else
		echo "FAIL $1"
		fail=1
	fi
}
check "~/.config created" '[ -d "$work/home/.config" ]'
check "application started" '[ -s "$work/stub.log" ]'
check "relative file argument made absolute" \
	'grep -qx "arg=$work/cwd/cube.stl" "$work/stub.log"'
check "options passed unchanged" \
	'grep -qx "arg=--datadir" "$work/stub.log" && grep -qx "arg=/some dir" "$work/stub.log"'
cat "$work/stub.log" 2>/dev/null
[ $fail -eq 0 ] && echo PASS
exit $fail
