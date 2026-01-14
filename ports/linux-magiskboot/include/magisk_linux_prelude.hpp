#pragma once

// Ensure GNU extensions like memmem() are declared.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif

// Provide __printflike used throughout Magisk's base.hpp
#ifndef __printflike
#define __printflike(fmt_idx, first_vararg) __attribute__((format(printf, fmt_idx, first_vararg)))
#endif

// base.hpp relies on these but doesn't include them itself in this environment.
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>   // std::strlen, std::memcpy, std::memset, std::strerror
#include <string.h>  // memmem() (GNU)
#include <memory>    // std::unique_ptr
