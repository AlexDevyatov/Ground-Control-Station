#!/usr/bin/env bash

set -euo pipefail

build_dir=""
with_fake_telemetry=0
smoke_test=0
wait_for_exit=0
startup_timeout_sec=5
manage_app_lifecycle=0
cleanup_app_on_exit=0
cleanup_sender_on_exit=0
app_waiter_pid=""
app_pid_file=""

usage() {
    cat <<'EOF'
Usage: ./scripts/run_app.sh [options]

Options:
  --build-dir PATH         Use a specific build directory containing appuntitled.exe
  --with-fake-telemetry    Start scripts/fake_telemetry_sender.py and keep it attached to the app lifecycle
  --smoke-test             Verify that the app stays alive for a few seconds, then stop it
  --wait                   Wait until the app exits and return its exit code
  --startup-timeout SEC    Seconds to wait in smoke-test mode (default: 5)
  --help                   Show this help message
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        --build-dir)
            [[ $# -ge 2 ]] || { echo "Missing value for --build-dir" >&2; exit 1; }
            build_dir="$2"
            shift 2
            ;;
        --with-fake-telemetry)
            with_fake_telemetry=1
            shift
            ;;
        --smoke-test)
            smoke_test=1
            shift
            ;;
        --wait)
            wait_for_exit=1
            shift
            ;;
        --startup-timeout)
            [[ $# -ge 2 ]] || { echo "Missing value for --startup-timeout" >&2; exit 1; }
            startup_timeout_sec="$2"
            shift 2
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            echo "Unknown argument: $1" >&2
            usage >&2
            exit 1
            ;;
    esac
done

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "$script_dir/.." && pwd)"
app_pid=""
sender_pid=""

process_is_running() {
    local pid="${1:-}"
    [[ -n "${pid}" ]] && kill -0 "${pid}" 2>/dev/null
}

stop_process() {
    local pid="${1:-}"

    if ! process_is_running "${pid}"; then
        return 0
    fi

    kill "${pid}" 2>/dev/null || true
    wait "${pid}" 2>/dev/null || true
}

windows_process_is_running() {
    local pid="${1:-}"

    [[ -n "${pid}" ]] || return 1

    powershell.exe -NoProfile -Command "if (Get-Process -Id ${pid} -ErrorAction SilentlyContinue) { exit 0 } else { exit 1 }" >/dev/null 2>&1
}

stop_windows_process() {
    local pid="${1:-}"

    if ! windows_process_is_running "${pid}"; then
        return 0
    fi

    powershell.exe -NoProfile -Command "Stop-Process -Id ${pid} -Force -ErrorAction SilentlyContinue" >/dev/null 2>&1 || true
}

escape_powershell_literal() {
    printf "%s" "$1" | sed "s/'/''/g"
}

cleanup() {
    local exit_status=$?
    trap - EXIT INT TERM

    if [[ ${cleanup_app_on_exit} -eq 1 ]]; then
        stop_windows_process "${app_pid}"
    fi

    if [[ -n "${app_waiter_pid}" ]]; then
        stop_process "${app_waiter_pid}"
    fi

    if [[ ${cleanup_sender_on_exit} -eq 1 ]]; then
        stop_process "${sender_pid}"
    fi

    if [[ -n "${app_pid_file}" ]]; then
        rm -f "${app_pid_file}"
    fi

    exit "${exit_status}"
}

handle_interrupt() {
    if [[ ${manage_app_lifecycle} -eq 1 ]]; then
        cleanup_app_on_exit=1
    fi

    if [[ ${with_fake_telemetry} -eq 1 ]]; then
        cleanup_sender_on_exit=1
    fi

    exit 130
}

trap cleanup EXIT
trap handle_interrupt INT TERM

resolve_app_path() {
    local requested_build_dir="${1:-}"
    local candidate=""

    if [[ -n "${requested_build_dir}" ]]; then
        candidate="${requested_build_dir%/}/appuntitled.exe"
        if [[ -f "${candidate}" ]]; then
            printf '%s\n' "${candidate}"
            return 0
        fi

        echo "appuntitled.exe was not found in the requested build directory: ${requested_build_dir}" >&2
        return 1
    fi

    candidate="${repo_root}/build/check-build/appuntitled.exe"
    if [[ -f "${candidate}" ]]; then
        printf '%s\n' "${candidate}"
        return 0
    fi

    candidate="$(
        find "${repo_root}/build" -type f -name "appuntitled.exe" -printf '%T@ %p\n' 2>/dev/null \
            | sort -nr \
            | head -n 1 \
            | cut -d' ' -f2-
    )"

    if [[ -n "${candidate}" && -f "${candidate}" ]]; then
        printf '%s\n' "${candidate}"
        return 0
    fi

    echo "appuntitled.exe was not found under the build directory. Build the project first." >&2
    return 1
}

