#!/bin/bash
# AMFlow C++ Dependencies Installation Script
# Cross-platform: supports Linux (Ubuntu/Debian/Fedora) and macOS

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
INSTALL_DEPS_DIR="${SCRIPT_DIR}/deps"
CONFIG_FILE="${SCRIPT_DIR}/config"
CHECK_SCRIPT_DIR="${SCRIPT_DIR}/check"

# Default values
USE_SUDO="yes"
WSTP_PATH=""
MPSOLVE_PATH=""
DEPS_PREFIX=""  # Override deps installation prefix
FROM_SOURCE="no" # Force build from source (ignore prebuilt binaries)
NJOBS=""  # Number of parallel jobs (empty = use nproc)
BUILD_DESOLVER="yes"
BUILD_LINK="yes"

# GitHub repo for prebuilt binaries testing
GITHUB_REPO="huangrj522/amflow-cpp"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# -----------------------------------------------------------------------------
# Helpers
# -----------------------------------------------------------------------------
log_info() { echo -e "${GREEN}[INFO]${NC} $1"; }
log_warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }
log_error() { echo -e "${RED}[ERROR]${NC} $1"; }

# -----------------------------------------------------------------------------
# Download with progress bar, retries, and optional integrity check
# Usage: download URL OUTPUT [expected_type]
#   expected_type: "bzip2", "xz", "binary", or "any" (default: any)
# Returns non-zero on failure. With `set -e`, this aborts the script — callers
# that want to fall back on failure must wrap in `if download ...; then`.
# -----------------------------------------------------------------------------
download() {
    local url="$1" output="$2" expected="${3:-any}"
    local max_time=600 connect_timeout=30

    log_info "Downloading: $url"

    local rc=0
    if command -v curl &>/dev/null; then
        curl -fL --progress-bar --retry 5 --retry-delay 3 --retry-all-errors \
             --connect-timeout $connect_timeout --max-time $max_time \
             "$url" -o "$output" || rc=$?
    else
        wget --progress=bar:force --tries=5 --waitretry=3 \
             --connect-timeout=$connect_timeout --timeout=$max_time \
             "$url" -O "$output" || rc=$?
    fi

    if [ $rc -ne 0 ]; then
        log_error "Download failed (curl/wget exit $rc): $url"
        return $rc
    fi

    if [ ! -s "$output" ]; then
        log_error "Download failed (empty file): $url"
        return 1
    fi

    case "$expected" in
        bzip2)
            file "$output" | grep -q 'bzip2 compressed' || {
                log_error "Invalid bzip2 archive from: $url"
                log_error "First 500 bytes of response:"
                head -c 500 "$output" | cat -v
                echo
                rm -f "$output"
                return 1
            }
            ;;
        xz)
            file "$output" | grep -q 'XZ compressed' || {
                log_error "Invalid XZ archive from: $url"
                log_error "First 500 bytes of response:"
                head -c 500 "$output" | cat -v
                echo
                rm -f "$output"
                return 1
            }
            ;;
        binary)
            file "$output" | grep -qE 'ELF|Mach-O' || {
                log_error "Invalid binary from: $url"
                log_error "First 500 bytes of response:"
                head -c 500 "$output" | cat -v
                echo
                rm -f "$output"
                return 1
            }
            ;;
    esac
}

# -----------------------------------------------------------------------------
# Usage
# -----------------------------------------------------------------------------
usage() {
    cat <<EOF
Usage: $0 [OPTIONS]

Options:
  -h, --help           Display this help message
  --no-sudo            Install dependencies locally (no sudo required)
  --deps-prefix PATH   Install dependencies to specified path (default: ./deps)
  -j, --jobs N         Number of parallel jobs (default: nproc)
  --no-link            Only build desolver binary
  --from-source        Force build all dependencies from source (ignore prebuilt binaries)

EOF
    exit 0
}

# -----------------------------------------------------------------------------
# Get number of CPU cores (cross-platform)
# -----------------------------------------------------------------------------
get_nproc() {
    if [ "$OS_TYPE" = "macos" ]; then
        sysctl -n hw.ncpu 2>/dev/null || echo 1
    else
        nproc 2>/dev/null || echo 1
    fi
}

# -----------------------------------------------------------------------------
# Parse arguments
# -----------------------------------------------------------------------------
while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help) usage ;;
        --no-sudo) USE_SUDO="no"; shift ;;
        --deps-prefix) DEPS_PREFIX="$2"; shift 2 ;;
        --from-source) FROM_SOURCE="yes"; shift ;;
        -j*)
            NJOBS="${1#-j}"
            [ -z "$NJOBS" ] && NJOBS="$2" && shift
            [ -z "$NJOBS" ] && NJOBS=$(get_nproc)
            shift
            ;;
        --jobs) NJOBS="$2"; shift 2 ;;
        --no-link) BUILD_LINK="no"; BUILD_DESOLVER="yes"; shift ;;
        *) log_error "Unknown: $1" ; usage ;;
    esac
done

[ -z "$DEPS_PREFIX" ] && DEPS_PREFIX="$INSTALL_DEPS_DIR"
[ -z "$NJOBS" ] && NJOBS=$(get_nproc)

