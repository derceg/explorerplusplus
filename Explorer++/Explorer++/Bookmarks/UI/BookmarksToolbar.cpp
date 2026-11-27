// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "BookmarksToolbar.h"
#include "AppServices.h"
#include "BookmarkContextMenu.h"
#include "Bookmarks/BookmarkDataExchange.h"
#include "Bookmarks/BookmarkHelper.h"
#include "Bookmarks/BookmarkIconManager.h"
#include "Bookmarks/BookmarkTree.h"
#include "Bookmarks/UI/BookmarksMenu.h"
#include "Bookmarks/UI/Views/BookmarksToolbarView.h"
#include "BrowserWindow.h"
#include "NavigationHelper.h"
#include "PopupMenuView.h"
#include "../Helper/DpiCompatibility.h"
#include "../Helper/DropSourceImpl.h"
#include "../Helper/ScopedStopSource.h"
#include "../Helper/WeakPtr.h"
#include "../Helper/WeakPtrFactory.h"
#include "../Helper/WindowHelper.h"
#include <glog/logging.h>
#include <wil/com.h>
#include <format>

namespace
{

class BookmarksToolbarBookmarkButton : public ToolbarButton
{
public:
	BookmarksToolbarBookmarkButton(const BookmarkItem *bookmarkItem,
		BookmarkIconManager *bookmarkIconManager, MouseEventCallback clickedCallback) :
		ToolbarButton(clickedCallback),
		m_bookmarkItem(bookmarkItem),
		m_bookmarkIconManager(bookmarkIconManager),
		m_scopedStopSource(std::make_unique<ScopedStopSource>())
	{
		DCHECK(bookmarkItem->IsBookmark());
	}

	std::wstring GetText() const override
	{
		return m_bookmarkItem->GetName();
	}

	std::wstring GetTooltipText() const override
	{
		return std::format(L"{}\n{}", m_bookmarkItem->GetName(), m_bookmarkItem->GetLocation());
	}

	std::optional<int> GetImageIndex() const override
	{
		if (m_iconIndex)
		{
			return *m_iconIndex;
		}

		m_iconIndex = m_bookmarkIconManager->GetBookmarkIconIndex(
			m_bookmarkItem,
			[self = m_weakPtrFactory.GetWeakPtr()](int iconIndex)
			{
				if (!self)
				{
					return;
				}

				self->OnIconLoaded(iconIndex);
			},
			m_scopedStopSource->GetToken());

		return *m_iconIndex;
	}

	void InvalidateCachedIcon()
	{
		m_scopedStopSource = std::make_unique<ScopedStopSource>();
		m_iconIndex.reset();
	}

private:
	void OnIconLoaded(int iconIndex) const
	{
		m_iconIndex = iconIndex;

		NotifyParentOfUpdate();
	}

	const BookmarkItem *const m_bookmarkItem;
	BookmarkIconManager *const m_bookmarkIconManager;
	std::unique_ptr<ScopedStopSource> m_scopedStopSource;

	// Stores the cached icon index.
	mutable std::optional<int> m_iconIndex;

	WeakPtrFactory<BookmarksToolbarBookmarkButton> m_weakPtrFactory{ this };
};

class BookmarksToolbarFolderButton : public ToolbarMenuButton
{
public:
	BookmarksToolbarFolderButton(const BookmarkItem *bookmarkItem,
		BookmarkIconManager *bookmarkIconManager, MouseEventCallback clickedCallback) :
		ToolbarMenuButton(clickedCallback),
		m_bookmarkItem(bookmarkItem),
		m_bookmarkIconManager(bookmarkIconManager)
	{
		DCHECK(bookmarkItem->IsFolder());
	}

	std::wstring GetText() const override
	{
		return m_bookmarkItem->GetName();
	}

	std::wstring GetTooltipText() const override
	{
		return {};
	}

	std::optional<int> GetImageIndex() const override
	{
		return m_bookmarkIconManager->GetBookmarkFolderIconIndex();
	}

	bool IsChecked() const override
	{
		return m_dragHighlighted || ToolbarMenuButton::IsChecked();
	}

	void SetDragHighlighted(bool dragHighlighted)
	{
		if (m_dragHighlighted == dragHighlighted)
		{
			return;
		}

		m_dragHighlighted = dragHighlighted;
		NotifyParentOfUpdate();
	}

private:
	const BookmarkItem *m_bookmarkItem;
	BookmarkIconManager *m_bookmarkIconManager;
	bool m_dragHighlighted = false;
};

}

