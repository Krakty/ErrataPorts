#!/bin/sh
APPDIR="$(dirname -- "$(readlink -f -- "${0}")" )"

# OrcaSlicer keeps its data in $XDG_CONFIG_HOME/OrcaSlicer (~/.config by
# default) and creates only that last directory: without ~/.config it quits
# at start-up. Create the parent.
mkdir -p "${XDG_CONFIG_HOME:-$HOME/.config}"

# The application runs from its own directory; make file arguments given
# relative to the caller's directory absolute before changing to it.
for arg in "$@"; do
	case "$arg" in
		/*|-*) ;;
		*) [ -e "$arg" ] && arg="$PWD/$arg" ;;
	esac
	set -- "$@" "$arg"
	shift
done

cd "$APPDIR"
export XDG_RUNTIME_DIR=/var/shared_memory
LD_PRELOAD=$APPDIR/bin/lib/libfakelocaltime.so $APPDIR/bin/OrcaSlicer "$@" &