# -----------------------------------------------------------------------------
# OS Detection
# -----------------------------------------------------------------------------
detect_os() {
    OS="$(uname -s)"
    ARCH="$(uname -m)"

    case "$OS" in
        Linux*) OS_TYPE="linux"; DISTRO="ubuntu";;
        # Use clang on macOS for better compatibility
        Darwin*) 
            OS_TYPE="macos"; DISTRO="macos";
            if command -v clang >/dev/null 2>&1; then
                export CC=clang CXX=clang++
            else
                log_warning "clang not found, using default compiler"
            fi
            ;;
        *) log_error "Unsupported OS: $OS"; exit 1 ;;
    esac

    case "$ARCH" in
        x86_64) ARCH="x86-64" ;;
        aarch64|arm64) ARCH="arm64" ;;
    esac

    log_info "OS: $OS_TYPE ($DISTRO), Arch: $ARCH"
}

# -----------------------------------------------------------------------------
# Set library path for dynamic linker (cross-platform)
# -----------------------------------------------------------------------------
set_library_path() {
    local lib_dir="${DEPS_PREFIX}/lib"
    if [ "$OS_TYPE" = "macos" ]; then
        export DYLD_LIBRARY_PATH="${lib_dir}:${DYLD_LIBRARY_PATH}"
    else
        export LD_LIBRARY_PATH="${lib_dir}:${LD_LIBRARY_PATH}"
    fi
}

# -----------------------------------------------------------------------------
# Check binary dependencies (cross-platform: ldd on Linux, otool on macOS)
# -----------------------------------------------------------------------------
check_deps() {
    local bin="$1"
    if [ "$OS_TYPE" = "macos" ]; then
        otool -L "$bin" 2>/dev/null || return 1
    else
        ldd "$bin" 2>/dev/null || return 1
    fi
}

# -----------------------------------------------------------------------------
# Package Manager
# -----------------------------------------------------------------------------
detect_pkg_manager() {
    case "$OS_TYPE" in
        linux)
            PKG_MANAGER=""
            command -v apt-get &>/dev/null && PKG_MANAGER="apt"
            command -v dnf &>/dev/null && PKG_MANAGER="dnf"
            command -v yum &>/dev/null && PKG_MANAGER="yum"
            ;;
        macos)
            command -v brew &>/dev/null && PKG_MANAGER="brew" || PKG_MANAGER=""
            ;;
    esac
    [ -n "$PKG_MANAGER" ] && log_info "Package manager: $PKG_MANAGER"
}

# -----------------------------------------------------------------------------
# Sudo check
# -----------------------------------------------------------------------------
check_sudo() {
    if [ "$USE_SUDO" = "no" ]; then
        log_info "Non-sudo mode: deps will go to ${DEPS_PREFIX}"
        return 0
    fi

    if [ "$(id -u)" = "0" ]; then
        USE_SUDO="yes"; return 0
    fi

    if command -v sudo &>/dev/null && sudo -n true 2>/dev/null; then
        return 0
    fi

    log_warn "sudo unavailable, switching to non-sudo"
    USE_SUDO="no"
}

# -----------------------------------------------------------------------------
# Read existing config
# -----------------------------------------------------------------------------
read_config() {
    if [ -f "$CONFIG_FILE" ]; then
        log_info "Reading existing config..."
        while IFS='=' read -r key value; do
            [[ "$key" =~ ^# ]] && continue
            key=$(trim "$key")
            value=$(trim "$value")
            case "$key" in
                WSLINKDIR) [ -n "$value" ] && WSTP_PATH="$value" ;;
                MPSOLVE) [ -n "$value" ] && MPSOLVE_PATH="$value" ;;
                AMFLOW_GMP_INCLUDE) [ -n "$value" ] && CONFIG_GMP_INCLUDE="$value" ;;
                AMFLOW_MPFR_INCLUDE) [ -n "$value" ] && CONFIG_MPFR_INCLUDE="$value" ;;
                AMFLOW_MPC_INCLUDE) [ -n "$value" ] && CONFIG_MPC_INCLUDE="$value" ;;
                AMFLOW_YAML_CPP_INCLUDE) [ -n "$value" ] && CONFIG_YAML_INCLUDE="$value" ;;
                AMFLOW_BOOST_INCLUDE) [ -n "$value" ] && CONFIG_BOOST_INCLUDE="$value" ;;
                AMFLOW_GMP_LIB) [ -n "$value" ] && CONFIG_GMP_LIB="$value" ;;
                AMFLOW_MPFR_LIB) [ -n "$value" ] && CONFIG_MPFR_LIB="$value" ;;
                AMFLOW_MPC_LIB) [ -n "$value" ] && CONFIG_MPC_LIB="$value" ;;
                AMFLOW_YAML_CPP_LIB) [ -n "$value" ] && CONFIG_YAML_LIB="$value" ;;
            esac
        done < "$CONFIG_FILE"
    fi
}

trim() { echo "$1" | sed 's/^[[:space:]]*//;s/[[:space:]]*$//'; }

