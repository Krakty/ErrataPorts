#!/bin/bash
# Start Homeworld SDL with the game data from the user's data folder.
#
# The data folder is ~/config/non-packaged/data/homeworld (or $HW_Data). It
# needs Homeworld.big and Update.big from an installed and patched (1.05)
# Homeworld, and HW_comp.vce and HW_Music.wxd from the CD. File names may be
# in any case (HOMEWORLD.BIG, HW_Comp.Vce, ...).
#
# Environment (also used by the package test):
#   HW_Data       data folder
#   HW_AppDir     folder with homeworld_sdl and HomeworldSDL.big
#   HW_Settings   settings, saved games and screenshots folder
#   HW_NoAlert    if set, report missing files on stderr only (no alert)

appDir=${HW_AppDir:-$(/bin/finddir B_SYSTEM_APPS_DIRECTORY)/Homeworld_SDL}
dataDir=${HW_Data:-$(/bin/finddir B_USER_NONPACKAGED_DATA_DIRECTORY)/homeworld}
settingsDir=${HW_Settings:-$(/bin/finddir B_USER_SETTINGS_DIRECTORY)/homeworld}
dataDir=${dataDir%/}

# print the name of the file in $dataDir matching $1 in any case
findData()
{
	local f
	for f in "$dataDir"/*; do
		local name=${f##*/}
		if [ "${name,,}" = "${1,,}" ] && [ -f "$f" ]; then
			echo "$name"
			return 0
		fi
	done
	return 1
}

missing=
for file in Homeworld.big Update.big HW_comp.vce HW_Music.wxd; do
	findData "$file" > /dev/null || missing="$missing $file"
done

if [ -n "$missing" ]; then
	message="Homeworld data files are missing in
$dataDir:
$missing

Copy Homeworld.big and Update.big from an installed Homeworld (patch 1.05) and HW_comp.vce and HW_Music.wxd from the Homeworld CD into this folder."
	echo "$message" >&2
	if [ -z "$HW_NoAlert" ]; then
		if [ "$(alert --warning "$message" "Open data folder" "Cancel")" \
				= "Open data folder" ]; then
			mkdir -p "$dataDir"
			open "$dataDir"
		fi
	fi
	exit 1
fi

# The 64-bit game also needs the 64-bit data in HomeworldSDL.big; the game
# looks for it in the data folder.
if [ -f "$appDir/HomeworldSDL.big" ] && ! findData HomeworldSDL.big > /dev/null; then
	ln -sf "$appDir/HomeworldSDL.big" "$dataDir/HomeworldSDL.big"
fi

mkdir -p "$settingsDir"
cd "$dataDir" || exit 1
HW_Data=$dataDir exec "$appDir/homeworld_sdl" /settingspath "$settingsDir" "$@"
