#pragma once

// Minimal subset for Linux port harness.
// Upstream generates flags.h during the Android build; we provide a stable stub.
#ifndef MAGISK_DEBUG
#define MAGISK_DEBUG 0
#endif
