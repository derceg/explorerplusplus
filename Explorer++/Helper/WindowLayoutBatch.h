// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include <optional>
#include <unordered_map>

class WindowLayoutBatch
{
public:
	void SetBounds(HWND hwnd, const RECT &bounds);
	void SetVisible(HWND hwnd, bool visible);
	void PlaceOrHide(HWND hwnd, const std::optional<RECT> &bounds);

	void Apply();

private:
	struct WindowChange
	{
		std::optional<RECT> bounds;
		std::optional<bool> visible;
	};

	std::unordered_map<HWND, WindowChange> m_changes;
};