# -----------------------------------------------------------------------------
# Find library/include
# -----------------------------------------------------------------------------
# Helper: look for a library file in a directory
has_lib() { [ -f "$1/lib${2}.so" ] || [ -f "$1/lib${2}.a" ] || [ -f "$1/lib${2}.dylib" ]; }

# Helper: look for an include file/dir in a path
has_inc() { [ -d "$1/$2" ] || [ -f "$1/$2.h" ] || [ -f "$1/$2.hpp" ]; }

# Helper: check config-specified path for a lib (uses indirect var expansion)
# hyphens in lib name → underscores in config var (yaml-cpp → CONFIG_YAML_CPP_LIB)
check_config_lib() {
    local lib=$1
    local config_var="CONFIG_${lib//-/_}_LIB"
    local config_path="${!config_var}"
    [ -n "$config_path" ] && has_lib "$config_path" "$lib" && echo "$config_path" && return 0
    return 1
}

# Helper: check config-specified path for an include (uses indirect var expansion)
# hyphens in name → underscores in config var (yaml-cpp → CONFIG_YAML_CPP_INCLUDE)
check_config_inc() {
    local inc=$1
    local config_var="CONFIG_${inc//-/_}_INCLUDE"
    local config_path="${!config_var}"
    [ -n "$config_path" ] && has_inc "$config_path" "$inc" && echo "$config_path" && return 0
    return 1
}

find_lib() {
    local lib=$1
    check_config_lib "$lib" && return 0
    # Check DEPS_PREFIX first (for --no-sudo builds)
    [ -n "${DEPS_PREFIX}" ] && for dir in "${DEPS_PREFIX}/lib" "${DEPS_PREFIX}/lib64" "${DEPS_PREFIX}"; do
        has_lib "$dir" "$lib" && echo "$dir" && return 0
    done
    # Check system paths
    case "$OS_TYPE" in
        linux)
            for dir in "/usr/local/lib" "/usr/lib/x86_64-linux-gnu" "/usr/lib/aarch64-linux-gnu" "/usr/lib" "/usr/lib64"; do
                has_lib "$dir" "$lib" && echo "$dir" && return 0
            done
            ;;
        macos)
            for dir in "/usr/local/lib" "/opt/homebrew/lib" "/usr/lib"; do
                has_lib "$dir" "$lib" && echo "$dir" && return 0
            done
            ;;
    esac
    return 1
}

find_inc() {
    local inc=$1
    check_config_inc "$inc" && return 0
    # Check DEPS_PREFIX first (for --no-sudo builds)
    [ -n "${DEPS_PREFIX}" ] && for dir in "${DEPS_PREFIX}/include"; do
        has_inc "$dir" "$inc" && echo "$dir" && return 0
    done
    # Check system paths
    case "$OS_TYPE" in
        linux)
            for dir in "/usr/local/include" "/usr/include" "/usr/include/x86_64-linux-gnu" "/usr/include/aarch64-linux-gnu"; do
                has_inc "$dir" "$inc" && echo "$dir" && return 0
            done
            ;;
        macos)
            for dir in "/usr/local/include" "/opt/homebrew/include" "/usr/include"; do
                has_inc "$dir" "$inc" && echo "$dir" && return 0
            done
            # Search Cellar subdirs (homebrew puts headers in versioned subdirs like /opt/homebrew/Cellar/gmp/6.2.1/include/)
            local cellar_inc=$(find /opt/homebrew/Cellar -maxdepth 3 -name "${inc}.h" -o -name "${inc}.hpp" 2>/dev/null | head -1)
            if [ -n "$cellar_inc" ]; then
                dirname "$cellar_inc"
                return 0
            fi
            ;;
    esac
    return 1
}

# -----------------------------------------------------------------------------
# Check package installed
# -----------------------------------------------------------------------------
is_pkg_installed() {
    local pkg=$1
    # Check DEPS_PREFIX and system paths first
    find_lib "$pkg" &>/dev/null && return 0
    find_inc "$pkg" &>/dev/null && return 0
    # In non-sudo mode, skip package manager check
    if [ "$USE_SUDO" = "no" ]; then
        return 1
    fi
    # Check package manager
    case "$PKG_MANAGER" in
        apt) dpkg-query -W -f='${Status}' "lib${pkg}-dev" 2>/dev/null | grep -q "ok installed" && return 0 ;;
        dnf|yum) rpm -q "${pkg}-devel" &>/dev/null && return 0 ;;
        brew) brew list --formula "$pkg" &>/dev/null 2>&1 && return 0 ;;
    esac
    return 1
}

