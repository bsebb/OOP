#!/usr/bin/env bash
# Runs the station against the course generator and compares with stats.json.
#   ./verify.sh path/to/generator
# Good config: seeds 42, 7, 2026 x chaos 0, 5, 25 x formats lines, json. Every row must PASS.
# Broken config: seed 42 --chaos 5, must finish with exit code 0.
set -u

if [ $# -lt 1 ]; then
    echo "usage: $0 path/to/generator" >&2
    exit 2
fi
GEN="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
HERE="$(cd "$(dirname "$0")" && pwd)"
STATION="$HERE/station"

echo "building..."
(cd "$HERE" && g++ -std=c++20 -Wall -Wextra -pthread -o station src/*.cpp) || exit 1

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# prints "PASS ..." or "FAIL ..." for one run
compare() {
    python3 -I - "$1" "$2" <<'PY'
import json, sys
expected = json.load(open(sys.argv[1]))
out = open(sys.argv[2]).read()
start = out.rfind("\n{\n") + 1 if not out.startswith("{\n") else 0
ours = json.loads(out[start:out.index("\n}", start) + 2])
wrong = [f"{k}: ours {ours.get(k)} vs {v}" for k, v in expected.items() if k != "SEED" and ours.get(k) != v]
summary = f"TOTAL {ours['TOTAL']:>3}  REJECTED {ours['REJECTED']:>2}  SERVED {ours['SERVED']:>3}  UNSERVED {ours['UNSERVED']}"
print(("PASS  " if not wrong else "FAIL  ") + summary + ("" if not wrong else "  <- " + "; ".join(wrong)))
PY
}

fails=0
printf '\n%-6s %-6s %-6s %s\n' seed chaos format result
for seed in 42 7 2026; do
    for chaos in 0 5 25; do
        for format in lines json; do
            dir="$WORK/$seed-$chaos-$format"
            mkdir -p "$dir" && cd "$dir" || exit 1
            "$GEN" --seed "$seed" --chaos "$chaos" --format "$format" > /dev/null
            ext=txt; [ "$format" = json ] && ext=json
            sed "s/^input = .*/input = cars.$ext/" "$HERE/stations-good.conf" > good.conf
            "$STATION" good.conf > out.txt 2> err.txt
            code=$?
            if [ $code -ne 0 ]; then
                line="FAIL  exit code $code"
            else
                line="$(compare stats.json out.txt)"
            fi
            case "$line" in FAIL*) fails=$((fails + 1)) ;; esac
            printf '%-6s %-6s %-6s %s\n' "$seed" "$chaos" "$format" "$line"
        done
    done
done

echo
echo "stations-broken.conf, seed 42, --chaos 5, lines:"
dir="$WORK/broken" && mkdir -p "$dir" && cd "$dir" || exit 1
"$GEN" --seed 42 --chaos 5 --format lines > /dev/null
"$STATION" "$HERE/stations-broken.conf" > out.txt 2> err.txt
code=$?
echo "  exit code $code, $(grep -c '"level":"ERROR"' broken.log) ERROR and $(grep -c '"level":"WARN"' broken.log) WARN lines in broken.log"
echo "  $(compare stats.json out.txt | sed 's/  <- .*//; s/^PASS/same/; s/^FAIL/differs from stats.json:/')"
[ $code -eq 0 ] || fails=$((fails + 1))

echo
if [ $fails -eq 0 ]; then echo "all good"; else echo "$fails problem(s)"; fi
exit $fails