BookmarksToolbar::BookmarksToolbar(BookmarksToolbarView *view, BrowserWindow *browser,
	AppServices *appServices) :
	ToolbarBase(view, browser, appServices->GetAcceleratorManager()),
	BookmarkDropTargetDelegate(appServices->GetBookmarkTree()),
	m_view(view),
	m_browser(browser),
	m_resourceLoader(appServices->GetResourceLoader()),
	m_bookmarkTree(appServices->GetBookmarkTree()),
	m_platformContext(appServices->GetPlatformContext())
{
	Initialize(appServices->GetRuntime(), appServices->GetIconFetcher());
}

BookmarksToolbar::~BookmarksToolbar() = default;

void BookmarksToolbar::Initialize(const Runtime *runtime, IconFetcher *iconFetcher)
{
	auto &dpiCompat = DpiCompatibility::GetInstance();
	UINT dpi = dpiCompat.GetDpiForWindow(m_view->GetHWND());
	int iconWidth = dpiCompat.GetSystemMetricsForDpi(SM_CXSMICON, dpi);
	int iconHeight = dpiCompat.GetSystemMetricsForDpi(SM_CYSMICON, dpi);
	m_bookmarkIconManager = std::make_unique<BookmarkIconManager>(runtime, iconFetcher,
		m_resourceLoader, iconWidth, iconHeight);

	m_view->SetImageList(m_bookmarkIconManager->GetImageList());
	m_view->EnableDropTarget(this);

	AddBookmarkItems();

	m_connections.push_back(m_bookmarkTree->bookmarkItemAddedSignal.AddObserver(
		std::bind_front(&BookmarksToolbar::OnBookmarkItemAdded, this)));
	m_connections.push_back(m_bookmarkTree->bookmarkItemUpdatedSignal.AddObserver(
		std::bind_front(&BookmarksToolbar::OnBookmarkItemUpdated, this)));
	m_connections.push_back(m_bookmarkTree->bookmarkItemMovedSignal.AddObserver(
		std::bind_front(&BookmarksToolbar::OnBookmarkItemMoved, this)));
	m_connections.push_back(m_bookmarkTree->bookmarkItemPreRemovalSignal.AddObserver(
		std::bind_front(&BookmarksToolbar::OnBookmarkItemPreRemoval, this)));
}

void BookmarksToolbar::AddBookmarkItems()
{
	size_t index = 0;

	for (const auto &bookmarkItem : m_bookmarkTree->GetBookmarksToolbarFolder()->GetChildren())
	{
		AddBookmarkItem(bookmarkItem.get(), index);

		index++;
	}
}

void BookmarksToolbar::AddBookmarkItem(BookmarkItem *bookmarkItem, size_t index)
{
	std::unique_ptr<ToolbarButton> button;

	if (bookmarkItem->IsBookmark())
	{
		button = std::make_unique<BookmarksToolbarBookmarkButton>(bookmarkItem,
			m_bookmarkIconManager.get(),
			std::bind_front(&BookmarksToolbar::OnBookmarkClicked, this, bookmarkItem));
	}
	else
	{
		button = std::make_unique<BookmarksToolbarFolderButton>(bookmarkItem,
			m_bookmarkIconManager.get(),
			std::bind_front(&BookmarksToolbar::OnBookmarkFolderClicked, this, bookmarkItem));
	}

	button->SetMiddleClickedCallback(
		std::bind_front(&BookmarksToolbar::OnButtonMiddleClicked, this, bookmarkItem));
	button->SetRightClickedCallback(
		std::bind_front(&BookmarksToolbar::OnButtonRightClicked, this, bookmarkItem));
	button->SetDragStartedCallback(
		std::bind_front(&BookmarksToolbar::OnButtonDragStarted, this, bookmarkItem));

	m_view->AddButton(std::move(button), index);
}

void BookmarksToolbar::OnBookmarkItemAdded(BookmarkItem &bookmarkItem, size_t index)
{
	if (bookmarkItem.GetParent() != m_bookmarkTree->GetBookmarksToolbarFolder())
	{
		return;
	}

	AddBookmarkItem(&bookmarkItem, index);
}

void BookmarksToolbar::OnBookmarkItemUpdated(BookmarkItem &bookmarkItem,
	BookmarkItem::PropertyType propertyType)
{
	if (bookmarkItem.GetParent() != m_bookmarkTree->GetBookmarksToolbarFolder())
	{
		return;
	}

	auto index = bookmarkItem.GetParent()->GetChildIndex(&bookmarkItem);

	if (bookmarkItem.IsBookmark() && propertyType == BookmarkItem::PropertyType::Location)
	{
		auto *button =
			dynamic_cast<BookmarksToolbarBookmarkButton *>(m_view->GetButtonAtIndex(index));
		CHECK(button);
		button->InvalidateCachedIcon();
	}

	m_view->UpdateButton(m_view->GetButtonAtIndex(index));
}

