// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "DisplayWindow.h"
#include "AppServices.h"
#include "BrowserPane.h"
#include "BrowserWindow.h"
#include "Config.h"
#include "DisplayWindowContextMenu.h"
#include "DisplayWindowView.h"
#include "IconFetcher.h"
#include "MainResource.h"
#include "PopupMenuView.h"
#include "ResourceLoader.h"
#include "ShellBrowser/NavigationEvents.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellBrowserEvents.h"
#include "ShellBrowser/ShellBrowserImpl.h"
#include "ShellItemContextMenuHelper.h"
#include "Tab.h"
#include "TabBar.h"
#include "TabEvents.h"
#include "../Helper/Helper.h"
#include "../Helper/StringHelper.h"

DisplayWindow::DisplayWindow(DisplayWindowView *view, BrowserWindow *browser,
	AppServices *appServices) :
	m_view(view),
	m_browser(browser),
	m_iconFetcher(appServices->GetIconFetcher()),
	m_config(appServices->GetConfig()),
	m_acceleratorManager(appServices->GetAcceleratorManager()),
	m_resourceLoader(appServices->GetResourceLoader())
{
	m_view->SetDelegate(this);

	m_connections.push_back(appServices->GetNavigationEvents()->AddCommittedObserver(
		std::bind(&DisplayWindow::UpdateView, this),
		NavigationEventScope::ForActiveShellBrowser(*m_browser)));

	m_connections.push_back(appServices->GetShellBrowserEvents()->AddItemsChangedObserver(
		std::bind(&DisplayWindow::UpdateView, this),
		ShellBrowserEventScope::ForActiveShellBrowser(*m_browser)));
	m_connections.push_back(appServices->GetShellBrowserEvents()->AddSelectionChangedObserver(
		std::bind(&DisplayWindow::UpdateView, this),
		ShellBrowserEventScope::ForActiveShellBrowser(*m_browser)));
	m_connections.push_back(
		appServices->GetShellBrowserEvents()->AddDirectoryPropertiesChangedObserver(
			std::bind(&DisplayWindow::UpdateView, this),
			ShellBrowserEventScope::ForActiveShellBrowser(*m_browser)));

	m_connections.push_back(appServices->GetTabEvents()->AddSelectedObserver(
		std::bind(&DisplayWindow::UpdateView, this), TabEventScope::ForBrowser(*m_browser)));
}

void DisplayWindow::UpdateView()
{
	auto *shellBrowser =
		m_browser->GetActivePane()->GetTabBar()->GetSelectedTab().GetShellBrowserImpl();

	m_view->ClearBuffer();
	m_view->SetFolderIconIndex(
		m_iconFetcher->GetCachedIconIndexOrDefault(shellBrowser->GetDirectory().Raw()));

	int nSelected = shellBrowser->GetNumSelected();

	if (nSelected == 0)
	{
		UpdateViewForZeroFiles(shellBrowser);
	}
	else if (nSelected == 1)
	{
		UpdateViewForOneFile(shellBrowser);
	}
	else if (nSelected > 1)
	{
		UpdateViewForMultipleFiles(shellBrowser);
	}
}

