// Test that the depscan job passes the -cc1 arguments to the -cc1 job in
// memory when both run in process, and through a response file otherwise.

// Both jobs run in process, so the -cc1 arguments are passed in memory, and
// the response file path is only a file name placeholder.
// RUN: %clang -target x86_64-apple-macos11 -fdepscan=daemon -c \
// RUN:   -x c %s -### 2>&1 |                                   \
// RUN:   FileCheck %s --check-prefix=CHECK-ARGS-VIA-MEMORY

// The depscan job gets the path twice: after -o and as the output of the
// scanned job in -cc1-args. Both, and the @ of the -cc1 job, must be the same
// path.
// CHECK-ARGS-VIA-MEMORY: "-cc1depscan" "-fdepscan=daemon" "-o" "[[RSP:[^"]*-in-memory-0.rsp]]" "-cc1-args" {{.*}} "-o" "[[RSP]]"
// CHECK-ARGS-VIA-MEMORY: "-cc1" "@[[RSP]]"

// The link job makes the jobs run out of process, so the response file is a
// temporary file on disk.
// RUN: %clang -target x86_64-apple-macos11 -fdepscan=daemon \
// RUN:   -x c %s -### 2>&1 |                                \
// RUN:   FileCheck %s --check-prefix=CHECK-ARGS-VIA-FILE    \
// RUN:     --implicit-check-not=-in-memory-

// So does -fno-integrated-cc1 with two jobs.
// RUN: %clang -target x86_64-apple-macos11 -fdepscan=daemon -c \
// RUN:   -fno-integrated-cc1 -x c %s -### 2>&1 |               \
// RUN:   FileCheck %s --check-prefix=CHECK-ARGS-VIA-FILE       \
// RUN:     --implicit-check-not=-in-memory-

// CHECK-ARGS-VIA-FILE: "-cc1depscan" "-fdepscan=daemon" "-o" "[[RSP:[^"]*.rsp]]" "-cc1-args" {{.*}} "-o" "[[RSP]]"
// CHECK-ARGS-VIA-FILE: "-cc1" "@[[RSP]]"

// With two -arch the response files are named like other temporary outputs:
// the architecture in the name.
// RUN: %clang -target x86_64-apple-macos11 -arch x86_64 -arch arm64     \
// RUN:   -fdepscan=daemon -c -x c %s -o %t.o -### 2>&1 |                \
// RUN:   FileCheck %s --check-prefix=CHECK-ARGS-VIA-FILE-MULTIPLE-ARCHS \
// RUN:     --implicit-check-not=-in-memory-

// CHECK-ARGS-VIA-FILE-MULTIPLE-ARCHS: "-cc1depscan" "-fdepscan=daemon" "-o" "[[RSP_X86:[^"]*fdepscan-cc1-args-x86_64.rsp]]" "-cc1-args" {{.*}} "-o" "[[RSP_X86]]"
// CHECK-ARGS-VIA-FILE-MULTIPLE-ARCHS: "-cc1" "@[[RSP_X86]]"
// CHECK-ARGS-VIA-FILE-MULTIPLE-ARCHS: "-cc1depscan" "-fdepscan=daemon" "-o" "[[RSP_ARM:[^"]*fdepscan-cc1-args-arm64.rsp]]" "-cc1-args" {{.*}} "-o" "[[RSP_ARM]]"
// CHECK-ARGS-VIA-FILE-MULTIPLE-ARCHS: "-cc1" "@[[RSP_ARM]]"

// Compile the same file three times with one CAS: twice with the arguments in
// memory, then with -fno-integrated-cc1, through a response file. The first
// compile misses the cache, the other two must hit the same key. The key is
// computed from the -cc1 arguments, so the same key means that the -cc1 job
// gets the same arguments in memory and from the file. The objects must match
// too.
// RUN: rm -rf %t && mkdir -p %t
// RUN: %clang -target x86_64-apple-macos11 -fdepscan=inline -c %s \
// RUN:   -o %t/in-memory-1.o -Xclang -fcas-path -Xclang %t/cas    \
// RUN:   -Rcompile-job-cache 2> %t/in-memory-1.txt
// RUN: %clang -target x86_64-apple-macos11 -fdepscan=inline -c %s \
// RUN:   -o %t/in-memory-2.o -Xclang -fcas-path -Xclang %t/cas    \
// RUN:   -Rcompile-job-cache 2> %t/in-memory-2.txt
// RUN: %clang -target x86_64-apple-macos11 -fdepscan=inline -c %s \
// RUN:   -fno-integrated-cc1                                      \
// RUN:   -o %t/on-disk.o -Xclang -fcas-path -Xclang %t/cas        \
// RUN:   -Rcompile-job-cache 2> %t/on-disk.txt
// RUN: cat %t/in-memory-1.txt %t/in-memory-2.txt %t/on-disk.txt | \
// RUN:   FileCheck %s --check-prefix=CHECK-CACHE
// RUN: diff %t/in-memory-1.o %t/on-disk.o

// CHECK-CACHE: remark: compile job cache miss for '[[KEY:llvmcas://[[:xdigit:]]+]]'
// CHECK-CACHE: remark: compile job cache hit for '[[KEY]]'
// CHECK-CACHE: remark: compile job cache hit for '[[KEY]]'

int f(void) { return 0; }
