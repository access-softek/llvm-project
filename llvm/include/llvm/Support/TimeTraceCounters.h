//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// A time trace scope that also records how many page faults and how much CPU
/// time the process spent inside it.
///
/// A scope's duration alone does not say whether it was busy on the CPU, in
/// the kernel or faulting in mapped pages. TimeTraceCountersScope reads the
/// process counters when it begins and ends and, right before its end, adds
/// an instant event "<Name>::counters" to the trace, inside the scope. Its
/// detail is a list of `key=value` pairs, separated by spaces:
///
/// - `faults`: page faults inside the scope; on Windows soft and hard
///   together, elsewhere only the minor ones;
/// - `major_faults`: faults that read from disk (not on Windows);
/// - `user_us`, `kernel_us`: CPU time in user and kernel mode. On Windows the
///   system updates them once per clock tick (about 15.6 ms), so they are
///   exact only over many runs;
/// - `cycles`: CPU cycles of the current thread (Windows only), exact at any
///   duration;
/// - the same keys with a `_total` suffix: the totals since the process (for
///   `cycles`, the thread) started, when the scope ends.
///
/// The counters other than `cycles` are for the whole process, every thread
/// included.
///
//===----------------------------------------------------------------------===//

#ifndef LLVM_SUPPORT_TIMETRACECOUNTERS_H
#define LLVM_SUPPORT_TIMETRACECOUNTERS_H

#include "llvm/ADT/StringRef.h"
#include "llvm/Support/Compiler.h"
#include "llvm/Support/TimeProfiler.h"
#include <cstdint>
#include <string>

namespace llvm {

/// Counters of the current process since it started; Cycles is the current
/// thread's.
struct ProcessCounters {
  uint64_t Faults = 0;
  uint64_t MajorFaults = 0;
  uint64_t UserUs = 0;
  uint64_t KernelUs = 0;
  uint64_t Cycles = 0;

  /// The counters now; all zero where the host cannot read them.
  LLVM_ABI static ProcessCounters now();
};

/// A TimeTraceScope that adds the process counters spent inside it as the
/// instant event "<Name>::counters". When the profiler is off, it reads no
/// counters.
class TimeTraceCountersScope {
public:
  TimeTraceCountersScope(const TimeTraceCountersScope &) = delete;
  TimeTraceCountersScope &operator=(const TimeTraceCountersScope &) = delete;

  LLVM_ABI explicit TimeTraceCountersScope(StringRef Name,
                                           StringRef Detail = StringRef());
  LLVM_ABI TimeTraceCountersScope(StringRef Name,
                                  function_ref<std::string()> Detail);
  LLVM_ABI ~TimeTraceCountersScope();

private:
  // Declared first, so it ends after the destructor adds the counters.
  TimeTraceScope Scope;
  bool Enabled;
  std::string Name;
  ProcessCounters Begin;
};

} // namespace llvm

#endif // LLVM_SUPPORT_TIMETRACECOUNTERS_H