start_fake_telemetry_sender() {
    if ! command -v python >/dev/null 2>&1; then
        echo "Python is required to run fake_telemetry_sender.py, but 'python' was not found in PATH." >&2
        return 1
    fi

    local sender_script="${repo_root}/scripts/fake_telemetry_sender.py"
    if [[ ! -f "${sender_script}" ]]; then
        echo "Fake telemetry sender script was not found: ${sender_script}" >&2
        return 1
    fi

    (
        cd "${repo_root}"
        python "${sender_script}"
    ) &
    sender_pid=$!
    cleanup_sender_on_exit=1
    echo "Started fake telemetry sender (PID ${sender_pid})."
}

start_app() {
    local app_path="$1"
    local app_working_dir="$2"
    local windows_app_path=""
    local windows_working_dir=""
    local escaped_app_path=""
    local escaped_working_dir=""

    windows_app_path="$(cygpath -w "${app_path}")"
    windows_working_dir="$(cygpath -w "${app_working_dir}")"
    escaped_app_path="$(escape_powershell_literal "${windows_app_path}")"
    escaped_working_dir="$(escape_powershell_literal "${windows_working_dir}")"

    if [[ ${wait_for_exit} -eq 1 || ${smoke_test} -eq 1 ]]; then
        app_pid_file="$(mktemp)"

        powershell.exe -NoProfile -Command "& {
            \$proc = Start-Process -FilePath '${escaped_app_path}' -WorkingDirectory '${escaped_working_dir}' -PassThru
            Write-Output \$proc.Id
            [Console]::Out.Flush()
            \$proc.WaitForExit()
            exit \$proc.ExitCode
        }" >"${app_pid_file}" &
        app_waiter_pid=$!

        for _ in $(seq 1 50); do
            if [[ -s "${app_pid_file}" ]]; then
                break
            fi

            if ! process_is_running "${app_waiter_pid}"; then
                break
            fi

            sleep 0.1
        done

        if [[ ! -s "${app_pid_file}" ]]; then
            wait "${app_waiter_pid}" || true
            echo "Failed to capture the app PID from PowerShell launcher." >&2
            return 1
        fi

        app_pid="$(tr -d '\r' <"${app_pid_file}" | head -n 1)"
        return 0
    fi

    app_pid="$(
        powershell.exe -NoProfile -Command "& {
            \$proc = Start-Process -FilePath '${escaped_app_path}' -WorkingDirectory '${escaped_working_dir}' -PassThru
            Write-Output \$proc.Id
        }" | tr -d '\r'
    )"
}

app_path="$(resolve_app_path "${build_dir}")"
app_working_dir="$(cd "$(dirname "${app_path}")" && pwd)"

if [[ ${with_fake_telemetry} -eq 1 ]]; then
    start_fake_telemetry_sender
    wait_for_exit=1
fi

start_app "${app_path}" "${app_working_dir}"

echo "Started app: ${app_path}"
echo "App PID: ${app_pid}"

if [[ ${smoke_test} -eq 1 ]]; then
    manage_app_lifecycle=1
    cleanup_app_on_exit=1
    sleep "${startup_timeout_sec}"

    if ! windows_process_is_running "${app_pid}"; then
        if [[ -n "${app_waiter_pid}" ]]; then
            wait "${app_waiter_pid}" || exit_code=$?
        fi
        echo "Smoke test failed: the app exited early with code ${exit_code:-1}." >&2
        exit 1
    fi

    echo "Smoke test passed: the app stayed alive for ${startup_timeout_sec} second(s)."
    stop_windows_process "${app_pid}"
    if [[ -n "${app_waiter_pid}" ]]; then
        wait "${app_waiter_pid}" 2>/dev/null || true
        app_waiter_pid=""
    fi
    app_pid=""
    cleanup_app_on_exit=0
    exit 0
fi

if [[ ${wait_for_exit} -eq 1 ]]; then
    manage_app_lifecycle=1
    wait "${app_waiter_pid}"
    app_exit_code=$?
    app_waiter_pid=""
    app_pid=""
    exit "${app_exit_code}"
fi
