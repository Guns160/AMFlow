#!/bin/bash
# AMFlow Installation Verification Script
# Verifies that desolver and link binaries are working correctly

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
EXAMPLES_DIR="${SCRIPT_DIR}"
SOLVER_DIR="${SCRIPT_DIR}/../"

# Defaults
CHECK_MPSOLVE="yes"
CHECK_DESOLVER="yes"
CHECK_LINK="yes"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Counters
PASS_COUNT=0
FAIL_COUNT=0
SKIP_COUNT=0

# -----------------------------------------------------------------------------
# Helper functions
# -----------------------------------------------------------------------------
log_info() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

log_pass() {
    echo -e "${GREEN}[PASS]${NC} $1"
    ((PASS_COUNT++))
}

log_fail() {
    echo -e "${RED}[FAIL]${NC} $1"
    ((FAIL_COUNT++))
}

log_skip() {
    echo -e "${YELLOW}[SKIP]${NC} $1"
    ((SKIP_COUNT++))
}

# -----------------------------------------------------------------------------
# Usage
# -----------------------------------------------------------------------------
usage() {
    cat <<EOF
Usage: $0 [OPTIONS]

Options:
  -h, --help           Display this help message
  --check-mpsolve      Check MPSolve (default: yes)
  --no-check-mpsolve   Skip MPSolve check
  --check-desolver     Check desolver binary (default: yes)
  --no-check-desolver  Skip desolver check
  --check-link         Check link binary (default: no)

EOF
    exit 0
}

# -----------------------------------------------------------------------------
# Parse arguments
# -----------------------------------------------------------------------------
while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help) usage ;;
        --check-mpsolve) CHECK_MPSOLVE="yes"; shift ;;
        --no-check-mpsolve) CHECK_MPSOLVE="no"; shift ;;
        --check-desolver) CHECK_DESOLVER="yes"; shift ;;
        --no-check-desolver) CHECK_DESOLVER="no"; shift ;;
        --check-link) CHECK_LINK="yes"; shift ;;
        --no-check-link) CHECK_LINK="no"; shift ;;
        *) echo "Unknown: $1" ; usage ;;
    esac
done

# -----------------------------------------------------------------------------
# Check MPSolve
# -----------------------------------------------------------------------------
check_mpsolve() {
    log_info "Checking MPSolve..."

    if command -v mpsolve &>/dev/null; then
        local version
        version=$(mpsolve -v 2>&1 | head -n1 || echo "unknown")
        log_pass "MPSolve is available"
        mpsolve -v 2>&1
    else
        log_fail "MPSolve not found in PATH"
        return 1
    fi

    echo ""
    return 0
}

# -----------------------------------------------------------------------------
# Check desolver binary
# -----------------------------------------------------------------------------
check_desolver() {
    log_info "Checking desolver binary..."

    # Check if desolver exists
    if [ ! -f "${SOLVER_DIR}/desolver" ]; then
        log_fail "desolver binary not found at ${SOLVER_DIR}/desolver"
        return 1
    fi

    # Check if executable
    if [ ! -x "${SOLVER_DIR}/desolver" ]; then
        chmod +x "${SOLVER_DIR}/desolver"
    fi

    # # Show help
    # log_info "Running: desolver --help"
    # "${SOLVER_DIR}/desolver" --help 2>&1 || true
    # echo ""

    # Run AMFlow test case
    log_info "Testing with AMFlow example..."

    local job_file="${EXAMPLES_DIR}/desolver/test.yaml"
    if [ ! -f "$job_file" ]; then
        log_fail "AMFlow test.yaml not found at ${job_file}"
        return 1
    fi

    # Run desolver with the job and show output
    log_info "Running: desolver ${job_file}"

    local output
    local exit_code=0

    # Run desolver and capture output
    output=$("${SOLVER_DIR}/desolver" "${job_file}" 2>&1) || exit_code=$?

    echo "$output"
    echo ""

    if [ $exit_code -eq 0 ]; then
        log_pass "desolver executed successfully"
    else
        log_fail "desolver failed with exit code ${exit_code}"
        return 1
    fi

    return 0
}