void DisplayWindow::UpdateViewForZeroFiles(const ShellBrowser *shellBrowser)
{
	m_view->ClearBuffer();
	m_view->ClearThumbnail();

	std::wstring currentDirectory = shellBrowser->GetDirectoryPath();
	const auto &pidlDirectory = shellBrowser->GetDirectory();

	unique_pidl_absolute pidlComputer;
	SHGetFolderLocation(nullptr, CSIDL_DRIVES, nullptr, 0, wil::out_param(pidlComputer));

	if (ArePidlsEquivalent(pidlDirectory.Raw(), pidlComputer.get()))
	{
		TCHAR szDisplay[512];
		DWORD dwSize = std::size(szDisplay);
		GetComputerName(szDisplay, &dwSize);
		m_view->BufferText(szDisplay);

		std::wstring cpuBrand;
		HRESULT hr = GetCPUBrandString(cpuBrand);

		if (SUCCEEDED(hr))
		{
			auto processorTemplate =
				m_resourceLoader->LoadString(IDS_GENERAL_DISPLAY_WINDOW_PROCESSOR);
			StringCchPrintf(szDisplay, std::size(szDisplay), processorTemplate.c_str(),
				cpuBrand.c_str());
			m_view->BufferText(szDisplay);
		}

		MEMORYSTATUSEX memoryStatus = {};
		memoryStatus.dwLength = sizeof(memoryStatus);
		GlobalMemoryStatusEx(&memoryStatus);

		auto memorySizeText = FormatSizeString(memoryStatus.ullTotalPhys);
		auto memoryTemplate = m_resourceLoader->LoadString(IDS_GENERAL_DISPLAY_WINDOW_MEMORY);
		StringCchPrintf(szDisplay, std::size(szDisplay), memoryTemplate.c_str(),
			memorySizeText.c_str());
		m_view->BufferText(szDisplay);
	}
	else
	{
		/* Folder name. */
		std::wstring folderName;
		GetDisplayName(currentDirectory.c_str(), SHGDN_INFOLDER, folderName);
		m_view->BufferText(folderName.c_str());

		/* Folder type. */
		SHFILEINFO shfi;
		SHGetFileInfo(reinterpret_cast<LPCTSTR>(pidlDirectory.Raw()), 0, &shfi, sizeof(shfi),
			SHGFI_PIDL | SHGFI_TYPENAME);
		m_view->BufferText(shfi.szTypeName);
	}
}

