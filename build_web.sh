#!/usr/bin/env bash
# =============================================================================
# build_web.sh - Build GAM200 for WebGL2 (OpenGL ES 3.0) via Emscripten + SDL2
#
# macOS/Linux counterpart of build_web.bat. Keep the two in sync.
#
# Layout: Engine/  (engine code, include root)
#         Game/    (game code, include root)
# Every .cpp under Engine/ and Game/ is compiled automatically.
#
# Prerequisites:
#   None you need to install by hand. If em++ is not already on PATH,
#   this script will bootstrap emsdk into ./emsdk itself.
#
# Run from the project root:
#   ./build_web.sh
#   ./build_web.sh Debug
#   ./build_web.sh Release
#
# Output: web/index.html (+ index.js, index.wasm, index.data)
# Run:    emrun web/index.html
#
# Backend: SDL2 only.
# =============================================================================

set -e

# --- Build configuration -----------------------------------------------------

BUILD_TYPE="${1:-Release}"

case "$BUILD_TYPE" in
    Debug|debug)
        BUILD_FLAGS=(-O0 -g -gsource-map -sASSERTIONS=2)
        BUILD_TYPE="Debug"
        ;;
    Release|release)
        BUILD_FLAGS=(-O2 -sASSERTIONS=0)
        BUILD_TYPE="Release"
        ;;
    *)
        echo "error: unknown build configuration: $BUILD_TYPE"
        echo "Usage: ./build_web.sh [Debug|Release]"
        exit 1
        ;;
esac

echo "Building GAM200 WebGL - ${BUILD_TYPE} configuration..."

# --- Locate or bootstrap em++ ------------------------------------------------

EMSDK_VERSION="6.0.9"

if [ -n "$JENKINS_URL" ]; then
    # Shared cache across all branches and PRs on the Jenkins agent
    EMSDK_DIR="/var/lib/jenkins-agent/emsdk-cache"
else
    EMSDK_DIR="./emsdk-wsl"
fi

# Clone the Linux SDK repository if it doesn't exist.
if [ ! -d "$EMSDK_DIR" ]; then
    echo "[INFO] Linux emsdk not found. Cloning repository..."

    git clone https://github.com/emscripten-core/emsdk.git "$EMSDK_DIR"
fi

# Make sure this is a valid emsdk repository.
if [ ! -f "$EMSDK_DIR/emsdk" ] || [ ! -f "$EMSDK_DIR/emsdk_env.sh" ]; then
    echo "[ERROR] Invalid emsdk installation at ${EMSDK_DIR}"
    exit 1
fi

# Resolve the SDK directory to an absolute path.
EMSDK_DIR="$(cd "$EMSDK_DIR" && pwd)"

echo "[INFO] Installing/checking Emscripten ${EMSDK_VERSION}..."

# emsdk install is safe to run repeatedly.
# It won't redownload an SDK version that is already installed.
"$EMSDK_DIR/emsdk" install "$EMSDK_VERSION"

echo "[INFO] Activating Emscripten ${EMSDK_VERSION}..."

"$EMSDK_DIR/emsdk" activate "$EMSDK_VERSION"

# Load the Linux SDK environment.
source "$EMSDK_DIR/emsdk_env.sh"

# Use the compiler from this specific SDK, not a Windows compiler
# that might be inherited through WSL's PATH.
EMXX="$EMSDK_DIR/upstream/emscripten/em++"

if [ ! -x "$EMXX" ]; then
    echo "[ERROR] Emscripten compiler not found:"
    echo "        $EMXX"
    exit 1
fi

# Verify the compiler version.
EMXX_VERSION="$("$EMXX" --version 2>&1)"

echo "[INFO] Compiler version:"
echo "$EMXX_VERSION"

if ! printf '%s\n' "$EMXX_VERSION" | grep -Fq "$EMSDK_VERSION"; then
    echo "[ERROR] Expected Emscripten ${EMSDK_VERSION}."
    exit 1
fi

echo "[SUCCESS] Emscripten ${EMSDK_VERSION} is ready."

# --- Fetch GLM ---------------------------------------------------------------

GLM_DIR="third_party/glm"
GLM_TAG="1.0.1"

if [ ! -f "${GLM_DIR}/glm/glm.hpp" ]; then
    if [ -d "$GLM_DIR" ]; then
        rm -rf "$GLM_DIR"
    fi

    echo "Fetching GLM ${GLM_TAG} into ${GLM_DIR} ..."
    git clone --branch "${GLM_TAG}" --depth 1 \
        https://github.com/g-truc/glm.git "$GLM_DIR"
fi

# --- Fetch stb ----------------------------------------------------------------

STB_DIR="third_party/stb"

if [ ! -f "${STB_DIR}/stb_image.h" ]; then
    if [ -d "$STB_DIR" ]; then
        rm -rf "$STB_DIR"
    fi

    echo "Fetching stb into ${STB_DIR} ..."
    git clone --depth 1 \
        https://github.com/nothings/stb.git "$STB_DIR"
