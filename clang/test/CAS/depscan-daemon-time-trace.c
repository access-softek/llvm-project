// Check -ftime-trace of the depscan daemon.

// REQUIRES: clang-cc1daemon

// RUN: rm -rf %t && mkdir -p %t

// RUN: %clang -cc1depscand -execute %{clang-daemon-dir}/%basename_t \
// RUN:   -ftime-trace=%t/daemon.json -ftime-trace-granularity=0 \
// RUN:   -cas-args -fcas-path %t/cas -- \
// RUN:   %clang -target x86_64-apple-macos11 -Xclang -fcas-path -Xclang %t/cas \
// RUN:     -fdepscan=daemon \
// RUN:     -fdepscan-daemon=%{clang-daemon-dir}/%basename_t -fsyntax-only %s
// RUN: FileCheck %s --input-file=%t/daemon.json

// By default the trace is written next to the socket.
// RUN: rm -f %{clang-daemon-dir}/%basename_t.time-trace.json
// RUN: %clang -cc1depscand -execute %{clang-daemon-dir}/%basename_t \
// RUN:   -ftime-trace -ftime-trace-granularity=0 \
// RUN:   -cas-args -fcas-path %t/cas -- \
// RUN:   %clang -target x86_64-apple-macos11 -Xclang -fcas-path -Xclang %t/cas \
// RUN:     -fdepscan=daemon \
// RUN:     -fdepscan-daemon=%{clang-daemon-dir}/%basename_t -fsyntax-only %s
// RUN: FileCheck %s \
// RUN:   --input-file=%{clang-daemon-dir}/%basename_t.time-trace.json

// RUN: not %clang -cc1depscand -run %{clang-daemon-dir}/%basename_t-bad \
// RUN:   -ftime-trace -ftime-trace-granularity=abc 2>&1 \
// RUN:   | FileCheck %s --check-prefix=BAD

// CHECK-DAG: "name":"ScanServer::start"
// CHECK-DAG: "name":"Depscan Request"
// CHECK-DAG: "name":"UnifiedOnDiskCache::open"
// CHECK-DAG: "name":"UnifiedOnDiskCache::close"

// BAD: invalid -ftime-trace-granularity value 'abc'

int main(void) { return 0; }
