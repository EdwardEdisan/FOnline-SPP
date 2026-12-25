#!/bin/bash

set -e
cd "$(dirname "$0")"
shopt -s globstar nullglob
for f in ../../../Scripts/**/*.fos; do
    uncrustify -c uncrustify.cfg --no-backup "$f"
done
