#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
curl -fsSL https://s3.amazonaws.com/json-c_releases/releases/json-c-0.16.tar.gz -o "$tmp/json.tar.gz"
(cd "$tmp" && echo '8e45ac8f96ec7791eaf3bb7ee50e9c2100bbbc87b8d0f1d030c5ba8a0288d96b  json.tar.gz' | shasum -a 256 -c -)
image=${DEVKIT_IMAGE:-devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5}
docker run --rm -i -w /tmp/j "$image" bash -ec '
tar xzf -
cmake -S json-c-0.16 -B lean -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/3DS.cmake \
 -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DCMAKE_BUILD_TYPE=Release \
 -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DBUILD_TESTING=OFF \
 -DHAVE_SETLOCALE=OFF -DHAVE_USELOCALE=OFF -DHAVE_SNPRINTF=ON -DHAVE_VASPRINTF=ON \
 -DHAVE_DECL_ISNAN=ON -DHAVE_DECL_ISINF=ON -DHAVE_DECL_INFINITY=ON -DHAVE_DECL_NAN=ON \
 -DDISABLE_THREAD_LOCAL_STORAGE=ON -DDISABLE_EXTRA_LIBS=ON -DHAVE_ARC4RANDOM=OFF \
 -DHAVE_GETRANDOM=OFF -DHAVE_SYS_RANDOM_H=OFF >&2
cmake --build lean -j4 --target json-c >&2
cat lean/libjson-c.a' <"$tmp/json.tar.gz" >"$tmp/libjson-c.a"
test -s "$tmp/libjson-c.a"
mv "$tmp/libjson-c.a" vendor/libjson-c.a
