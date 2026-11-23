#!/bin/bash
# Build StixMaster on macOS and install the VST3 (Cubase) into your plug-in folder.
#   ./build.sh              pull main, build, test, install
#   ./build.sh --no-pull    build the code as it is on disk
#   ./build.sh --no-tests   skip the tests
#   ./build.sh --no-install build and test only
#   ./build.sh --universal  Apple Silicon + Intel (slower; for releases). Default: this Mac's chip only.
set -euo pipefail

pull=1; tests=1; install=1; universal=0
for arg in "$@"; do
    case "$arg" in
        --no-pull)    pull=0 ;;
        --no-tests)   tests=0 ;;
        --no-install) install=0 ;;
        --universal)  universal=1 ;;
        *) echo "Unknown option: $arg"; exit 1 ;;
    esac
done

repo="$(cd "$(dirname "$0")" && pwd)"
built="$repo/build/StixMaster_artefacts/Release"
vst3Dir="$HOME/Library/Audio/Plug-Ins/VST3"

step() { printf '\n\033[36m== %s\033[0m\n' "$1"; }
fail() { printf '\n\033[31mFAILED: %s\033[0m\n' "$1"; exit 1; }

# Homebrew tools may not be on PATH in every shell.
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
for tool in git cmake; do
    command -v "$tool" >/dev/null || fail "$tool not found. Run: brew install cmake ninja"
done

cd "$repo"

if [ $pull = 1 ]; then
    step 'Get latest main'
    git pull --ff-only || fail 'git pull (local changes or not on main?)'
fi

step 'Build'
archs="$(uname -m)"
[ $universal = 1 ] && archs="arm64;x86_64"
generator=()
if [ ! -f build/CMakeCache.txt ] && command -v ninja >/dev/null; then generator=(-G Ninja); fi
cmake -B build ${generator[@]+"${generator[@]}"} -DCMAKE_BUILD_TYPE=Release \
    "-DCMAKE_OSX_ARCHITECTURES=$archs" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 || fail 'configure'
cmake --build build --config Release --parallel || fail 'build'

if [ $tests = 1 ]; then
    step 'Unit tests'
    ctest --test-dir build -C Release --output-on-failure || fail 'unit tests'
fi

if [ $install = 0 ]; then
    printf '\n\033[32mBuilt StixMaster (%s), not installed\033[0m\n' "$(git describe --always --dirty)"
    exit 0
fi

step 'Install'
if pgrep -f '/Cubase[^/]*\.app/' >/dev/null; then
    echo 'Note: Cubase is running. Restart it to load the new build.'
fi
mkdir -p "$vst3Dir"
rm -rf "$vst3Dir/StixMaster.vst3"
ditto "$built/VST3/StixMaster.vst3" "$vst3Dir/StixMaster.vst3"
codesign --force --deep --sign - "$vst3Dir/StixMaster.vst3" >/dev/null 2>&1 || fail 'sign StixMaster.vst3'
echo "Installed $vst3Dir/StixMaster.vst3"
cp "$repo/docs/StixMaster-Manual.pdf" "$vst3Dir/"   # the menu's "Owner's manual" looks beside the plugin

printf '\n\033[32mInstalled StixMaster (%s)\033[0m\n' "$(git describe --always --dirty)"
