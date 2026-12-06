//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// Reads the process counters for TimeTraceCountersScope: page faults and CPU
/// time, through GetProcessMemoryInfo, GetProcessTimes and
/// QueryThreadCycleTime on Windows and getrusage elsewhere.
///
//===----------------------------------------------------------------------===//

#include "llvm/Support/TimeTraceCounters.h"
#include "llvm/Support/raw_ostream.h"

#ifdef _WIN32
#include "llvm/Support/Windows/WindowsSupport.h"
#include <psapi.h>
#else
#include <sys/resource.h>
#include <sys/time.h>
#endif

using namespace llvm;

#ifdef _WIN32
// A FILETIME counts 100 ns units.
static uint64_t fileTimeToUs(const FILETIME &Time) {
  ULARGE_INTEGER Value;
  Value.LowPart = Time.dwLowDateTime;
  Value.HighPart = Time.dwHighDateTime;
  return Value.QuadPart / 10;
}
#else
static uint64_t timevalToUs(const struct timeval &Time) {
  return uint64_t(Time.tv_sec) * 1000000 + uint64_t(Time.tv_usec);
}
#endif

ProcessCounters ProcessCounters::now() {
  ProcessCounters Result;
#ifdef _WIN32
  HANDLE Process = ::GetCurrentProcess();
  PROCESS_MEMORY_COUNTERS Memory;
  if (::GetProcessMemoryInfo(Process, &Memory, sizeof(Memory)))
    Result.Faults = Memory.PageFaultCount;
  FILETIME Creation, Exit, Kernel, User;
  if (::GetProcessTimes(Process, &Creation, &Exit, &Kernel, &User)) {
    Result.KernelUs = fileTimeToUs(Kernel);
    Result.UserUs = fileTimeToUs(User);
  }
  ULONG64 Cycles;
  if (::QueryThreadCycleTime(::GetCurrentThread(), &Cycles))
    Result.Cycles = Cycles;
#else
  struct rusage Usage;
  if (::getrusage(RUSAGE_SELF, &Usage) == 0) {
    Result.Faults = Usage.ru_minflt;
    Result.MajorFaults = Usage.ru_majflt;
    Result.UserUs = timevalToUs(Usage.ru_utime);
    Result.KernelUs = timevalToUs(Usage.ru_stime);
  }
#endif
  return Result;
}

TimeTraceCountersScope::TimeTraceCountersScope(StringRef Name, StringRef Detail)
    : Scope(Name, Detail), Enabled(timeTraceProfilerEnabled()) {
  if (Enabled) {
    this->Name = (Name + "::counters").str();
    Begin = ProcessCounters::now();
  }
}

TimeTraceCountersScope::TimeTraceCountersScope(
    StringRef Name, function_ref<std::string()> Detail)
    : Scope(Name, Detail), Enabled(timeTraceProfilerEnabled()) {
  if (Enabled) {
    this->Name = (Name + "::counters").str();
    Begin = ProcessCounters::now();
  }
}

TimeTraceCountersScope::~TimeTraceCountersScope() {
  if (!Enabled)
    return;
  ProcessCounters End = ProcessCounters::now();
  timeTraceAddInstantEvent(Name, [&] {
    std::string Detail;
    raw_string_ostream OS(Detail);
    auto Add = [&](StringRef Key, uint64_t BeginValue, uint64_t EndValue) {
      OS << Key << '=' << (EndValue - BeginValue) << ' ' << Key
         << "_total=" << EndValue << ' ';
    };
    Add("faults", Begin.Faults, End.Faults);
#ifdef _WIN32
    Add("cycles", Begin.Cycles, End.Cycles);
#else
    Add("major_faults", Begin.MajorFaults, End.MajorFaults);
#endif
    Add("user_us", Begin.UserUs, End.UserUs);
    Add("kernel_us", Begin.KernelUs, End.KernelUs);
    Detail.pop_back();
    return Detail;
  });
}
