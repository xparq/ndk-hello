#!/usr/bin/env bash
set -eo pipefail
cd -- "$(dirname -- "$0")"
PROJECT="$PWD"
fail() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }

# Source your environment first if tools live outside ~/opt.
if [[ -z "$ANDROID_HOME" ]]; then ANDROID_HOME="$HOME/opt/android-sdk"; fi
if [[ ! -x "$NDK_BIN/clang++" ]]; then
    NDK_BIN=''
    for compiler in "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin/clang++ \
                    "$HOME"/opt/android-ndk*/toolchains/llvm/prebuilt/*/bin/clang++; do
        if [[ -x "$compiler" ]]; then NDK_BIN="$(dirname "$compiler")"; break; fi
    done
fi
[[ -n "$NDK_BIN" && -x "$NDK_BIN/clang++" ]] || fail 'Set NDK_BIN to the NDK directory containing clang++.'

if [[ ! -f "$ANDROID_JAR" ]]; then
    ANDROID_JAR=''
    for jar in "$ANDROID_HOME"/platforms/android-35/android.jar \
               "$ANDROID_HOME"/platforms/*/android.jar; do
        if [[ -f "$jar" ]]; then ANDROID_JAR="$jar"; break; fi
    done
fi
[[ -f "$ANDROID_JAR" ]] || fail 'Set ANDROID_HOME to your SDK, or ANDROID_JAR to android.jar.'

# Prefer installed SDK build-tools; PATH remains a fallback.
for dir in "$ANDROID_HOME"/build-tools/35.0.0 "$ANDROID_HOME"/build-tools/*; do
    if [[ -x "$dir/aapt2" && -x "$dir/zipalign" && -x "$dir/apksigner" ]]; then
        export PATH="$dir:$PATH"
        break
    fi
done
for tool in aapt2 zipalign apksigner keytool java zip; do
    command -v "$tool" >/dev/null || fail "Missing tool: $tool"
done
printf 'Compiler: %s\nPlatform: %s\n' "$NDK_BIN/clang++" "$ANDROID_JAR"
"$NDK_BIN/clang++" --version

mkdir -p build/lib/arm64-v8a
printf '\nCompiling native library...\n'
"$NDK_BIN/clang++" --target=aarch64-linux-android23 \
    -std=c++17 -Os -fPIC -shared -fno-exceptions -fno-rtti -nostdlib++ \
    -Wall -Wextra -Werror -Wl,--no-undefined -Wl,-z,max-page-size=16384 \
    -Wl,-soname,libhello.so -Wl,--build-id=none -Wl,-s \
    hello.cpp -o build/lib/arm64-v8a/libhello.so -landroid -llog

printf '\nPackaging...\n'
# These are only regenerated build outputs. Never delete the signing key.
rm -f build/unsigned.apk build/aligned.apk build/hello.apk build/hello.apk.idsig
aapt2 link -I "$ANDROID_JAR" --manifest AndroidManifest.xml -o build/unsigned.apk
(cd build && zip -q unsigned.apk lib/arm64-v8a/libhello.so)
zipalign -f 4 build/unsigned.apk build/aligned.apk

if [[ ! -f debug.keystore ]]; then
    keytool -genkeypair -noprompt -keystore debug.keystore \
        -storepass android -keypass android -alias androiddebugkey \
        -keyalg RSA -keysize 2048 -validity 10000 \
        -dname 'CN=NDK Hello Debug,O=Local Development,C=HU'
fi
apksigner sign --ks debug.keystore --ks-key-alias androiddebugkey \
    --ks-pass pass:android --key-pass pass:android \
    --out build/hello.apk build/aligned.apk
apksigner verify --verbose build/hello.apk
printf '\nBuilt: %s/build/hello.apk\n' "$PROJECT"
printf 'Install: termux-open --view --content-type application/vnd.android.package-archive "%s/build/hello.apk"\n' "$PROJECT"