fi

# --- Fetch nlohmann/json -----------------------------------------------------

JSON_DIR="third_party/nlohmann_json"
JSON_TAG="v3.11.3"

if [ ! -f "${JSON_DIR}/nlohmann/json.hpp" ]; then
    echo "Fetching nlohmann/json ${JSON_TAG} into ${JSON_DIR} ..."

    mkdir -p "${JSON_DIR}/nlohmann"

    curl -fsSL \
        -o "${JSON_DIR}/nlohmann/json.hpp" \
        "https://raw.githubusercontent.com/nlohmann/json/${JSON_TAG}/single_include/nlohmann/json.hpp"

    curl -fsSL \
        -o "${JSON_DIR}/nlohmann/json_fwd.hpp" \
        "https://raw.githubusercontent.com/nlohmann/json/${JSON_TAG}/single_include/nlohmann/json_fwd.hpp"
fi

# --- Check FMOD --------------------------------------------------------------

FMOD_DIR="Extern/FMOD"

if [ ! -f "${FMOD_DIR}/Lib/fmod_wasm.a" ]; then
    echo "error: FMOD WebAssembly library not found:"
    echo "       ${FMOD_DIR}/Lib/fmod_wasm.a"
    exit 1
fi

if [ ! -f "${FMOD_DIR}/inc/fmod.hpp" ]; then
    echo "error: FMOD headers not found:"
    echo "       ${FMOD_DIR}/inc/fmod.hpp"
    exit 1
fi

# --- Collect sources ---------------------------------------------------------

# Every .cpp under Engine/ and Game/.
# Bash arrays preserve filenames containing spaces.

if [ ! -d Engine ] || [ ! -d Game ]; then
    echo "error: expected Engine/ and Game/ directories."
    exit 1
fi

SOURCES=()

while IFS= read -r -d '' file; do
    SOURCES+=("$file")
done < <(find Engine Game -type f -name '*.cpp' -print0)

if [ ${#SOURCES[@]} -eq 0 ]; then
    echo "error: no .cpp files found under Engine/ or Game/."
    exit 1
fi

echo "Found ${#SOURCES[@]} source files."

# --- Build -------------------------------------------------------------------

# Flag notes:
#
#   -IEngine -IGame
#       Include roots for engine and game headers.
#
#   -IExtern/FMOD/inc
#       FMOD headers.
#
#   -sUSE_SDL=2
#       Emscripten SDL2 port.
#
#   -sUSE_FREETYPE=1
#       Emscripten FreeType port.
#
#   -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
#       WebGL2 / OpenGL ES 3.0 only.
#
#   FULL_ES3 is deliberately NOT set.
#
#   -sALLOW_MEMORY_GROWTH=1
#       Allows WebAssembly memory to grow when required.
#
#   -sEXPORTED_RUNTIME_METHODS
#       Exposes JavaScript runtime utilities for browser integration.
#       This does not export C++ functions automatically.
#
#   -sASYNCIFY
#       Allows synchronous-looking C++ code to interact with asynchronous
#       JavaScript operations where required.
#
#   --preload-file
#       Packages asset directories into index.data.
#
#   --shell-file shell.html
#       Uses the project's custom HTML shell.

rm -rf web
mkdir -p web

echo "Compiling sources..."
echo

"$EMXX" -std=c++20 "${BUILD_FLAGS[@]}" \
    "${SOURCES[@]}" \
    "${FMOD_DIR}/Lib/fmod_wasm.a" \
    -IEngine \
    -IGame \
    -I"${FMOD_DIR}/inc" \
    -I"${GLM_DIR}" \
    -I"${STB_DIR}" \
    -I"${JSON_DIR}" \
    -sUSE_SDL=2 \
    -sUSE_FREETYPE=1 \
    -sMIN_WEBGL_VERSION=2 \
    -sMAX_WEBGL_VERSION=2 \
    -sALLOW_MEMORY_GROWTH=1 \
    -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,setValue,getValue \
    -sASYNCIFY \
    --preload-file shaders \
    --preload-file images \
    --preload-file tilemaps \
    --preload-file fonts \
    --preload-file data \
    --preload-file sounds \
    --shell-file shell.html \
    -o web/index.html

echo
echo Build succeeded.

# Do not start a blocking web server in CI/Jenkins environments
if [ -n "$JENKINS_URL" ] || [ -n "$CI" ] || [ "$2" == "--no-serve" ]; then
    echo "CI environment detected. Skipping local web server."
    exit 0
fi

echo Starting local web server...
if command -v python3 >/dev/null 2>&1; then
    PYTHON=python3
elif command -v python >/dev/null 2>&1; then
    PYTHON=python
else
    echo "ERROR: Python is required to run the local web server."
    exit 1
fi

"$PYTHON" -m http.server 8000 --directory web
