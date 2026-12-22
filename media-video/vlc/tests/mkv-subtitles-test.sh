#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Reproducer for haikuports#11359: VLC cannot show the subtitles of .mkv files
# ("VLC could not identify the audio or video codec").
#
# Without libebml/libmatroska VLC has no native Matroska demuxer, so .mkv files
# fall back to the avformat demuxer, whose SubRip subtitle tracks VLC 3.0 cannot
# map to a decoder. With the mkv demuxer the S_TEXT/UTF8 track is decoded.
#
# Usage: mkv-subtitles-test.sh [file.mkv]
#   Without an argument a 2 s sample with one SubRip track is made with ffmpeg.
#   The Matroska test suite's test5.mkv is a good real-world input.
# Exit 0 = PASS, 1 = FAIL.

set -u
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

file=${1:-}
if [ -z "$file" ]; then
	command -v ffmpeg >/dev/null || { echo "need ffmpeg or a .mkv argument"; exit 2; }
	printf '1\n00:00:00,000 --> 00:00:01,900\nHello subtitles\n' > "$work/s.srt"
	ffmpeg -loglevel error -f lavfi -i testsrc=duration=2:size=160x120:rate=10 \
		-i "$work/s.srt" -c:v mpeg4 -c:s srt "$work/sample.mkv" || exit 2
	file=$work/sample.mkv
fi

vlc -I dummy -vv --sub-track=0 --run-time=3 --vout=dummy --aout=dummy \
	"$file" vlc://quit > "$work/vlc.log" 2>&1

fail=0
if grep -q 'could not identify codec' "$work/vlc.log"; then
	echo "FAIL: a track has no decoder:"
	grep -E 'could not identify|subtitle codec' "$work/vlc.log" | head -5
	fail=1
fi
if ! grep -q 'using demux module "mkv"' "$work/vlc.log"; then
	echo "FAIL: the Matroska demuxer was not used:"
	grep -E 'using demux module' "$work/vlc.log" | head -3
	fail=1
fi
if ! grep -qE 'using (spu )?decoder module "subsdec"' "$work/vlc.log"; then
	echo "FAIL: no subtitle decoder (subsdec) was started"
	fail=1
fi
[ $fail = 0 ] && echo "PASS: mkv demuxer and subtitle decoder in use"
exit $fail
