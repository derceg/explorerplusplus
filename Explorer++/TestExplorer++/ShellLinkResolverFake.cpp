// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ShellLinkResolverFake.h"

HRESULT ShellLinkResolverFake::MaybeGetLinkTarget(const PidlAbsolute &pidl,
	PidlAbsolute &targetPidl) const
{
	UNREFERENCED_PARAMETER(pidl);
	UNREFERENCED_PARAMETER(targetPidl);

	return E_FAIL;
}
