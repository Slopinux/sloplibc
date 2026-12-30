#!/bin/sh
# Runs compare-host with sloplibc and with the C library of this computer and shows the lines
# that differ (sloplibc-002). It is not part of `make check`: the result depends on the other
# library, and docs/sloplibc/TESTING.md lists the differences that are right.
#
# usage (absolute paths): compare-host.sh OURS THEIRS OUTPUT COUNT SEED TOPIC...
set -eu

ours=$1 theirs=$2 out=$3 count=$4 seed=$5
shift 5
mkdir -p "$out"
cd "$out"
status=0
for topic in "$@"; do
    "$ours" "$topic" "$seed" "$count" >"$out/$topic.ours" || status=1
    "$theirs" "$topic" "$seed" "$count" >"$out/$topic.theirs" || status=1
    if diff "$out/$topic.ours" "$out/$topic.theirs" >"$out/$topic.diff"; then
        echo "compare-host: $topic: the same ($count rounds, seed $seed)"
    else
        echo "compare-host: $topic: $(grep -c '^<' "$out/$topic.diff") of" \
            "$(grep -c '' "$out/$topic.ours") lines differ: $out/$topic.diff"
        status=1
    fi
done
exit $status