void BookmarksToolbar::OnBookmarkItemMoved(BookmarkItem *bookmarkItem,
	const BookmarkItem *oldParent, size_t oldIndex, const BookmarkItem *newParent, size_t newIndex)
{
	if (oldParent == m_bookmarkTree->GetBookmarksToolbarFolder())
	{
		m_view->RemoveButton(m_view->GetButtonAtIndex(oldIndex));
	}

	if (newParent == m_bookmarkTree->GetBookmarksToolbarFolder())
	{
		AddBookmarkItem(bookmarkItem, newIndex);
	}
}

void BookmarksToolbar::OnBookmarkItemPreRemoval(BookmarkItem &bookmarkItem)
{
	if (bookmarkItem.GetParent() != m_bookmarkTree->GetBookmarksToolbarFolder())
	{
		return;
	}

	auto index = bookmarkItem.GetParent()->GetChildIndex(&bookmarkItem);
	m_view->RemoveButton(m_view->GetButtonAtIndex(index));
}

void BookmarksToolbar::OnBookmarkClicked(BookmarkItem *bookmarkItem, const MouseEvent &event)
{
	UNREFERENCED_PARAMETER(event);

	BookmarkHelper::OpenBookmarkItemWithDisposition(bookmarkItem,
		DetermineOpenDisposition(false, event.ctrlKey, event.shiftKey), m_browser);
}

void BookmarksToolbar::OnBookmarkFolderClicked(BookmarkItem *bookmarkItem, const MouseEvent &event)
{
	if (event.ctrlKey)
	{
		BookmarkHelper::OpenBookmarkItemWithDisposition(bookmarkItem,
			DetermineOpenDisposition(false, event.ctrlKey, event.shiftKey), m_browser);
		return;
	}

	auto index = bookmarkItem->GetParent()->GetChildIndex(bookmarkItem);
	RECT buttonRect = m_view->GetButtonRect(m_view->GetButtonAtIndex(index));

	POINT pt = { buttonRect.left, buttonRect.bottom };
	ClientToScreen(m_view->GetHWND(), &pt);

	PopupMenuView popupMenu(m_view->GetHWND(), m_browser);
	BookmarksMenu menu(&popupMenu, m_acceleratorManager, m_bookmarkTree, bookmarkItem,
		m_bookmarkIconManager.get(), m_browser, m_platformContext, m_resourceLoader);
	popupMenu.Show(pt);
}

void BookmarksToolbar::OnButtonMiddleClicked(const BookmarkItem *bookmarkItem,
	const MouseEvent &event)
{
	BookmarkHelper::OpenBookmarkItemWithDisposition(bookmarkItem,
		DetermineOpenDisposition(true, event.ctrlKey, event.shiftKey), m_browser);
}

void BookmarksToolbar::OnButtonRightClicked(BookmarkItem *bookmarkItem, const MouseEvent &event)
{
	PopupMenuView popupMenu(m_view->GetHWND(), m_browser);
	BookmarkContextMenu contextMenu(&popupMenu, m_acceleratorManager, m_bookmarkTree,
		{ bookmarkItem }, m_resourceLoader, m_browser, m_platformContext);
	popupMenu.Show(event.ptScreen);
}

void BookmarksToolbar::ShowOverflowMenu(const POINT &ptScreen)
{
	auto includePredicate = [this](const BookmarkItem *bookmarkItem)
	{
		// Only items that aren't visible need to be displayed in the overflow menu.
		auto index = bookmarkItem->GetParent()->GetChildIndex(bookmarkItem);
		return !m_view->IsButtonVisible(m_view->GetButtonAtIndex(index));
	};

	PopupMenuView popupMenu(m_view->GetHWND(), m_browser);
	BookmarksMenu menu(&popupMenu, m_acceleratorManager, m_bookmarkTree,
		m_bookmarkTree->GetBookmarksToolbarFolder(), m_bookmarkIconManager.get(), m_browser,
		m_platformContext, m_resourceLoader, includePredicate);
	popupMenu.Show(ptScreen);
}

