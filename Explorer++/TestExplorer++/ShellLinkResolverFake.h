// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellLinkResolver.h"

class ShellLinkResolverFake : public ShellLinkResolver
{
public:
	// ShellLinkResolver
	HRESULT MaybeGetLinkTarget(const PidlAbsolute &pidl, PidlAbsolute &targetPidl) const override;
};
