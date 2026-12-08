// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellLinkResolverImpl.h"
#include "../Helper/ShellHelper.h"

HRESULT ShellLinkResolverImpl::MaybeGetLinkTarget(const PidlAbsolute &pidl,
	PidlAbsolute &targetPidl) const
{
	return ::MaybeGetLinkTarget(pidl.Raw(), targetPidl);
}