void DisplayWindow::UpdateViewForOneFile(const ShellBrowserImpl *shellBrowser)
{
	WIN32_FIND_DATA wfd;
	SHFILEINFO shfi;
	TCHAR szFileDate[256];
	TCHAR szDisplayDate[512];
	int iSelected;

	iSelected = ListView_GetNextItem(shellBrowser->GetListView(), -1, LVNI_SELECTED);

	if (iSelected != -1)
	{
		std::wstring filename = shellBrowser->GetItemName(iSelected);

		/* File name. */
		m_view->BufferText(filename.c_str());

		std::wstring fullItemName = shellBrowser->GetItemFullName(iSelected);

		if (!shellBrowser->InVirtualFolder())
		{
			wfd = shellBrowser->GetItemFileFindData(iSelected);

			DWORD dwAttributes = GetFileAttributes(fullItemName.c_str());

			SHGetFileInfo(fullItemName.c_str(), wfd.dwFileAttributes, &shfi, sizeof(shfi),
				SHGFI_TYPENAME | SHGFI_USEFILEATTRIBUTES);

			m_view->BufferText(shfi.szTypeName);

			CreateFileTimeString(&wfd.ftLastWriteTime, szFileDate, std::size(szFileDate),
				m_config->globalFolderSettings.showFriendlyDates);

			auto dateModifiedText = m_resourceLoader->LoadString(IDS_GENERAL_DATEMODIFIED);
			StringCchPrintf(szDisplayDate, std::size(szDisplayDate), _T("%s: %s"),
				dateModifiedText.c_str(), szFileDate);

			/* File (modified) date. */
			m_view->BufferText(szDisplayDate);

			if (IsImage(fullItemName.c_str()))
			{
				TCHAR szOutput[256];
				UINT uWidth;
				UINT uHeight;
				Gdiplus::Image *pimg = nullptr;

				pimg = new Gdiplus::Image(fullItemName.c_str(), FALSE);

				if (pimg->GetLastStatus() == Gdiplus::Ok)
				{
					uWidth = pimg->GetWidth();
					auto imageWidthTemplate =
						m_resourceLoader->LoadString(IDS_GENERAL_DISPLAYWINDOW_IMAGEWIDTH);
					StringCchPrintf(szOutput, std::size(szOutput), imageWidthTemplate.c_str(),
						uWidth);
					m_view->BufferText(szOutput);

					uHeight = pimg->GetHeight();
					auto imageHeightTemplate =
						m_resourceLoader->LoadString(IDS_GENERAL_DISPLAYWINDOW_IMAGEHEIGHT);
					StringCchPrintf(szOutput, std::size(szOutput), imageHeightTemplate.c_str(),
						uHeight);
					m_view->BufferText(szOutput);

					Gdiplus::PixelFormat format;
					UINT uBitDepth;

					format = pimg->GetPixelFormat();

					switch (format)
					{
					case PixelFormat1bppIndexed:
						uBitDepth = 1;
						break;

					case PixelFormat4bppIndexed:
						uBitDepth = 4;
						break;

					case PixelFormat8bppIndexed:
						uBitDepth = 8;
						break;

					case PixelFormat16bppARGB1555:
					case PixelFormat16bppGrayScale:
					case PixelFormat16bppRGB555:
					case PixelFormat16bppRGB565:
						uBitDepth = 16;
						break;

					case PixelFormat24bppRGB:
						uBitDepth = 24;
						break;

					case PixelFormat32bppARGB:
					case PixelFormat32bppPARGB:
					case PixelFormat32bppRGB:
						uBitDepth = 32;
						break;

					case PixelFormat48bppRGB:
						uBitDepth = 48;
						break;

					case PixelFormat64bppARGB:
					case PixelFormat64bppPARGB:
						uBitDepth = 64;
						break;

					default:
						uBitDepth = 0;
						break;
					}

					if (uBitDepth == 0)
					{
						auto bitDepthUnknownText =
							m_resourceLoader->LoadString(IDS_GENERAL_DISPLAYWINDOW_BITDEPTHUNKNOWN);
						StringCchCopy(szOutput, std::size(szOutput), bitDepthUnknownText.c_str());
					}
					else
					{
						auto bitDepthTemplate =
							m_resourceLoader->LoadString(IDS_GENERAL_DISPLAYWINDOW_BITDEPTH);
						StringCchPrintf(szOutput, std::size(szOutput), bitDepthTemplate.c_str(),
							uBitDepth);
					}

					m_view->BufferText(szOutput);

					Gdiplus::REAL res;

					res = pimg->GetHorizontalResolution();
					auto horizontalResolutionTemplate = m_resourceLoader->LoadString(
						IDS_GENERAL_DISPLAYWINDOW_HORIZONTALRESOLUTION);
					StringCchPrintf(szOutput, std::size(szOutput),
						horizontalResolutionTemplate.c_str(), res);
					m_view->BufferText(szOutput);

					res = pimg->GetVerticalResolution();
					auto verticalResolutionTemplate =
						m_resourceLoader->LoadString(IDS_GENERAL_DISPLAYWINDOW_VERTICALRESOLUTION);
					StringCchPrintf(szOutput, std::size(szOutput),
						verticalResolutionTemplate.c_str(), res);
					m_view->BufferText(szOutput);
				}

				delete pimg;
			}

			/* Only attempt to show file previews for files (not folders). Also, only
			attempt to show a preview if the display window is actually active. */
			if (((dwAttributes & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY)
				&& m_config->showFilePreviews && m_config->showDisplayWindow.get())
			{
				m_view->SetThumbnail(fullItemName);
			}
			else
			{
				m_view->ClearThumbnail();
			}
		}
		else
		{
			if (PathIsRoot(fullItemName.c_str()))
			{
				TCHAR szMsg[64];
				ULARGE_INTEGER ulTotalNumberOfBytes;
				ULARGE_INTEGER ulTotalNumberOfFreeBytes;
				BOOL bRet = GetDiskFreeSpaceEx(fullItemName.c_str(), nullptr, &ulTotalNumberOfBytes,
					&ulTotalNumberOfFreeBytes);

				if (bRet)
				{
					auto sizeText = FormatSizeString(ulTotalNumberOfFreeBytes.QuadPart);
					auto freeSpaceTemplate =
						m_resourceLoader->LoadString(IDS_GENERAL_DISPLAY_WINDOW_FREE_SPACE);
					StringCchPrintf(szMsg, std::size(szMsg), freeSpaceTemplate.c_str(),
						sizeText.c_str());
					m_view->BufferText(szMsg);

					sizeText = FormatSizeString(ulTotalNumberOfBytes.QuadPart);
					auto totalSizeTemplate =
						m_resourceLoader->LoadString(IDS_GENERAL_DISPLAY_WINDOW_TOTAL_SIZE);
					StringCchPrintf(szMsg, std::size(szMsg), totalSizeTemplate.c_str(),
						sizeText.c_str());
					m_view->BufferText(szMsg);
				}

				TCHAR szFileSystem[MAX_PATH + 1];
				bRet = GetVolumeInformation(fullItemName.c_str(), nullptr, 0, nullptr, nullptr,
					nullptr, szFileSystem, std::size(szFileSystem));

				if (bRet)
				{
					auto fileSystemTemplate =
						m_resourceLoader->LoadString(IDS_GENERAL_DISPLAY_WINDOW_FILE_SYSTEM);
					StringCchPrintf(szMsg, std::size(szMsg), fileSystemTemplate.c_str(),
						szFileSystem);
					m_view->BufferText(szMsg);
				}
			}
		}
	}
}

void DisplayWindow::UpdateViewForMultipleFiles(const ShellBrowserImpl *shellBrowser)
{
	TCHAR szNumSelected[64] = L"";
	TCHAR szTotalSize[64] = L"";
	int nSelected;

	m_view->ClearThumbnail();

	nSelected = shellBrowser->GetNumSelected();

	auto multipleItemsText = m_resourceLoader->LoadString(IDS_GENERAL_SELECTED_MULTIPLE_ITEMS);
	StringCchPrintf(szNumSelected, std::size(szNumSelected), _T("%d %s"), nSelected,
		multipleItemsText.c_str());

	m_view->BufferText(szNumSelected);

	if (!shellBrowser->InVirtualFolder())
	{
		uint64_t selectionSize = shellBrowser->GetSelectionSize();
		auto displayFormat = m_config->globalFolderSettings.forceSize
			? m_config->globalFolderSettings.sizeDisplayFormat
			: SizeDisplayFormat::None;
		auto selectionSizeText = FormatSizeString(selectionSize, displayFormat);

		auto sizeText = m_resourceLoader->LoadString(IDS_GENERAL_TOTALFILESIZE);
		StringCchPrintf(szTotalSize, std::size(szTotalSize), _T("%s: %s"), sizeText.c_str(),
			selectionSizeText.c_str());
	}

	m_view->BufferText(szTotalSize);
}

void DisplayWindow::OnThumbnailImageClicked(const std::wstring &filePath)
{
	m_browser->OpenFileItem(filePath, L"");
}

void DisplayWindow::OnShowIconContextMenu(const POINT &ptScreen)
{
	ShellItemContextMenu::Flags flags = ShellItemContextMenu::Flags::None;

	if (IsKeyDown(VK_SHIFT))
	{
		WI_SetFlag(flags, ShellItemContextMenu::Flags::ExtendedVerbs);
	}

	ShowShellContextMenuForItem(m_browser->GetActiveShellBrowser()->GetDirectory(),
		m_view->GetHWND(), ptScreen, flags, m_browser, m_acceleratorManager, m_resourceLoader);
}

void DisplayWindow::OnShowBackgroundContextMenu(const POINT &ptScreen)
{
	PopupMenuView popupMenu(m_view->GetHWND(), m_browser);
	DisplayWindowContextMenu contextMenu(&popupMenu, m_acceleratorManager, m_browser, m_config,
		m_resourceLoader);
	popupMenu.Show(ptScreen);
}
