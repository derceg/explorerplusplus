// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

/*
 * Creates and manages a 'display window'. This window
 * can be used to show various information (e.g. file
 * information) and is drawn with a gradient background.
 *
 * Icon:
 * The icon passed in when this class is created will be
 * drawn at 48x48 pixels. To avoid drawing issues, the
 * icon itself should be 48x48 pixels.
 *
 * Text drawing:
 * Text will be drawn in columns. Text height (and width)
 * is calculated, and once a particular column is full,
 * text will be placed in the next column.
 */

#include "stdafx.h"
#include "DisplayWindowView.h"
#include "Config.h"
#include "DisplayWindowViewDelegate.h"
#include "PopupMenuView.h"
#include "../Helper/WindowHelper.h"
#include "../Helper/WindowSubclass.h"

/* Defines how close the text can get to the bottom
of the display window before it is moved into the
next column. */
#define TEXT_VERTICAL_THRESHOLD 10

/* Defines the horizontal spacing between text columns. */
#define TEXT_COLUMN_SPACING 50

#define MAIN_ICON_LEFT 20
#define MAIN_ICON_TOP 20

/* Defines the position of thumbnails
for image files. The y-coordinate of
the image origin, but the x-coordinate
can float. */
#define THUMB_IMAGE_TOP 10

/* Determines how much spacing there is
at the top and bottom of the thumbnail. */
#define THUMB_HEIGHT_DELTA 20

DisplayWindowView::DisplayWindowView(ViewBase *parent, const Config *config) :
	DisplayWindowView(parent->GetHWND(), parent, config)
{
}

DisplayWindowView::DisplayWindowView(HWND parent, const Config *config) :
	DisplayWindowView(parent, nullptr, config)
{
}

DisplayWindowView::DisplayWindowView(HWND parent, ViewBase *parentView, const Config *config) :
	ViewBase(CreateDisplayWindow(parent), parentView),
	m_config(config),
	m_font(CreateFontIndirect(&m_config->displayWindowFont.get()))
{
	m_LineSpacing = 20;
	m_LeftIndent = 80;

	m_bSizing = FALSE;
	m_hbmThumbnail = nullptr;
	m_bShowThumbnail = FALSE;
	m_bThumbnailExtracted = FALSE;
	m_bThumbnailExtractionFailed = FALSE;

	InitializeCriticalSection(&m_csDWThumbnails);

	AddSubclass(std::make_unique<WindowSubclass>(GetHWND(),
		std::bind_front(&DisplayWindowView::WndProc, this)));

	m_connections.push_back(m_config->displayWindowCentreColor.addObserver(
		std::bind(&DisplayWindowView::InvalidateWindow, this)));
	m_connections.push_back(m_config->displayWindowSurroundColor.addObserver(
		std::bind(&DisplayWindowView::InvalidateWindow, this)));
	m_connections.push_back(m_config->displayWindowFont.addObserver(
		std::bind(&DisplayWindowView::OnFontConfigChanged, this)));
	m_connections.push_back(m_config->displayWindowTextColor.addObserver(
		std::bind(&DisplayWindowView::InvalidateWindow, this)));
	m_connections.push_back(m_config->displayWindowVertical.addObserver(
		std::bind(&DisplayWindowView::InvalidateWindow, this)));

	FAIL_FAST_IF_FAILED(GetDefaultFolderIconIndex(m_defaultFolderIconIndex));

	FAIL_FAST_IF_FAILED(SHGetImageList(SHIL_EXTRALARGE, IID_PPV_ARGS(&m_systemImageList)));
	FAIL_FAST_IF_FAILED(m_systemImageList->GetIconSize(&m_folderIconWidth, &m_folderIconHeight));
}

DisplayWindowView::~DisplayWindowView()
{
	DeleteCriticalSection(&m_csDWThumbnails);
}

HWND DisplayWindowView::CreateDisplayWindow(HWND parent)
{
	static bool classRegistered = false;

	if (!classRegistered)
	{
		auto res = RegisterDisplayWindowClass();
		CHECK(res);

		classRegistered = true;
	}

	HWND displayWindow = CreateWindow(CLASS_NAME, L"", WS_VISIBLE | WS_CHILD | WS_CLIPSIBLINGS, 0,
		0, 0, 0, parent, nullptr, GetModuleHandle(nullptr), nullptr);
	CHECK(displayWindow);

	return displayWindow;
}

