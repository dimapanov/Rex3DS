#!/bin/sh
set -eu
cd "$(dirname "$0")"
ts="${1:-}"
if [ -z "$ts" ]; then
 ts=$(mktemp -d)
 git clone https://github.com/cadl/libts3ds.git "$ts"
 git -C "$ts" checkout 017d45b9efba36ec494b4e048e9c319fdf1a373f
 git -C "$ts" submodule update --init --recursive
fi
patch="$PWD/vendor/browser-login.patch"
if git -C "$ts" apply --check "$patch" 2>/dev/null; then
 git -C "$ts" apply "$patch"
else
 git -C "$ts" apply --reverse --check "$patch"
fi
cmp "$ts/include/ts3ds.h" vendor/include/ts3ds.h
COPYFILE_DISABLE=1 tar -C "$ts" --exclude='.git' -cf - src ports components include third_party/cjson third_party/lwip/src Makefile.3ds | docker run --rm -i -w /app devkitpro/devkitarm bash -ec 'tar xf -; make -s -j4 -f Makefile.3ds >&2; cat build/3ds/libts3ds.a' >vendor/ts.tmp
test -s vendor/ts.tmp
mv vendor/ts.tmp vendor/libts3ds.a
