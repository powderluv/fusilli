// Copyright 2025 Advanced Micro Devices, Inc.
//
// Licensed under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

//===----------------------------------------------------------------------===//
//
// This file contains utilities for finding required external programs at
// runtime.
//
//===----------------------------------------------------------------------===//

#ifndef FUSILLI_SUPPORT_EXTERNAL_TOOLS_H
#define FUSILLI_SUPPORT_EXTERNAL_TOOLS_H

#include "fusilli/support/python_utils.h"
#include "fusilli/support/target_platform.h"
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

#if !defined(FUSILLI_PLATFORM_WINDOWS)
#include <dlfcn.h>
#endif

namespace fusilli {

#if !defined(FUSILLI_PLATFORM_WINDOWS)
inline std::optional<std::string> findToolNearCurrentModule(
    const char *toolName) {
  Dl_info info;
  if (dladdr(reinterpret_cast<const void *>(&findToolNearCurrentModule),
             &info) == 0 ||
      info.dli_fname == nullptr || info.dli_fname[0] == '\0') {
    return std::nullopt;
  }

  std::error_code ec;
  const auto moduleDir = std::filesystem::weakly_canonical(
      std::filesystem::path(info.dli_fname).parent_path(), ec);
  if (ec)
    return std::nullopt;

  const std::filesystem::path candidates[] = {
      moduleDir / "../../../bin" / toolName,
      moduleDir / "../../bin" / toolName,
      moduleDir / "../bin" / toolName,
      moduleDir / toolName,
  };

  for (const auto &candidate : candidates) {
    const auto resolved = std::filesystem::weakly_canonical(candidate, ec);
    if (!ec && std::filesystem::is_regular_file(resolved))
      return resolved.string();
    ec.clear();
  }

  return std::nullopt;
}
#endif

inline std::string getIreeCompilePath() {
  // Check environment variable (always takes priority).
  const char *envPath = std::getenv("FUSILLI_EXTERNAL_IREE_COMPILE");
  if (envPath && envPath[0] != '\0') {
    return std::string(envPath);
  }

#if defined(FUSILLI_DEFAULT_IREE_COMPILE)
  // Use path baked in at CMake configure time.
  return std::string(FUSILLI_DEFAULT_IREE_COMPILE);
#endif

#if !defined(FUSILLI_PLATFORM_WINDOWS)
  if (auto toolPath = findToolNearCurrentModule("iree-compile"))
    return *toolPath;
#endif

  // Let the shell search for it.
  return std::string("iree-compile");
}

inline std::string getRocmAgentEnumeratorPath() {
  // Check environment variable.
  const char *envPath = std::getenv("FUSILLI_EXTERNAL_ROCM_AGENT_ENUMERATOR");
  if (envPath && envPath[0] != '\0') {
    return std::string(envPath);
  }

#if defined(FUSILLI_DEFAULT_ROCM_AGENT_ENUMERATOR)
  return std::string(FUSILLI_DEFAULT_ROCM_AGENT_ENUMERATOR);
#endif

#if !defined(FUSILLI_PLATFORM_WINDOWS)
  if (auto toolPath = findToolNearCurrentModule("rocm_agent_enumerator"))
    return *toolPath;
#endif

// Let shell search for it.
#if defined(FUSILLI_PLATFORM_WINDOWS)
  return std::string("rocm-sdk targets");
#else
  return std::string("rocm_agent_enumerator");
#endif
}

inline std::string getAmdSmiPath() {
  // Check environment variable.
  const char *envPath = std::getenv("FUSILLI_EXTERNAL_AMD_SMI");
  if (envPath && envPath[0] != '\0') {
    return std::string(envPath);
  }

#if defined(FUSILLI_DEFAULT_AMD_SMI)
  return std::string(FUSILLI_DEFAULT_AMD_SMI);
#endif

#if !defined(FUSILLI_PLATFORM_WINDOWS)
  if (auto toolPath = findToolNearCurrentModule("amd-smi"))
    return *toolPath;
#endif

  // Let shell search for it.
  return std::string("amd-smi");
}

inline std::string getIreeCompilerLibPath() {
  // Check environment variable (always takes priority).
  const char *envPath = std::getenv("FUSILLI_EXTERNAL_IREE_COMPILER_LIB");
  if (envPath && envPath[0] != '\0') {
    return std::string(envPath);
  }

#if defined(FUSILLI_DEFAULT_IREE_COMPILER_LIB)
  // Use path baked in at CMake configure time via -DIREE_COMPILER_LIB.
  return std::string(FUSILLI_DEFAULT_IREE_COMPILER_LIB);
#endif

  // Try to find libIREECompiler.so in Python site-packages.
  auto libPath = findIreeCompilerLib();
  if (libPath.has_value()) {
    return *libPath;
  }

  // Fallback: let the system search for it (may be in LD_LIBRARY_PATH).
#if defined(FUSILLI_PLATFORM_WINDOWS)
  return std::string("IREECompiler.dll");
#elif defined(FUSILLI_PLATFORM_DARWIN)
  return std::string("libIREECompiler.dylib");
#else
  return std::string("libIREECompiler.so");
#endif
}

} // namespace fusilli

#endif // FUSILLI_SUPPORT_EXTERNAL_TOOLS_H
