#pragma once
// Syntax-check stub for Linux (NOT part of the shipped DLL).
// On MSVC the real Windows SDK wincodec.h is used by icon_cache.h.
// For the Linux stub-check, stubcheck/windows.h already provides the
// minimal WIC surface (IWICImagingFactory, GUIDs, ...), so this header
// only needs to exist so `#include <wincodec.h>` resolves.