ATOM DisplayWindowView::RegisterDisplayWindowClass()
{
	WNDCLASS windowClass = {};
	windowClass.style = CS_HREDRAW | CS_VREDRAW;
	windowClass.lpfnWndProc = DefWindowProc;
	windowClass.cbClsExtra = 0;
	windowClass.cbWndExtra = 0;
	windowClass.hInstance = GetModuleHandle(nullptr);
	windowClass.hIcon = nullptr;
	windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
	windowClass.hbrBackground = nullptr;
	windowClass.lpszMenuName = nullptr;
	windowClass.lpszClassName = CLASS_NAME;
	return RegisterClass(&windowClass);
}

void DisplayWindowView::SetDelegate(DisplayWindowViewDelegate *delegate)
{
	m_delegate = delegate;
}

void DisplayWindowView::SetFolderIconIndex(int iconIndex)
{
	m_folderIconIndex = iconIndex;

	InvalidateWindow();
}

void DisplayWindowView::BufferText(const std::wstring &text)
{
	m_lines.push_back(text);

	InvalidateWindow();
}

void DisplayWindowView::ClearBuffer()
{
	m_lines.clear();

	InvalidateWindow();
}

void DisplayWindowView::SetThumbnail(const std::wstring &filePath)
{
	m_bShowThumbnail = true;

	CancelThumbnailExtraction();

	if (m_hbmThumbnail)
	{
		DeleteObject(m_hbmThumbnail);
	}

	m_iImageWidth = 0;
	m_iImageHeight = 0;
	m_bThumbnailExtracted = FALSE;
	m_bThumbnailExtractionFailed = FALSE;
	m_thumbnailImageFile = filePath;

	InvalidateWindow();
}

void DisplayWindowView::ClearThumbnail()
{
	m_bShowThumbnail = false;

	InvalidateWindow();
}

LRESULT DisplayWindowView::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_LBUTTONUP:
		m_bSizing = FALSE;
		ReleaseCapture();
		break;

	case WM_MOUSEMOVE:
		return OnMouseMove(lParam);

	case WM_LBUTTONDOWN:
		OnLButtonDown(lParam);
		break;

	case WM_CONTEXTMENU:
		OnShowContextMenu({ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) });
		break;

	case WM_ERASEBKGND:
		return 1;

	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC hdc;
		RECT updateRect;
		RECT rc;

		GetUpdateRect(hwnd, &updateRect, FALSE);
		GetClientRect(hwnd, &rc);

		hdc = BeginPaint(hwnd, &ps);

		Draw(hdc, &rc, &updateRect);

		EndPaint(hwnd, &ps);
	}
	break;
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void DisplayWindowView::InvalidateWindow()
{
	RedrawWindow(GetHWND(), nullptr, nullptr, RDW_INVALIDATE);
}

void DisplayWindowView::OnFontConfigChanged()
{
	m_font.reset(CreateFontIndirect(&m_config->displayWindowFont.get()));
	InvalidateWindow();
}

void DisplayWindowView::Draw(HDC hdc, RECT *rc, RECT *updateRect)
{
	HDC hdcMem = CreateCompatibleDC(hdc);
	HBITMAP hBitmap = CreateCompatibleBitmap(hdc, rc->right - rc->left, rc->bottom - rc->top);
	HGDIOBJ hOriginalObject = SelectObject(hdcMem, hBitmap);

	DrawBackground(hdcMem, rc);

	PaintText(hdcMem, m_LeftIndent);

	int folderIconIndex = m_folderIconIndex ? *m_folderIconIndex : m_defaultFolderIconIndex;
	auto res = ImageList_Draw(reinterpret_cast<HIMAGELIST>(m_systemImageList.get()),
		folderIconIndex, hdcMem, MAIN_ICON_LEFT, MAIN_ICON_TOP, ILD_TRANSPARENT);
	DCHECK(res);

	if (m_bShowThumbnail)
	{
		DrawThumbnail(hdcMem);
	}

	BitBlt(hdc, updateRect->left, updateRect->top, rc->right, rc->bottom, hdcMem, updateRect->left,
		updateRect->top, SRCCOPY);

	SelectObject(hdcMem, hOriginalObject);
	DeleteObject(hBitmap);
	DeleteDC(hdcMem);
}