void BookmarksToolbar::OnButtonDragStarted(BookmarkItem *bookmarkItem)
{
	auto dropSource = winrt::make_self<DropSourceImpl>();
	auto dataObject = BookmarkDataExchange::CreateDataObject({ bookmarkItem });

	wil::com_ptr_nothrow<IDragSourceHelper> dragSourceHelper;
	HRESULT hr = CoCreateInstance(CLSID_DragDropHelper, nullptr, CLSCTX_ALL,
		IID_PPV_ARGS(&dragSourceHelper));

	if (FAILED(hr))
	{
		return;
	}

	// The image the toolbar generates below will be based on the hot item (i.e. whichever item the
	// cursor is over). That's an issue, as the drag is only started once the cursor has moved a
	// certain amount. By the time the cursor has moved enough to start a drag, it might be over
	// another toolbar item or not over the toolbar at all. The drag image would then either include
	// the wrong button, or no button at all (a default empty image would be used instead).
	// Setting the hot item here ensures the correct button is shown in the drag image in both of
	// those cases.
	auto index = bookmarkItem->GetParent()->GetChildIndex(bookmarkItem);
	m_view->SetHotItem(m_view->GetButtonAtIndex(index));

	// The toolbar control has built-in handling for the DI_GETDRAGIMAGE message, so it will
	// generate the appropriate image, based on the hot item and current cursor position (the offset
	// parameter provided to the function below is ignored).
	dragSourceHelper->InitializeFromWindow(m_view->GetHWND(), nullptr, dataObject.get());

	DWORD effect;
	DoDragDrop(dataObject.get(), dropSource.get(), DROPEFFECT_MOVE, &effect);
}

BookmarkDropTargetDelegate::DropLocation BookmarksToolbar::GetDropLocation(const POINT &pt)
{
	POINT ptClient = pt;
	ScreenToClient(m_view->GetHWND(), &ptClient);

	auto index = m_view->MaybeGetIndexOfButtonAtPoint(ptClient);

	if (index)
	{
		RECT buttonRect = m_view->GetButtonRect(m_view->GetButtonAtIndex(*index));

		auto bookmarkItem =
			m_bookmarkTree->GetBookmarksToolbarFolder()->GetChildren().at(*index).get();

		if (bookmarkItem->IsFolder())
		{
			RECT folderCentralRect = buttonRect;
			int indent =
				static_cast<int>(FOLDER_CENTRAL_RECT_INDENT_PERCENTAGE * GetRectWidth(&buttonRect));
			InflateRect(&folderCentralRect, -indent, 0);

			if (ptClient.x < folderCentralRect.left)
			{
				return { m_bookmarkTree->GetBookmarksToolbarFolder(), *index, false };
			}
			else if (ptClient.x > folderCentralRect.right)
			{
				return { m_bookmarkTree->GetBookmarksToolbarFolder(), *index + 1, false };
			}
			else
			{
				return { bookmarkItem, bookmarkItem->GetChildren().size(), true };
			}
		}
		else
		{
			if (ptClient.x > (buttonRect.left + GetRectWidth(&buttonRect) / 2))
			{
				return { m_bookmarkTree->GetBookmarksToolbarFolder(), *index + 1, false };
			}
			else
			{
				return { m_bookmarkTree->GetBookmarksToolbarFolder(), *index, false };
			}
		}
	}
	else
	{
		auto nextIndex = m_view->FindNextButtonIndex(ptClient);
		return { m_bookmarkTree->GetBookmarksToolbarFolder(), nextIndex, false };
	}
}

void BookmarksToolbar::UpdateUiForDropLocation(const DropLocation &dropLocation)
{
	RemoveDropHighlight();

	if (dropLocation.parentFolder == m_bookmarkTree->GetBookmarksToolbarFolder())
	{
		m_view->ShowInsertMark(dropLocation.position);
	}
	else
	{
		m_view->RemoveInsertMark();

		auto selectedButtonIndex =
			dropLocation.parentFolder->GetParent()->GetChildIndex(dropLocation.parentFolder);

		auto *button = dynamic_cast<BookmarksToolbarFolderButton *>(
			m_view->GetButtonAtIndex(selectedButtonIndex));
		CHECK(button);
		button->SetDragHighlighted(true);

		m_dropTargetFolder = dropLocation.parentFolder;
	}
}

void BookmarksToolbar::ResetDropUiState()
{
	m_view->RemoveInsertMark();
	RemoveDropHighlight();
}

void BookmarksToolbar::RemoveDropHighlight()
{
	if (m_dropTargetFolder)
	{
		auto index = m_dropTargetFolder->GetParent()->GetChildIndex(m_dropTargetFolder);

		auto *button =
			dynamic_cast<BookmarksToolbarFolderButton *>(m_view->GetButtonAtIndex(index));
		CHECK(button);
		button->SetDragHighlighted(false);

		m_dropTargetFolder = nullptr;
	}
}
