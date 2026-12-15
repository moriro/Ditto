#pragma once
#include "afxcmn.h"
#include "afxwin.h"
#include <vector>


// CQuickPasteKeyboard dialog

class CQuickPasteKeyboard : public CPropertyPage
{
	DECLARE_DYNAMIC(CQuickPasteKeyboard)

public:
	CQuickPasteKeyboard();
	virtual ~CQuickPasteKeyboard();

	struct KeyboardAB
	{
		int A = 0;
		int B = 0;
		bool Dirty = false;
	};

	static constexpr int SlotCount = 10;
	struct KeyboardArray
	{
		CString m_refData;
		CString name;
		KeyboardAB Array[SlotCount];
	};

// Dialog Data
	enum { IDD = IDD_OPTIONS_QUICK_PASTE_KEYBOARD };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	CListCtrl m_list;
	virtual BOOL OnInitDialog();

protected:
	void LoadItems();
	void RefreshList();
	void RefreshBindings(int preferred = -1);
	void LoadHotKey(const KeyboardAB& binding);
	int ReadKey(bool second);
	CString GetShortCutText(const KeyboardArray& keys);
	CString GetShortCutText(const KeyboardAB& binding);
	int SelectedCommandId();
	int SelectedCommandShortCutId();
	bool CheckConflict(int id, int slot, const KeyboardAB& candidate);
	void ResetCommand(int id);
	void UpdateControls();
	void OnResetSelected();
	void OnBnClickedButtonReset();
	void OnBnClickedAssign();
	void OnBnClickedButtonRemove();
	void OnBnClickedButtonAdd();
	void OnCbnSelchangeComboAllAssigned();
	void OnLvnItemchangedList1(NMHDR*, LRESULT*);
	void OnLvnItemActivateList1(NMHDR*, LRESULT*);
	void OnBnClickedButtonEnter();
	void OnBnClickedButtonEnter2();
	BOOL PreTranslateMessage(MSG* pMsg) override;
	BOOL OnApply() override;

	std::map<int, KeyboardArray> m_map;
	std::vector<int> m_sortedIds;
	CString m_csTitle;
	CHotKeyCtrl m_hotKey1, m_hotKey2;
	CComboBox m_assignedCombo, m_mouseType1, m_mouseType2;
	bool m_refreshing = false;
};