# -----------------------------------------------------------------------------
# Install system package (only when sudo is available)
# -----------------------------------------------------------------------------
install_pkg() {
    # Never use package manager in non-sudo mode
    if [ "$USE_SUDO" = "no" ]; then
        return 1
    fi

    local pkg=$1
    case "$PKG_MANAGER" in
        apt)
            if ! dpkg-query -W -f='${Status}' "lib${pkg}-dev" 2>/dev/null | grep -q "ok installed"; then
                [ "$USE_SUDO" = "yes" ] && apt-get install -y "lib${pkg}-dev" || return 1
            fi
            ;;
        dnf)
            if ! rpm -q "${pkg}-devel" &>/dev/null; then
                [ "$USE_SUDO" = "yes" ] && dnf install -y "${pkg}-devel" || return 1
            fi
            ;;
        brew)
            if ! brew list --formula "$pkg" &>/dev/null 2>&1; then
                brew install "$pkg"
            fi
            ;;
    esac
    return 0
}

# -----------------------------------------------------------------------------
# MPSolve prerequisites
# -----------------------------------------------------------------------------
install_mpsolve_deps() {
    log_info "Installing MPSolve build prerequisites..."
    # GMP
    if is_pkg_installed "gmp"; then
        log_info "GMP already installed, skipping"
    elif [ -n "$PKG_MANAGER" ] && install_pkg "gmp"; then
        log_info "GMP installed via package manager"
    else
        build_lib "gmp" "6.3.0" "https://ftp.gnu.org/gnu/gmp/gmp-6.3.0.tar.xz"
    fi
}

# -----------------------------------------------------------------------------
# Build from source
# -----------------------------------------------------------------------------
build_lib() {
    local lib=$1 version=$2 url=$3 extra_config=$4
    log_info "Building $lib $version from source..."

    local src="/tmp/${lib}-${version}-$$"
    mkdir -p "$src" && cd "$src"

    local archive="${lib}.tar.xz"
    download "$url" "$archive" xz
    tar xf "$archive"

    local build_dir=$(find . -maxdepth 1 -type d -name "${lib}-*" | head -1)
    cd "$build_dir"

    # if use sudo, install to /usr/local; otherwise install to DEPS_PREFIX
    if [ "$USE_SUDO" = "yes" ]; then
        local INSTALL_PATH="/usr/local"
        local config_opts="--prefix=/usr/local"
    else
        local INSTALL_PATH="${DEPS_PREFIX}"
        local config_opts="--prefix=${DEPS_PREFIX}"
    fi

    ./configure ${config_opts} $extra_config
    make -j${NJOBS}

    make install

    cd "$SCRIPT_DIR"
    rm -rf "$src"

    [ "$USE_SUDO" = "no" ] && set_library_path
    [ "$USE_SUDO" = "yes" ] && [ "$OS_TYPE" = "linux" ] && ldconfig 2>/dev/null || true

    log_info "$lib installed to $INSTALL_PATH"
}

# -----------------------------------------------------------------------------
# Build yaml-cpp
# -----------------------------------------------------------------------------
build_yaml_cpp() {
    log_info "Building yaml-cpp from source..."
    local src="/tmp/yaml-cpp-$$"
    git clone --depth 1 -b yaml-cpp-0.9.0 https://github.com/jbeder/yaml-cpp.git "$src"
    mkdir -p "$src/build" && cd "$src/build"
    cmake .. -DCMAKE_INSTALL_PREFIX="${DEPS_PREFIX}" -DYAML_BUILD_SHARED_LIBS=OFF
    make -j${NJOBS}
    make install
    cd "$SCRIPT_DIR" && rm -rf "$src"
    log_info "yaml-cpp installed"
}

# -----------------------------------------------------------------------------
# Install Boost
# -----------------------------------------------------------------------------
install_boost() {
    if [ "$USE_SUDO" = "no" ]; then
        log_info "Non-sudo mode: building Boost from source..."
        build_boost
        return 0
    fi

    # Try package manager first (only if sudo available)
    case "$PKG_MANAGER" in
        apt)
            # Check available boost version - extract just the version number (e.g., "1.83.0" from "1.83.0.1ubuntu2")
            local boost_pkg_ver=$(apt-cache show libboost-dev 2>/dev/null | grep "^Version:" | head -1 | \
                awk '{print $2}' | sed 's/.*://' | cut -d'-' -f1 | cut -d'~' -f1 | cut -d'.' -f1-3 || echo "0")
            if version_ge "$boost_pkg_ver" "1.83"; then
                log_info "Installing Boost $boost_pkg_ver via apt..."
                [ "$USE_SUDO" = "yes" ] && sudo apt-get install -y libboost-dev
                if [ $? -eq 0 ]; then
                    return 0
                else
                    log_warn "apt-get install failed, will build Boost from source"
                fi
            else
                log_info "Boost version $boost_pkg_ver < 1.83, will build from source"
            fi
            ;;
        dnf)
            local boost_pkg_ver=$(dnf info boost-devel 2>/dev/null | grep "^Version" | awk '{print $3}' || echo "0")
            if version_ge "$boost_pkg_ver" "1.83"; then
                log_info "Installing Boost $boost_pkg_ver via dnf..."
                [ "$USE_SUDO" = "yes" ] && sudo dnf install -y boost-devel
                if [ $? -eq 0 ]; then
                    return 0
                else
                    log_warn "dnf install failed, will build Boost from source"
                fi
            fi
            ;;
        brew)
            brew install boost
            return 0
            ;;
    esac

    # Fall back to tarball
    build_boost
}

