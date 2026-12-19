// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BaseDialog.h"
#include "ShellBrowser/FolderSettings.h"
#include "../Helper/DialogSettings.h"
#include "../Helper/ResizableDialogHelper.h"
#include "../Helper/WeakPtr.h"

struct Column_t;
class SelectColumnsDialog;
class ShellBrowser;

class SelectColumnsDialogPersistentSettings : public DialogSettings
{
public:
	static SelectColumnsDialogPersistentSettings &GetInstance();

private:
	friend SelectColumnsDialog;

	static const TCHAR SETTINGS_KEY[];

	SelectColumnsDialogPersistentSettings();

	SelectColumnsDialogPersistentSettings(const SelectColumnsDialogPersistentSettings &);
	SelectColumnsDialogPersistentSettings &operator=(const SelectColumnsDialogPersistentSettings &);
};

class SelectColumnsDialog : public BaseDialog
{
public:
	static SelectColumnsDialog *Create(const ResourceLoader *resourceLoader, HWND hParent,
		WeakPtr<ShellBrowser> shellBrowser);

protected:
	INT_PTR OnInitDialog() override;
	INT_PTR OnCommand(WPARAM wParam, LPARAM lParam) override;
	INT_PTR OnNotify(NMHDR *pnmhdr) override;
	INT_PTR OnClose() override;

private:
	enum class MoveDirection
	{
		Up,
		Down
	};

	SelectColumnsDialog(const ResourceLoader *resourceLoader, HWND hParent,
		WeakPtr<ShellBrowser> shellBrowser);
	~SelectColumnsDialog() = default;

	bool CompareColumns(const Column_t &column1, const Column_t &column2);

	std::vector<ResizableDialogControl> GetResizableControls() override;
	void SaveState() override;

	void OnOk();
	void UpdateColumns();
	void OnCancel();
	BOOL OnLvnItemChanging(const NMLISTVIEW *nmlv);
	void OnLvnItemChanged(const NMLISTVIEW *pnmlv);
	void OnMoveColumn(MoveDirection direction);

	WeakPtr<ShellBrowser> m_shellBrowser;
	const FolderColumnSetType m_columnSetType;
	std::vector<Column_t> m_columns;

	SelectColumnsDialogPersistentSettings *m_persistentSettings;
};
