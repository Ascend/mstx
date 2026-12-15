#!/bin/bash
# Copyright (c) 2026 Huawei Technologies Co.,Ltd.
# Licensed under Mulan PSL v2: http://license.coscl.org.cn/MulanPSL2
set -euo pipefail

mstx_root=$(cd "$(dirname "$0")/../.." && pwd)
cann_root=${ASCEND_HOME_PATH:?Set ASCEND_HOME_PATH to a real CANN installation}
mstx_library=$(realpath "${1:-${mstx_root}/build/c/libms_tools_ext.so}")
device_id=${2:-0}
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT

# Use installed device libraries explicitly; never inherit a simulator search path.
export LD_LIBRARY_PATH="$(dirname "$mstx_library"):${cann_root}/lib64:/usr/local/Ascend/driver/lib64/common:/usr/local/Ascend/driver/lib64/driver:/usr/local/Ascend/driver/lib64"
unset LD_PRELOAD MSTX_TEST_SKIP_NAMING
export MSTX_INJECTION_PATH="${test_dir}/libnaming_probe.so"

g++ -std=c++11 -fPIC -shared -I "${mstx_root}/c/include" \
    "${mstx_root}/test/c/injection_stub.cpp" -o "$MSTX_INJECTION_PATH"
g++ -std=c++11 -I "${mstx_root}/c/include" -I "${cann_root}/include" \
    "${mstx_root}/test/npu/resource_naming.cpp" -L "${cann_root}/lib64" \
    -lascendcl -ldl -pthread -o "${test_dir}/header_test"
g++ -std=c++11 -DMSTX_NO_IMPL -I "${mstx_root}/c/include" -I "${cann_root}/include" \
    "${mstx_root}/test/npu/resource_naming.cpp" "$mstx_library" -L "${cann_root}/lib64" \
    -lascendcl -ldl -pthread -o "${test_dir}/shared_test"

# Without a SONAME, ldd prints the dependency path directly.
ldd "${test_dir}/shared_test" |
    sed -E 's/^[[:blank:]]*([^[:blank:]]+ => )?//; s/ \(0x[[:xdigit:]]+\)$//' |
    grep -Fx -- "$mstx_library"
timeout 60s "${test_dir}/header_test" "$device_id"
timeout 60s "${test_dir}/shared_test" "$device_id"