# -----------------------------------------------------------------------------
# Build Boost from tarball
# -----------------------------------------------------------------------------
build_boost() {
    local version="1_90_0"
    local version_dots="1.90.0"
    local url="https://archives.boost.io/release/${version_dots}/source/boost_${version}.tar.bz2"
    log_info "Building Boost $version from source..."

    local src="/tmp/boost-$$"
    mkdir -p "$src" && cd "$src"
    download "$url" "boost_${version}.tar.bz2" bzip2

    if [ "$OS_TYPE" = "macos" ]; then
        bzip2 -d -c "boost_${version}.tar.bz2" | tar xf -
    else
        tar xjf "boost_${version}.tar.bz2"
    fi
    cd "boost_${version}"
    ./bootstrap.sh

    # if use sudo
    if [ "$USE_SUDO" = "yes" ]; then
        local INSTALL_PATH="/usr/local"
    else
        local INSTALL_PATH="${DEPS_PREFIX}"
    fi

    mkdir -p "$INSTALL_PATH/include"
    cp -r "boost" "$INSTALL_PATH/include/"
    # ./b2 headers --prefix="${DEPS_PREFIX}" 

    cd "$SCRIPT_DIR" && rm -rf "$src"
    log_info "Boost installed to ${INSTALL_PATH}"

}

# -----------------------------------------------------------------------------
# Install MPSolve
# -----------------------------------------------------------------------------
install_mpsolve() {
    # Use user-specified or found path
    if [ -n "$MPSOLVE_PATH" ] && [ -f "$MPSOLVE_PATH" ]; then
        log_info "Using MPSolve at: $MPSOLVE_PATH"
        return 0
    fi

    if command -v mpsolve &>/dev/null; then
        log_info "MPSolve found: $(command -v mpsolve)"
        MPSOLVE_PATH=$(command -v mpsolve)
        return 0
    fi

    log_info "MPSolve not found, building from tarball..."
    install_mpsolve_deps  # install gmp

    local version="3.2.3"
    local src="/tmp/mpsolve-${version}"
    mkdir -p "$src" && cd "$src"

    download "https://numpi.dm.unipi.it/wp-content/uploads/2025/08/mpsolve-${version}.tar.bz2" "mpsolve.tar.bz2" bzip2

    if [ "$OS_TYPE" = "macos" ]; then
        bzip2 -d -c "mpsolve.tar.bz2" | tar xf -
    else
        tar xjf "mpsolve.tar.bz2"
    fi
    cd "mpsolve-${version}"

    # if use sudo
    if [ "$USE_SUDO" = "yes" ]; then
        local config_opts="--prefix=/usr/local"
        MPSOLVE_PATH="/usr/local/bin/mpsolve"
    else
        local config_opts="--prefix=${DEPS_PREFIX}"
        MPSOLVE_PATH="${DEPS_PREFIX}/bin/mpsolve"
    fi

    # patch - add missing yyparse declaration to avoid implicit declaration warning
    sed -i.bak '25a\
    #ifndef _MPS_YYPARSE_DECLARED\
    #define _MPS_YYPARSE_DECLARED 1\
    int yyparse (void * scanner, void * data);\
    #endif
    ' src/libmps/monomial/tokenizer.l

    # On macOS with homebrew, set include/lib paths for gmp
    if [ "$OS_TYPE" = "macos" ]; then
        local gmp_inc=$(find_inc "gmp" || echo "")
        local gmp_lib=$(find_lib "gmp" || echo "")
        [ -n "$gmp_inc" ] && config_opts="$config_opts CPPFLAGS=-I$gmp_inc"
        [ -n "$gmp_lib" ] && config_opts="$config_opts LDFLAGS=-L$gmp_lib"
    fi

    ./configure $config_opts
    make -j${NJOBS}
    # On macOS, use sudo
    if [ "$USE_SUDO" = "yes" ] && [ "$OS_TYPE" = "macos" ]; then
        sudo make install
    else
        make install
    fi

    cd "$SCRIPT_DIR" && rm -rf "$src"

    if [ "$USE_SUDO" = "no" ]; then
        add_to_path "${DEPS_PREFIX}/bin"
        export PATH="${DEPS_PREFIX}/bin:${PATH}"
    fi

    log_info "MPSolve installed to $MPSOLVE_PATH"
}

# -----------------------------------------------------------------------------
# Add to PATH
# -----------------------------------------------------------------------------
add_to_path() {
    local dir=$1
    local rc=""
    [ -f "$HOME/.bashrc" ] && rc="$HOME/.bashrc"
    [ -f "$HOME/.zshrc" ] && rc="$HOME/.zshrc"
    [ -n "$rc" ] && ! grep -q "$dir" "$rc" 2>/dev/null && echo "export PATH=\"$dir:\$PATH\"" >> "$rc"
    source "$rc" 2>/dev/null

}

