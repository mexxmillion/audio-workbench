#!/bin/sh
set -eu
cd "$(dirname "$0")"
for project in soundings soundings-ii stillroom; do
 (cd "plugins/$project" && python3 bank.py && python3 live.py)
done
