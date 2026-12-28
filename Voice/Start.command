#!/bin/zsh
set -eu
cd "${0:A:h}"
umask 077
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
ts=$(command -v tailscale || echo /Applications/Tailscale.app/Contents/MacOS/Tailscale)
ip=$("$ts" ip -4 | head -1)
[[ "$ip" == 100.* ]] || { echo "Включите Tailscale на Mac"; exit 1; }
mkdir -p private
cfg="$PWD/private/voice.cfg"
if [[ -f "$cfg" ]]; then
 read -r old token < "$cfg"
else
 token=$(openssl rand -hex 32)
fi
printf '%s %s\n' "$ip" "$token" > "$cfg.tmp"
mv "$cfg.tmp" "$cfg"
label=local.rex3ds.voice
if launchctl list "$label" >/dev/null 2>&1;then launchctl remove "$label";sleep 1;fi
runtime=$(mktemp -d "${TMPDIR:-/tmp}/rex3ds-voice.XXXXXXXX")
chmod 700 "$runtime"
cp Rex3DS-Voice en-ru-uk.tzf vad.onnx "$runtime/"
cp "$cfg" "$runtime/voice.cfg"
printf '%s\n' "$runtime" > private/runtime
launchctl submit -l "$label" -- "$runtime/Rex3DS-Voice" "$runtime/voice.cfg"
for i in {1..20};do
 if /usr/sbin/lsof -nP -iTCP:34826 -sTCP:LISTEN | grep -q 'Rex3DS'; then break; fi
 sleep 0.25
done
/usr/sbin/lsof -nP -iTCP:34826 -sTCP:LISTEN |grep -q 'Rex3DS' || { echo "Не удалось запустить сервис"; exit 1; }
echo "Rex3DS Voice запущен. Для консоли нужен private/voice.cfg."