# -----------------------------------------------------------------------------
# Detect WSTP
# -----------------------------------------------------------------------------
detect_wstp() {
    # if $WSTP_PATH is set but invalid, warn and continue to search
    if [ -n "$WSTP_PATH" ] && [ ! -d "$WSTP_PATH" ]; then
        log_warn "Invalid WSTP path: $WSTP_PATH"
    fi

    # if $WSTP_PATH is set and valid, use it
    if [ -n "$WSTP_PATH" ] && [ -d "$WSTP_PATH" ]; then
        log_info "Using WSTP at: $WSTP_PATH"
        return 0
    fi
    
    local libpath="/SystemFiles/Links/WSTP/DeveloperKit"
    case "$OS_TYPE" in
        linux)
            # Glob to find any Mathematica installation with WSTP
            for dir in /usr/local/Wolfram/Mathematica/*/"$libpath"/* /usr/local/Wolfram/Wolfram/*/"$libpath"/*; do
                if [ -d "$dir" ]; then
                    WSTP_PATH="$dir"
                    log_info "Found WSTP at: $WSTP_PATH"
                    return 0
                fi
            done
            ;;
        macos)
            # Glob to find Mathematica or Wolfram app with WSTP
            for dir in /Applications/Mathematica*.app/Contents/$libpath/* /Applications/Wolfram*.app/Contents/$libpath/*; do
                if [ -d "$dir" ]; then
                    WSTP_PATH="$dir"
                    log_info "Found WSTP at: $WSTP_PATH"
                    return 0
                fi
            done
            ;;
    esac
    if [ "$BUILD_LINK" = "yes" ]; then
        log_error "WSTP not found, please provide path in config or install Mathematica/Wolfram with WSTP support."
        return 1
    fi
}

# -----------------------------------------------------------------------------
# Count missing deps and ask approval
# -----------------------------------------------------------------------------
count_missing_deps() {
    local missing=()

    for lib in gmp mpfr mpc yaml-cpp boost; do
        if ! is_pkg_installed "$lib"; then
            missing+=("$lib")
        fi
    done

    if [ ${#missing[@]} -gt 0 ]; then
        echo ""
        log_warn "Missing dependencies: ${missing[*]}"
        echo ""
        echo "This script will install them by:"
        echo "  1. Trying system package manager first"
        echo "  2. Building from source if package manager fails or unavailable"
        echo ""
        echo "Installation path: /usr/local (requires sudo) or ${DEPS_PREFIX} (no sudo)"
        echo ""

        # Auto-approve in CI
        if [ "$CI" = "true" ] || [ "$CI" = "1" ]; then
            log_info "CI detected, auto-approving installation"
        else
            read -p "Proceed with installation? [y/N] " -n 1 -r
            echo
            [[ $REPLY =~ ^[Yy]$ ]] || { log_info "Aborted"; exit 0; }
        fi
    else
        log_info "All dependencies already installed"
    fi
}

# -----------------------------------------------------------------------------
# Install dependencies
# -----------------------------------------------------------------------------
install_deps() {
    # GMP
    if is_pkg_installed "gmp"; then
        log_info "GMP already installed, skipping"
    elif [ -n "$PKG_MANAGER" ] && install_pkg "gmp"; then
        log_info "GMP installed via package manager"
    else
        build_lib "gmp" "6.3.0" "https://ftp.gnu.org/gnu/gmp/gmp-6.3.0.tar.xz"
    fi

    # MPFR
    if is_pkg_installed "mpfr"; then
        log_info "MPFR already installed, skipping"
    elif [ -n "$PKG_MANAGER" ] && install_pkg "mpfr"; then
        log_info "MPFR installed via package manager"
    else
        build_lib "mpfr" "4.2.2" "https://www.mpfr.org/mpfr-current/mpfr-4.2.2.tar.xz"
    fi

    # MPC
    if is_pkg_installed "mpc"; then
        log_info "MPC already installed, skipping"
    elif [ -n "$PKG_MANAGER" ] && install_pkg "mpc"; then
        log_info "MPC installed via package manager"
    else
        # MPC configure is confused by LD_LIBRARY_PATH (known issue - see INSTALL file).
        # We build it separately to clear LD_LIBRARY_PATH during configure but keep it for make install.
        log_info "Building MPC from source..."
        local mpc_src="/tmp/mpc-1.4.0-$$"
        mkdir -p "$mpc_src" && cd "$mpc_src"
        download "https://ftp.gnu.org/gnu/mpc/mpc-1.4.0.tar.xz" "mpc.tar.xz" xz
        tar xf mpc.tar.xz
        cd mpc-1.4.0

        # Clear LD_LIBRARY_PATH for configure - MPC's configure is confused by it
        local saved_ld="$LD_LIBRARY_PATH"
        unset LD_LIBRARY_PATH

        # if use sudo, install to /usr/local; otherwise install to DEPS_PREFIX
        if [ "$USE_SUDO" = "yes" ]; then
            local INSTALL_PATH="/usr/local"
            local config_opts="--prefix=/usr/local"
        else
            local INSTALL_PATH="${DEPS_PREFIX}"
            local config_opts="--prefix=${DEPS_PREFIX}"
        fi

        # Pass explicit paths so configure finds MPFR without needing LD_LIBRARY_PATH
        config_opts="${config_opts} --with-gmp=${DEPS_PREFIX} --with-mpfr=${DEPS_PREFIX}"
        ./configure ${config_opts}

        # Restore LD_LIBRARY_PATH for make install
        export LD_LIBRARY_PATH="$saved_ld"

        make -j${NJOBS}
        make install

        cd "$SCRIPT_DIR"
        rm -rf "$mpc_src"
        [ "$USE_SUDO" = "no" ] && set_library_path
        [ "$USE_SUDO" = "yes" ] && [ "$OS_TYPE" = "linux" ] && ldconfig 2>/dev/null || true
        log_info "MPC installed to $INSTALL_PATH"
    fi

    # yaml-cpp
    if [ "$OS_TYPE" = "macos" ]; then
        log_info "Building static yaml-cpp from source on macOS..."
        build_yaml_cpp
    elif is_pkg_installed "yaml-cpp"; then
        log_info "yaml-cpp already installed, skipping"
    elif [ -n "$PKG_MANAGER" ] && install_pkg "yaml-cpp"; then
        log_info "yaml-cpp installed via package manager"
    else
        build_yaml_cpp
    fi

    # Boost (always need headers, check version)
    local boost_ver=$(get_boost_version)
    if version_ge "$boost_ver" "1.83"; then
        log_info "Boost $boost_ver >= 1.83, skipping"
    else
        install_boost
    fi
}

# -----------------------------------------------------------------------------
# Get Boost version
# -----------------------------------------------------------------------------
get_boost_version() {
    local hdr=""
    for p in "/usr/local/include/boost/version.hpp" "/usr/include/boost/version.hpp"; do
        [ -f "$p" ] && hdr="$p" && break
    done
    [ -z "$hdr" ] && echo "0.0.0" && return
    local v=$(grep -oP '#define\s+BOOST_VERSION\s+\K\d+' "$hdr" 2>/dev/null | head -1)
    [ -z "$v" ] && echo "0.0.0" && return
    echo "$((v/100000)).$(((v/100)%1000)).$((v%100))"
}

version_ge() {
    printf '%s\n%s\n' "$2" "$1" | sort -V -C
}

# -----------------------------------------------------------------------------
# Generate config
# -----------------------------------------------------------------------------
generate_config() {
    log_info "Generating config..."

    # Always call find_inc/find_lib to get current paths - ignore stale CONFIG_* values
    YAML_INC=$(find_inc "yaml-cpp" || echo "/usr/local/include")
    GMP_INC=$(find_inc "gmp" || echo "/usr/local/include")
    MPFR_INC=$(find_inc "mpfr" || echo "/usr/local/include")
    MPC_INC=$(find_inc "mpc" || echo "/usr/local/include")
    BOOST_INC=$(find_inc "boost" || echo "/usr/local/include")

    YAML_LIB=$(find_lib "yaml-cpp" || echo "/usr/local/lib")
    GMP_LIB=$(find_lib "gmp" || echo "/usr/local/lib")
    MPFR_LIB=$(find_lib "mpfr" || echo "/usr/local/lib")
    MPC_LIB=$(find_lib "mpc" || echo "/usr/local/lib")

    # Only write WSLINKDIR if WSTP was found
    local wstp_config=""
    [ -n "$WSTP_PATH" ] && wstp_config="# Path to Wolfram WSTP Developer Kit
WSLINKDIR=${WSTP_PATH}
"

    cat > "$CONFIG_FILE" << EOF
${wstp_config}# MPSolve executable command
MPSOLVE=${MPSOLVE_PATH}

# Include directories
AMFLOW_GMP_INCLUDE=${GMP_INC}
AMFLOW_MPFR_INCLUDE=${MPFR_INC}
AMFLOW_MPC_INCLUDE=${MPC_INC}
AMFLOW_YAML_CPP_INCLUDE=${YAML_INC}
AMFLOW_BOOST_INCLUDE=${BOOST_INC}

# Library directories
AMFLOW_GMP_LIB=${GMP_LIB}
AMFLOW_MPFR_LIB=${MPFR_LIB}
AMFLOW_MPC_LIB=${MPC_LIB}
AMFLOW_YAML_CPP_LIB=${YAML_LIB}
EOF

    # print config summary
    log_info "Configuration summary:"
    log_info "MPSolve: ${MPSOLVE_PATH}"
    log_info "GMP include: ${GMP_INC}, lib: ${GMP_LIB}"
    log_info "MPFR include: ${MPFR_INC}, lib: ${MPFR_LIB}"
    log_info "MPC include: ${MPC_INC}, lib: ${MPC_LIB}"
    log_info "yaml-cpp include: ${YAML_INC}, lib: ${YAML_LIB}"
    log_info "Boost include: ${BOOST_INC}"

    log_info "Config written to $CONFIG_FILE"

}

# -----------------------------------------------------------------------------
# Build
# -----------------------------------------------------------------------------
do_build() {
    log_info "Building..."

    [ "$USE_SUDO" = "no" ] && set_library_path

    if [ "$BUILD_LINK" = "yes" ]; then
        log_info "Building all..."
        make -j${NJOBS}
    else
        log_info "Building desolver only..."
        make -j${NJOBS} desolver
    fi

    log_info "Build complete!"
}

# -----------------------------------------------------------------------------
# Check
# -----------------------------------------------------------------------------
do_check() {
    log_info "Checking installation..."

    if [ "$BUILD_LINK" = "yes" ]; then
        log_info "Running full check..."
        chmod +x "$CHECK_SCRIPT_DIR/check_install.sh"
        "$CHECK_SCRIPT_DIR/check_install.sh"
    else
        log_info "Running desolver check..."
        chmod +x "$CHECK_SCRIPT_DIR/check_install.sh"
        "$CHECK_SCRIPT_DIR/check_install.sh" --no-check-link
    fi

    log_info "Check complete!"
}

# -----------------------------------------------------------------------------
# Try prebuilt binary
# -----------------------------------------------------------------------------
try_prebuilt() {
    if [ "$FROM_SOURCE" == "yes" ]; then
        log_info "Building from source, skipping prebuilt binary"
        return 1
    fi

    local os_suffix="${OS_TYPE}-${ARCH}"
    # Private github repo for testing - replace with actual repo and release URL when available
    local api_url="https://github.com/${GITHUB_REPO}/releases/download/latest"
    local dl_url="${api_url}/desolver-${os_suffix}-binaries"

    # Modify release_url when the release is published
    local dl_url="https://gitlab.com/multiloop-pku/amflow/-/package_files/314791094/download"

    log_info "Checking for prebuilt binaries..."

    local tmp="/tmp/amflow-bin-$$"
    mkdir -p "$tmp"

    USER="abc" # Diabled local tests for release. Set to "huang" to enable local testing.
    # If it's me, use gh release download API to get the actual asset URL (handles redirects and API changes)
    if [ $USER = "huang" ]; then
        gh release download latest --repo "$GITHUB_REPO" --pattern "desolver-${os_suffix}-binaries" -O "$tmp/desolver" 2>/dev/null
    else
        # For others, try direct download. If this fails (network/timeout), `set -e`
        # will abort — otherwise the file check below catches 404/HTML and falls back.
        if ! download "$dl_url" "$tmp/desolver"; then
            log_warn "Prebuilt desolver download failed, will build from source"
            return 1
        fi
    fi

    # Check if desolver is a binary (not an HTML error page or something)
    if ! file "$tmp/desolver" | grep -q 'ELF'; then
        log_warn "No available prebuilt desolver or failed to download, building from source"
        return 1
    fi

    chmod +x "$tmp/desolver"
    cp "$tmp/desolver" "$SCRIPT_DIR/desolver"

    # Check if static
    if [ "$OS_TYPE" = "macos" ]; then
        log_info "Prebuilt desolver is macOS binary"
    else
        if ldd "$SCRIPT_DIR/desolver" 2>&1 | grep -q "not a dynamic"; then
            log_info "Prebuilt desolver is static"
        else
            log_warn "Prebuilt desolver is not fully static"
        fi
    fi

    log_info "Prebuilt desolver installed"

    # Try to fetch link binary
    local link_dl_url="${api_url}/link-${os_suffix}-binaries"
    local link_dl_url="https://gitlab.com/multiloop-pku/amflow/-/package_files/314791210/download"

    if [ $USER = "huang" ]; then
        gh release download latest --repo "$GITHUB_REPO" --pattern "link-${os_suffix}-binaries" -O "$tmp/link" 2>/dev/null
    else
        # Fall back to source build if the prebuilt is missing or unreachable.
        if ! download "$link_dl_url" "$tmp/link"; then
            log_warn "Prebuilt link download failed, will build from source"
            return 1
        fi
    fi

    # Check if link is a binary (not an HTML error page or something)
    if ! file "$tmp/link" | grep -q 'ELF'; then
        log_warn "No available prebuilt link or failed to download, building from source"
        return 1
    fi

    chmod +x "$tmp/link"
    cp "$tmp/link" "$SCRIPT_DIR/link"

    # Check link dependencies
    local deps_output=$(check_deps "$SCRIPT_DIR/link" 2>&1 || echo "check failed")
    if echo "$deps_output" | grep -q "not found"; then
        log_warn "link has missing dependencies:"
        echo "$deps_output" | grep "not found"
        echo "building link from source to resolve dependencies"
        return 1
    else
        log_info "link binary OK (deps check passed)"
    fi

    rm -rf "$tmp"
    return 0
}

# -----------------------------------------------------------------------------
# Main
# -----------------------------------------------------------------------------
main() {
    log_info "======================================"
    log_info "AMFlow C++ Installation"
    log_info "======================================"

    detect_os
    detect_pkg_manager
    check_sudo
    read_config
    detect_wstp

    install_mpsolve

    # Try prebuilt first
    if try_prebuilt; then
        log_info "Using prebuilt binary"
    else
        count_missing_deps
        install_deps
        generate_config
        do_build
    fi

    do_check

    log_info ""
    log_info "======================================"
    log_info "Installation complete!"
    log_info "======================================"
    log_info ""
}

main