void DisplayWindowView::DrawBackground(HDC hdcMem, RECT *rc)
{
	Gdiplus::Graphics graphics(hdcMem);

	Gdiplus::Rect displayRect(0, 0, rc->right - rc->left, rc->bottom - rc->top);

	Gdiplus::GraphicsPath path;
	path.AddRectangle(displayRect);
	Gdiplus::PathGradientBrush pgb(&path);
	pgb.SetCenterPoint(Gdiplus::Point(0, 0));

	Gdiplus::Color centreColor;
	centreColor.SetFromCOLORREF(m_config->displayWindowCentreColor.get());
	pgb.SetCenterColor(centreColor);

	Gdiplus::Color surroundColor;
	surroundColor.SetFromCOLORREF(m_config->displayWindowSurroundColor.get());
	INT count = 1;
	pgb.SetSurroundColors(&surroundColor, &count);
	graphics.FillRectangle(&pgb, displayRect);

	/* This draws a separator line across the top edge of the window,
	so that it is visually separated from other windows. */
	Gdiplus::Pen newPen(BORDER_COLOUR, 1);

	if (m_config->displayWindowVertical.get())
	{
		graphics.DrawLine(&newPen, 0, 0, 0, rc->bottom);
	}
	else
	{
		graphics.DrawLine(&newPen, 0, 0, rc->right, 0);
	}
}

void DisplayWindowView::DrawThumbnail(HDC hdcMem)
{
	if (!m_bThumbnailExtracted)
	{
		ExtractThumbnailImage();
	}
	else
	{
		if (!m_bThumbnailExtractionFailed)
		{
			RECT rc;
			GetClientRect(GetHWND(), &rc);

			HDC hdcSrc = CreateCompatibleDC(hdcMem);
			auto hBitmapOld = (HBITMAP) SelectObject(hdcSrc, m_hbmThumbnail);

			BitBlt(hdcMem, m_xColumnFinal, THUMB_IMAGE_TOP, GetRectWidth(&rc) - m_xColumnFinal,
				GetRectHeight(&rc) - THUMB_HEIGHT_DELTA, hdcSrc, 0, 0, SRCCOPY);

			SelectObject(hdcSrc, hBitmapOld);
			DeleteDC(hdcSrc);
		}
	}
}

void DisplayWindowView::ExtractThumbnailImage()
{
	ThumbnailEntry te;

	te.pdw = (void *) this;
	te.bCancelled = FALSE;
	m_thumbnailEntries.push_back(te);

	HANDLE hThread = CreateThread(nullptr, 0, ThreadExtractThumbnailImage,
		(LPVOID) &m_thumbnailEntries.back(), 0, nullptr);
	CloseHandle(hThread);
}

DWORD WINAPI DisplayWindowView::ThreadExtractThumbnailImage(LPVOID lpParameter)
{
	DisplayWindowView *pdw = nullptr;

	pdw = (DisplayWindowView *) ((ThumbnailEntry *) lpParameter)->pdw;

	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);

	pdw->ExtractThumbnailImageInternal((ThumbnailEntry *) lpParameter);

	/* TODO: Erase the item. */
	// g_ThumbnailEntries.erase();

	CoUninitialize();

	return 0;
}