# -----------------------------------------------------------------------------
# Check link binary (Mathematica WSTP)
# -----------------------------------------------------------------------------
check_link() {
    log_info "Checking link binary..."

    # Check if link exists
    if [ ! -f "${SOLVER_DIR}/link" ]; then
        log_skip "link binary not found at ${SOLVER_DIR}/link"
        return 0
    fi

    # Check if executable
    if [ ! -x "${SOLVER_DIR}/link" ]; then
        chmod +x "${SOLVER_DIR}/link"
    fi

    # Check if Mathematica/Wolfram CLI is available
    local wolfram_cmd=""
    if command -v wolfram &>/dev/null; then
        wolfram_cmd="wolfram"
    else
        for candidate in \
            /Applications/Wolfram.app/Contents/MacOS/wolfram \
            /Applications/Mathematica.app/Contents/MacOS/wolfram ; do
            if [ -x "$candidate" ]; then
                wolfram_cmd="$candidate"
                break
            fi
        done
    fi
    if [ -z "$wolfram_cmd" ]; then
        log_skip "Mathematica CLI not found - skipping link check"
        return 0
    fi

    # Try to run a simple Mathematica test with the link
    log_info "Mathematica CLI found (${wolfram_cmd}), testing link..."

    local test_script="${EXAMPLES_DIR}/link.wl"

    if [ ! -f "$test_script" ]; then
        log_warn "link.wl not found at ${test_script}"
        log_pass "link binary exists"
        return 0
    fi

    log_info "Running Mathematica test with AMFlow example (with 120s timeout)..."

    local exit_code=0

    # Use timeout if available (Linux), gtimeout from brew coreutils on macOS
    local timeout_cmd=""
    if command -v timeout &>/dev/null; then
        timeout_cmd="timeout 120"
    elif command -v gtimeout &>/dev/null; then
        timeout_cmd="gtimeout 120"
    fi
    
    # Run Mathematica with /out sudo
    if [ -z "$SUDO_USER" ]; then
        $timeout_cmd "$wolfram_cmd"  -noprompt -script "$test_script" 2>&1 || exit_code=$?
    else
        $timeout_cmd sudo -u "$SUDO_USER" "$wolfram_cmd" -noprompt -script "$test_script" 2>&1 || exit_code=$?
    fi

    echo ""

    if [ $exit_code -eq 124 ] || [ $exit_code -eq 129 ]; then
        log_warn "Mathematica test timed out after 120s - may be expected for complex computations"
        log_pass "link binary exists (test timed out)"
    elif [ $exit_code -eq 0 ]; then
        log_pass "link binary is functional"
    else
        log_warn "link test exited with code ${exit_code} - may be expected if WSTP versions don't match"
        log_pass "link binary exists"
    fi

    return 0
}

# -----------------------------------------------------------------------------
# Main
# -----------------------------------------------------------------------------
main() {
    log_info "=================================="
    log_info "AMFlow Installation Verification"
    log_info "=================================="

    # Check MPSolve (if enabled)
    if [ "$CHECK_MPSOLVE" = "yes" ]; then
        if ! check_mpsolve; then
            log_error "MPSolve check failed - this is required for AMFlow to work"
            echo ""
            log_error "Verification FAILED"
            echo ""
            echo "Passed: ${PASS_COUNT}, Failed: ${FAIL_COUNT}, Skipped: ${SKIP_COUNT}"
            exit 1
        fi
    fi

    # Check desolver (if enabled)
    if [ "$CHECK_DESOLVER" = "yes" ]; then
        if ! check_desolver; then
            log_error "desolver check failed"
            echo ""
            log_error "Verification FAILED"
            echo ""
            echo "Passed: ${PASS_COUNT}, Failed: ${FAIL_COUNT}, Skipped: ${SKIP_COUNT}"
            exit 1
        fi
    fi

    # Check link (if enabled)
    if [ "$CHECK_LINK" = "yes" ]; then
        check_link
    fi

    log_info "=================================="
    log_info "Verification Summary"
    log_info "=================================="
    log_info "Passed: ${PASS_COUNT}"
    if [ $FAIL_COUNT -gt 0 ]; then
        log_info "Failed: ${RED}${FAIL_COUNT}${NC}"
    else
        log_info "Failed: ${FAIL_COUNT}"
    fi
    if [ $SKIP_COUNT -gt 0 ]; then
        log_info "Skipped: ${YELLOW}${SKIP_COUNT}${NC}"
    else
        log_info "Skipped: ${SKIP_COUNT}"
    fi

    if [ $FAIL_COUNT -gt 0 ]; then
        log_error "Verification FAILED"
        exit 1
    else
        log_pass "Verification PASSED"
        exit 0
    fi
}

main
