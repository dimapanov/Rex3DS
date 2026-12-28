#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
image=${DEVKIT_IMAGE:-devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
COPYFILE_DISABLE=1 tar cf - src vendor/include vendor/libts3ds.a vendor/libjson-c.a | docker run --rm -i -w /app "$image" bash -ec '
tar xf -
$DEVKITARM/bin/arm-none-eabi-gcc -O2 -Wall -Werror=return-type -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -D__3DS__ -I$DEVKITPRO/libctru/include -Ivendor/include -I$DEVKITPRO/portlibs/3ds/include src/*.c src/atlas.S -specs=3dsx.specs -L$DEVKITPRO/libctru/lib -L$DEVKITPRO/portlibs/3ds/lib vendor/libts3ds.a -lturbojpeg vendor/libjson-c.a -lmbedtls -lmbedx509 -lmbedcrypto -lctru -lm -o /tmp/rex.elf
$DEVKITARM/bin/arm-none-eabi-size /tmp/rex.elf >&2
smdhtool --create "Rex3DS" "Rex via Tailscale" "Rex3DS" src/icon.png /tmp/rex.smdh
3dsxtool /tmp/rex.elf /tmp/r.3dsx --smdh=/tmp/rex.smdh >&2
tar -C /tmp -cf - r.3dsx rex.elf' > "$tmp/build.tar"
tar xf "$tmp/build.tar" -C "$tmp" r.3dsx rex.elf
mv "$tmp/r.3dsx" build/Rex3DS.3dsx
mv "$tmp/rex.elf" build/Rex3DS.elf
if [ "${1:-}" = --cia ]; then
 "${MAKEROM:-makerom}" -f cia -o build/Rex3DS.cia -elf build/Rex3DS.elf -rsf home/Rex3DS.rsf -target t -exefslogo -icon home/Rex3DS.icn -banner home/rex3d.bnr -major 17
fi
