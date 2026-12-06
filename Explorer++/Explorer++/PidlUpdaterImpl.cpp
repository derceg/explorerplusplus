// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "PidlUpdaterImpl.h"
#include "../Helper/Pidl.h"
#include "../Helper/ShellHelper.h"

PidlAbsolute PidlUpdaterImpl::GetUpdatedPidl(const PidlAbsolute &pidl)
{
	PidlAbsolute updatedPidl;
	HRESULT hr = UpdatePidl(pidl.Raw(), updatedPidl);

	if (FAILED(hr))
	{
		return pidl;
	}

	return updatedPidl;
}
