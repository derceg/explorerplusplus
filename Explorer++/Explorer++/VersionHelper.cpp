// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "VersionHelper.h"
#include "Version.h"

namespace VersionHelper
{

const Version &GetVersion()
{
	static Version version{ MAJOR_VERSION, MINOR_VERSION, MICRO_VERSION, BUILD_VERSION };
	return version;
}

std::wstring GetBuildDate()
{
#ifdef BUILD_DATE
	return BUILD_DATE;
#else
	return L"Unknown";
#endif
}

ReleaseChannel GetReleaseChannel()
{
#if defined(RELEASE_CHANNEL_STABLE)
	return ReleaseChannel::Stable;
#elif defined(RELEASE_CHANNEL_BETA)
	return ReleaseChannel::Beta;
#elif defined(RELEASE_CHANNEL_DEV)
	return ReleaseChannel::Dev;
#else
	#error Unknown release channel
#endif
}

Platform GetPlatform()
{
#if defined(BUILD_WIN32)
	return Platform::x86;
#elif defined(BUILD_WIN64)
	return Platform::x64;
#elif defined(BUILD_ARM64)
	return Platform::Arm64;
#else
	#error "Unknown target platform"
#endif
}

}