void DisplayWindowView::ExtractThumbnailImageInternal(ThumbnailEntry *pte)
{
	IExtractImage *pExtractImage = nullptr;
	IShellFolder *pShellFolder = nullptr;
	PIDLIST_ABSOLUTE pidlParent = nullptr;
	PIDLIST_ABSOLUTE pidlFull = nullptr;
	PITEMID_CHILD pridl = nullptr;
	HBITMAP hBitmap;
	BITMAP bm;
	RECT rc;
	SIZE size;
	TCHAR szImage[MAX_PATH];
	DWORD dwPriority;
	DWORD dwFlags;
	HRESULT hr;

	m_bThumbnailExtracted = TRUE;
	m_bThumbnailExtractionFailed = TRUE;

	hr = SHParseDisplayName(m_thumbnailImageFile.c_str(), nullptr, &pidlFull, 0, nullptr);

	if (SUCCEEDED(hr))
	{
		pidlParent = ILCloneFull(pidlFull);
		ILRemoveLastID(pidlParent);

		pridl = ILCloneChild(ILFindLastID(pidlFull));

		hr = SHBindToObject(nullptr, pidlParent, nullptr, IID_PPV_ARGS(&pShellFolder));

		if (SUCCEEDED(hr))
		{
			hr = GetUIObjectOf(pShellFolder, nullptr, 1, &pridl, IID_PPV_ARGS(&pExtractImage));

			if (SUCCEEDED(hr))
			{
				GetClientRect(GetHWND(), &rc);

				/* First, query the thumbnail so that its actual aspect
				ratio can be calculated. */
				dwFlags = IEIFLAG_OFFLINE | IEIFLAG_QUALITY | IEIFLAG_ORIGSIZE;
				size.cx = GetRectHeight(&rc) - THUMB_HEIGHT_DELTA;
				size.cy = GetRectHeight(&rc) - THUMB_HEIGHT_DELTA;

				hr = pExtractImage->GetLocation(szImage, std::size(szImage), &dwPriority, &size, 32,
					&dwFlags);

				if (SUCCEEDED(hr))
				{
					hr = pExtractImage->Extract(&hBitmap);

					if (SUCCEEDED(hr))
					{
						/* Get bitmap information (including height and width). */
						GetObject(hBitmap, sizeof(BITMAP), &bm);

						/* Delete the original bitmap. */
						DeleteObject(hBitmap);

						/* ...now query the thumbnail again, this time adjusting
						the width of the suggested area based on the actual aspect
						ratio. */
						dwFlags =
							IEIFLAG_OFFLINE | IEIFLAG_QUALITY | IEIFLAG_ASPECT | IEIFLAG_ORIGSIZE;
						size.cy = GetRectHeight(&rc) - THUMB_HEIGHT_DELTA;
						size.cx = (LONG) ((double) size.cy
							* ((double) bm.bmWidth / (double) bm.bmHeight));
						m_iImageWidth = size.cx;
						m_iImageHeight = size.cy;
						pExtractImage->GetLocation(szImage, std::size(szImage), &dwPriority, &size,
							32, &dwFlags);
						hr = pExtractImage->Extract(&m_hbmThumbnail);

						if (SUCCEEDED(hr))
						{
							/* Check first if we've been cancelled. This might happen,
							for example, if another file is selected while the current
							thumbnail is been found. */
							EnterCriticalSection(&m_csDWThumbnails);

							if (!pte->bCancelled)
							{
								m_bThumbnailExtractionFailed = FALSE;
								InvalidateRect(GetHWND(), nullptr, FALSE);
							}

							LeaveCriticalSection(&m_csDWThumbnails);
						}
						else
						{
							m_bThumbnailExtractionFailed = TRUE;
							m_hbmThumbnail = nullptr;
						}
					}
				}

				pExtractImage->Release();
			}

			pShellFolder->Release();
		}

		CoTaskMemFree(pidlFull);
		CoTaskMemFree(pidlParent);
		CoTaskMemFree(pridl);
	}
}

void DisplayWindowView::PaintText(HDC hdc, unsigned int x)
{
	RECT rcClient;
	RECT rcText;
	int xCurrent;
	int iTextBottom;
	int iLine = 0;
	int iCurrentColumnWidth = 0;
	unsigned int i = 0;

	/* Needed to get character widths properly. */
	HGDIOBJ hOriginalObject = SelectObject(hdc, m_font.get());

	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, m_config->displayWindowTextColor.get());

	GetClientRect(GetHWND(), &rcClient);
	xCurrent = x;

	/* TODO: Fix. */
	for (i = 0; i < m_lines.size(); i++)
	{
		SIZE stringSize;

		GetTextExtentPoint32(hdc, m_lines.at(i).c_str(), static_cast<int>(std::size(m_lines.at(i))),
			&stringSize);

		iTextBottom = (iLine * stringSize.cy) + m_LineSpacing + stringSize.cy;

		if (abs(iTextBottom - rcClient.bottom) < TEXT_VERTICAL_THRESHOLD)
		{
			xCurrent += iCurrentColumnWidth + TEXT_COLUMN_SPACING;
			iCurrentColumnWidth = 0;
			iLine = 0;
		}

		iCurrentColumnWidth = std::max(iCurrentColumnWidth, static_cast<int>(stringSize.cx));

		rcText.left = xCurrent;
		rcText.top = (iLine * stringSize.cy) + m_LineSpacing;
		rcText.right = rcText.left + stringSize.cx;
		rcText.bottom = rcText.top + stringSize.cy;
		TransparentTextOut(hdc, m_lines.at(i).c_str(), &rcText);

		iLine++;
	}

	/* Needed for thumbnail image. */
	xCurrent += iCurrentColumnWidth + TEXT_COLUMN_SPACING;
	m_xColumnFinal = xCurrent;

	SelectObject(hdc, hOriginalObject);
}

void DisplayWindowView::TransparentTextOut(HDC hdc, const TCHAR *text, RECT *prcText)
{
	DrawText(hdc, text, lstrlen(text), prcText, DT_LEFT | DT_NOPREFIX);
}

