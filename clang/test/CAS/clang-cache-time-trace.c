// Check -ftime-trace with clang-cache: one trace per compile is written next to
// the output, on a cache miss, on a hit and when caching is disabled.

// REQUIRES: ondisk_cas

// RUN: rm -rf %t && mkdir -p %t/miss %t/hit %t/uncached

// RUN: env LLVM_CACHE_CAS_PATH=%t/cas %clang-cache %clang \
// RUN:   -ftime-trace -ftime-trace-granularity=0 \
// RUN:   -c %s -o %t/miss/main.o -Xclang -Rcompile-job-cache 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CACHE-MISS
// RUN: FileCheck %s --check-prefix=TRACE --input-file=%t/miss/main.json

// RUN: env LLVM_CACHE_CAS_PATH=%t/cas %clang-cache %clang \
// RUN:   -ftime-trace -ftime-trace-granularity=0 \
// RUN:   -c %s -o %t/hit/main.o -Xclang -Rcompile-job-cache 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CACHE-HIT
// RUN: FileCheck %s --check-prefixes=TRACE,TRACE-HIT --input-file=%t/hit/main.json

// RUN: env LLVM_CACHE_CAS_PATH=%t/cas %clang-cache %clang \
// RUN:   -ftime-trace -ftime-trace-granularity=0 \
// RUN:   -fmodules -fmodules-cache-path=%t/modules \
// RUN:   -c %s -o %t/uncached/main.o 2>&1 \
// RUN:   | FileCheck %s --check-prefix=UNCACHED
// RUN: FileCheck %s --check-prefix=TRACE-UNCACHED \
// RUN:   --implicit-check-not=cc1depscan_main --input-file=%t/uncached/main.json

// CACHE-MISS: remark: compile job cache miss
// CACHE-HIT: remark: compile job cache hit
// UNCACHED: warning: caching disabled because -fmodules is enabled

// TRACE-DAG: "name":"shouldCacheInvocation"
// TRACE-DAG: "name":"Driver::BuildCompilation"
// TRACE-DAG: "name":"cc1depscan_main"
// TRACE-DAG: "name":"Backend Key Query"
// TRACE-HIT-DAG: "name":"Backend Load Artifacts"

// cc1 closes the CAS after the lookup.
// TRACE: "name":"CompileJobCache::tryReplayCachedResult"
// TRACE: "name":"UnifiedOnDiskCache::close"

// TRACE-UNCACHED-DAG: "name":"shouldCacheInvocation"
// TRACE-UNCACHED-DAG: "name":"Driver::BuildCompilation"
// TRACE-UNCACHED-DAG: "name":"Frontend"

int main(void) { return 0; }
