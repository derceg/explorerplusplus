// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

class PidlAbsolute;

class ShellLinkResolver
{
public:
	virtual ~ShellLinkResolver() = default;

	virtual HRESULT MaybeGetLinkTarget(const PidlAbsolute &pidl,
		PidlAbsolute &targetPidl) const = 0;
};
