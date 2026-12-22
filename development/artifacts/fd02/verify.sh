#!/bin/sh
set -eu
cd "$(dirname "$0")"
base=$PWD
export PYTHONPATH="$base:$base/../../tools" PYTHONDONTWRITEBYTECODE=1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for run in stepctl-live3 altctl-live1; do
    variant=${run%-live*}
    case "$variant" in
        stepctl) report=windows.txt ;;
        altctl) report=latency.txt ;;
    esac
    python3 "$variant/analyze.py" "$run" > "$tmp/report"
    diff -u "$run/$report" "$tmp/report"
    python3 matched_analysis.py "$run" > "$tmp/result"
    diff -u "$run/result.json" "$tmp/result"
    cp -R common "$tmp/$variant"
    cp "$variant/irq_entry.c" "$tmp/$variant/"
    (
        cd "$tmp/$variant"
        make -s image
        python3 -c 'from trial import image; import hashlib,json,sys; assert hashlib.sha256(image[:2046]).hexdigest()==json.load(open(sys.argv[1]))["staged"]' "$base/$run/status.json"
        python3 "$base/$variant/check.py"
        python3 "$base/check_irq.py"
    )
done
