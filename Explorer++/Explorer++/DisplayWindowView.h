// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ViewBase.h"
#include <boost/signals2.hpp>
#include <wil/com.h>
#include <wil/resource.h>
#include <gdiplus.h>
#include <functional>
#include <optional>
#include <vector>

struct Config;
class DisplayWindowViewDelegate;

class DisplayWindowView : public ViewBase
{
public:
	enum class ResizeDimension
	{
		Width,
		Height
	};

	using ResizeRequestedCallback = std::function<void(ResizeDimension dimension, int updatedSize)>;

	DisplayWindowView(ViewBase *parent, const Config *config);
	DisplayWindowView(HWND parent, const Config *config);
	~DisplayWindowView();

	void SetDelegate(DisplayWindowViewDelegate *delegate);

	void SetFolderIconIndex(int iconIndex);
	void BufferText(const std::wstring &text);
	void ClearBuffer();
	void SetThumbnail(const std::wstring &filePath);
	void ClearThumbnail();

	void SetResizeRequestedCallback(ResizeRequestedCallback callback);

private:
	static inline const Gdiplus::Color BORDER_COLOUR{ 128, 128, 128 };

	static constexpr wchar_t CLASS_NAME[] = L"Explorer++DisplayWindowClass";

	struct ThumbnailEntry
	{
		void *pdw;
		BOOL bCancelled;
	};

	static HWND CreateDisplayWindow(HWND parent);
	static ATOM RegisterDisplayWindowClass();

	DisplayWindowView(HWND parent, ViewBase *parentView, const Config *config);

	LRESULT CALLBACK WndProc(HWND displayWindow, UINT msg, WPARAM wParam, LPARAM lParam);

	LONG OnMouseMove(LPARAM lParam);
	void OnLButtonDown(LPARAM lParam);
	void OnShowContextMenu(const POINT &ptScreen);
	void PaintText(HDC, unsigned int);
	void TransparentTextOut(HDC hdc, const TCHAR *text, RECT *prcText);
	void DrawThumbnail(HDC hdcMem);

	void Draw(HDC hdc, RECT *rc, RECT *updateRect);
	void DrawBackground(HDC hdcMem, RECT *rc);

	void ExtractThumbnailImage();
	static DWORD WINAPI ThreadExtractThumbnailImage(LPVOID lpParameter);
	void ExtractThumbnailImageInternal(ThumbnailEntry *pte);
	void CancelThumbnailExtraction();

	void InvalidateWindow();
	void OnFontConfigChanged();

	DisplayWindowViewDelegate *m_delegate = nullptr;
	const Config *const m_config;

	std::vector<boost::signals2::scoped_connection> m_connections;

	wil::com_ptr_nothrow<IImageList> m_systemImageList;
	int m_folderIconWidth;
	int m_folderIconHeight;
	std::optional<int> m_folderIconIndex;
	int m_defaultFolderIconIndex;

	wil::unique_hfont m_font;

	/* Text drawing attributes. */
	unsigned int m_LineSpacing;
	unsigned int m_LeftIndent;

	/* Text buffers (for internal redrawing operations). */
	std::vector<std::wstring> m_lines;
	std::wstring m_thumbnailImageFile;
	BOOL m_bSizing;

	int m_iImageWidth;
	int m_iImageHeight;

	/* Thumbnails. */
	CRITICAL_SECTION m_csDWThumbnails;
	HBITMAP m_hbmThumbnail;
	BOOL m_bShowThumbnail;
	BOOL m_bThumbnailExtracted;
	BOOL m_bThumbnailExtractionFailed;
	std::vector<ThumbnailEntry> m_thumbnailEntries;

	int m_xColumnFinal;

	ResizeRequestedCallback m_resizeRequestedCallback;
};