LONG DisplayWindowView::OnMouseMove(LPARAM lParam)
{
	POINT cursorPos;
	static POINT prevCursorPos;
	RECT rc;
	RECT rc2;

	cursorPos.x = GET_X_LPARAM(lParam);
	cursorPos.y = GET_Y_LPARAM(lParam);

	GetClientRect(GetHWND(), &rc);

	GetClientRect(GetParent(GetHWND()), &rc2);

	if (m_bSizing)
	{
		if ((prevCursorPos.x == cursorPos.x) && (prevCursorPos.y == cursorPos.y))
		{
			return 0;
		}

		prevCursorPos.x = cursorPos.x;
		prevCursorPos.y = cursorPos.y;

		ResizeDimension dimension;
		int updatedSize;

		if (m_config->displayWindowVertical.get())
		{
			dimension = ResizeDimension::Width;
			updatedSize = rc.right - cursorPos.x;
		}
		else
		{
			dimension = ResizeDimension::Height;
			updatedSize = rc.bottom - cursorPos.y;
		}

		if (m_resizeRequestedCallback)
		{
			m_resizeRequestedCallback(dimension, updatedSize);
		}
	}

	if ((m_config->displayWindowVertical.get() && cursorPos.x <= (rc.left + 5))
		|| (!m_config->displayWindowVertical.get() && cursorPos.y <= (rc.top + 5)))
	{
		SetCursor(
			LoadCursor(NULL, m_config->displayWindowVertical.get() ? IDC_SIZEWE : IDC_SIZENS));
	}

	/* If there is a thumbnail preview
	for an image been shown, and the
	mouse is over the thumbnail, set the
	mouse pointer to a hand. */
	if (m_bShowThumbnail)
	{
		RECT rcThumbnail;

		SetRect(&rcThumbnail, m_xColumnFinal, THUMB_IMAGE_TOP, m_xColumnFinal + m_iImageWidth,
			THUMB_IMAGE_TOP + m_iImageHeight);

		if (PtInRect(&rcThumbnail, cursorPos))
		{
			SetCursor(LoadCursor(nullptr, IDC_HAND));
		}
	}

	return 1;
}

void DisplayWindowView::OnLButtonDown(LPARAM lParam)
{
	POINT cursorPos;
	RECT rc;

	cursorPos.x = GET_X_LPARAM(lParam);
	cursorPos.y = GET_Y_LPARAM(lParam);

	GetClientRect(GetHWND(), &rc);

	if ((m_config->displayWindowVertical.get() && cursorPos.x <= (rc.left + 5))
		|| (!m_config->displayWindowVertical.get() && cursorPos.y <= (rc.top + 5)))
	{
		SetCursor(
			LoadCursor(NULL, m_config->displayWindowVertical.get() ? IDC_SIZEWE : IDC_SIZENS));
		m_bSizing = TRUE;
		SetFocus(GetHWND());
		SetCapture(GetHWND());
	}

	/* If an image thumbnail was clicked, open
	the image and set the mouse pointer back to
	the regular pointer. */
	if (m_bShowThumbnail && m_delegate)
	{
		RECT rcThumbnail;

		SetRect(&rcThumbnail, m_xColumnFinal, THUMB_IMAGE_TOP, m_xColumnFinal + m_iImageWidth,
			THUMB_IMAGE_TOP + m_iImageHeight);

		if (PtInRect(&rcThumbnail, cursorPos))
		{
			SetCursor(LoadCursor(nullptr, IDC_HAND));
			m_delegate->OnThumbnailImageClicked(m_thumbnailImageFile);
		}
	}
}

void DisplayWindowView::OnShowContextMenu(const POINT &ptScreen)
{
	if (!m_delegate)
	{
		return;
	}

	POINT ptClient = ptScreen;
	auto res = ScreenToClient(GetHWND(), &ptClient);
	CHECK(res);

	RECT rc = { MAIN_ICON_LEFT, MAIN_ICON_TOP, MAIN_ICON_LEFT + m_folderIconWidth,
		MAIN_ICON_TOP + m_folderIconHeight };

	if (PtInRect(&rc, ptClient))
	{
		m_delegate->OnShowIconContextMenu(ptScreen);
	}
	else
	{
		m_delegate->OnShowBackgroundContextMenu(ptScreen);
	}
}

void DisplayWindowView::CancelThumbnailExtraction()
{
	EnterCriticalSection(&m_csDWThumbnails);

	for (auto itr = m_thumbnailEntries.begin(); itr != m_thumbnailEntries.end(); itr++)
	{
		itr->bCancelled = TRUE;
	}

	LeaveCriticalSection(&m_csDWThumbnails);
}

void DisplayWindowView::SetResizeRequestedCallback(ResizeRequestedCallback callback)
{
	m_resizeRequestedCallback = callback;
}
