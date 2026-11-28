// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include <string>

class DisplayWindowViewDelegate
{
public:
	virtual ~DisplayWindowViewDelegate() = default;

	virtual void OnThumbnailImageClicked(const std::wstring &filePath) = 0;
	virtual void OnShowIconContextMenu(const POINT &ptScreen) = 0;
	virtual void OnShowBackgroundContextMenu(const POINT &ptScreen) = 0;
};
