#!/bin/bash

# Tests run multi-threaded.

START_TIME=$SECONDS

YELLOW='\033[0;33m'
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

print_elapsed_time() {
    local elapsed=$((SECONDS - START_TIME))
    echo -e "${YELLOW}Total execution time: $((elapsed / 60))m $((elapsed % 60))s${NC}"
}

tests=(
    "t1_aui" "t2_box" "t3_label" "t4_scrollbar" "t5_button"
    "t6_list" "t7_inputbox" "t8_table" "t9_combobox" "t10_progressbar"
    "t11_modal_window"
)

envs=(
    "valgrind_wayland" "valgrind_xcb" "raw_wayland" "raw_xcb"
)

echo -e "${YELLOW}Building binaries...${NC}"
if ! make -j"$(nproc)"; then
    echo -e "${RED}Error: Build failed. Exiting script.${NC}"
    print_elapsed_time
    exit 1
fi

LOG_DIR=$(mktemp -d)
trap 'rm -rf "$LOG_DIR"' EXIT

run_single_test() {
    local name="$1"
    local env_type="$2"
    local test_num="$3"
    local base="$LOG_DIR/${test_num}_${name}_${env_type}"
    local log_file="${base}.log"
    local status_file="${base}.status"

    {
        echo "=== Running Test ${test_num} (${name}) [${env_type}] ==="
        local exit_code=0
        case "$env_type" in
            "valgrind_wayland")
                stdbuf -o0 valgrind --error-exitcode=1 --leak-check=full --errors-for-leak-kinds=all "./bin/$name"
                exit_code=$?
                ;;
            "valgrind_xcb")
                AUI_FORCE_X11=1 stdbuf -o0 valgrind --error-exitcode=1 --leak-check=full --errors-for-leak-kinds=all "./bin/$name"
                exit_code=$?
                ;;
            "raw_wayland")
                "./bin/$name"
                exit_code=$?
                ;;
            "raw_xcb")
                AUI_FORCE_X11=1 "./bin/$name"
                exit_code=$?
                ;;
            *)
                echo "Unknown env_type: $env_type"
                exit_code=2
                ;;
        esac
        echo "--------------------------------------------------"
        echo "$exit_code" > "$status_file"
        exit "$exit_code"
    } > "$log_file" 2>&1
}

MAX_JOBS="$(nproc)"
pids=()
test_num=0

echo -e "${YELLOW}Running tests in parallel (max ${MAX_JOBS} concurrent jobs)...${NC}"

for name in "${tests[@]}"; do
    ((test_num++))
    for env in "${envs[@]}"; do
        run_single_test "$name" "$env" "$test_num" &
        pids+=($!)

        if [ "${#pids[@]}" -ge "$MAX_JOBS" ]; then
            wait -n 2>/dev/null || true
            new_pids=()
            for pid in "${pids[@]}"; do
                if kill -0 "$pid" 2>/dev/null; then
                    new_pids+=("$pid")
                fi
            done
            pids=("${new_pids[@]}")
        fi
    done
done

for pid in "${pids[@]}"; do
    wait "$pid" 2>/dev/null || true
done

# Deterministic log assembly and honest status check
final_file="all_tests_output.lst"
: > "$final_file"
FAILED=0
failed_list=()

test_num=0
for name in "${tests[@]}"; do
    ((test_num++))
    for env in "${envs[@]}"; do
        base="$LOG_DIR/${test_num}_${name}_${env}"
        log_file="${base}.log"
        status_file="${base}.status"

        if [ -f "$log_file" ]; then
            cat "$log_file" >> "$final_file"
        fi

        code=1
        if [ -f "$status_file" ]; then
            code=$(<"$status_file")
        fi

        if [ "$code" -ne 0 ]; then
            FAILED=1
            failed_list+=("Test ${test_num} (${name}) [${env}] -> exit ${code}")
        fi
    done
done

if [ "$FAILED" -eq 0 ]; then
    echo -e "${GREEN}+++ALL Success+++${NC}"
    echo -e "All test output saved to: ${final_file}"
    print_elapsed_time
else
    {
        echo ""
        echo "=== FAILED SUMMARY ==="
        for item in "${failed_list[@]}"; do
            echo "$item"
        done
    } >> "$final_file"

    echo -e "${RED}Error: One or more tests failed.${NC}"
    for item in "${failed_list[@]}"; do
        echo -e "${RED}  - ${item}${NC}"
    done
    echo -e "${RED}Error output saved to: ${final_file}${NC}"
    print_elapsed_time
    exit 1
fi

