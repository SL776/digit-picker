#!/bin/sh
# 纯逻辑层宿主测试:不依赖 ESP-IDF,在普通电脑上用系统 C 编译器跑。
set -e
cd "$(dirname "$0")/.."

CC="${CC:-cc}"
CFLAGS="-std=c11 -Wall -Wextra -Werror -Imain"

echo "== digit model =="
$CC $CFLAGS tests/test_digit_model.c main/digit_model.c -o /tmp/digit_test_model
/tmp/digit_test_model

echo "== digit proto =="
$CC $CFLAGS tests/test_digit_proto.c main/digit_proto.c -o /tmp/digit_test_proto
/tmp/digit_test_proto

echo "all host tests passed"
