// QuickPasteKeyboard.cpp : implementation file
//

#include "stdafx.h"
#include "CP_Main.h"
#include "QuickPasteKeyboard.h"
#include "afxdialogex.h"
#include "ActionEnums.h"
#include "HotKeys.h"
#include <algorithm>
#include <vector>

// CQuickPasteKeyboard dialog

IMPLEMENT_DYNAMIC(CQuickPasteKeyboard, CPropertyPage)

CQuickPasteKeyboard::CQuickPasteKeyboard()
	: CPropertyPage(CQuickPasteKeyboard::IDD)
{
	m_csTitle = theApp.m_Language.GetString("QuickPasteKeyboardTitle", "Quick Paste Keyboard");
	m_psp.pszTitle = m_csTitle;
	m_psp.dwFlags |= PSP_USETITLE;
}

CQuickPasteKeyboard::~CQuickPasteKeyboard()
{
}

void CQuickPasteKeyboard::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST1, m_list);
	DDX_Control(pDX, IDC_HOTKEY1, m_hotKey1);
	DDX_Control(pDX, IDC_HOTKEY2, m_hotKey2);
	DDX_Control(pDX, IDC_COMBO_ALL_ASSIGNED, m_assignedCombo);
	DDX_Control(pDX, IDC_MOUSE_1, m_mouseType1);
	DDX_Control(pDX, IDC_MOUSE_2, m_mouseType2);
}


BEGIN_MESSAGE_MAP(CQuickPasteKeyboard, CPropertyPage)
	ON_NOTIFY(LVN_ITEMACTIVATE, IDC_LIST1, &CQuickPasteKeyboard::OnLvnItemActivateList1)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST1, &CQuickPasteKeyboard::OnLvnItemchangedList1)
	ON_BN_CLICKED(IDC_ASSIGN, &CQuickPasteKeyboard::OnBnClickedAssign)
	ON_CBN_SELCHANGE(IDC_COMBO_ALL_ASSIGNED, &CQuickPasteKeyboard::OnCbnSelchangeComboAllAssigned)
	ON_BN_CLICKED(IDC_BUTTON_REMOVE, &CQuickPasteKeyboard::OnBnClickedButtonRemove)
	ON_BN_CLICKED(IDC_BUTTON_ADD, &CQuickPasteKeyboard::OnBnClickedButtonAdd)
	ON_EN_CHANGE(IDC_QP_FILTER, &CQuickPasteKeyboard::RefreshList)
	ON_BN_CLICKED(IDC_QP_DEFAULT, &CQuickPasteKeyboard::OnResetSelected)
	ON_BN_CLICKED(IDC_BUTTON_ENTER, &CQuickPasteKeyboard::OnBnClickedButtonEnter)
	ON_BN_CLICKED(IDC_BUTTON_ENTER2, &CQuickPasteKeyboard::OnBnClickedButtonEnter2)
	ON_BN_CLICKED(IDC_BUTTON_RESET, &CQuickPasteKeyboard::OnBnClickedButtonReset)
	ON_BN_CLICKED(IDC_RADIO_KEYBOARD_1, &CQuickPasteKeyboard::UpdateControls)
	ON_BN_CLICKED(IDC_RADIO_MOUSE_1, &CQuickPasteKeyboard::UpdateControls)
	ON_BN_CLICKED(IDC_RADIO_KEYBOARD_2, &CQuickPasteKeyboard::UpdateControls)
	ON_BN_CLICKED(IDC_RADIO_MOUSE_2, &CQuickPasteKeyboard::UpdateControls)
	ON_BN_CLICKED(IDC_CHECK_ENABLE_SECOND_PRESS, &CQuickPasteKeyboard::UpdateControls)
END_MESSAGE_MAP()

BOOL CQuickPasteKeyboard::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	theApp.m_Language.UpdateOptionQuickPasteKeyboard(this);
	auto& lang = theApp.m_Language;
	CString cue = lang.GetString("QPFilter", "Find command or shortcut (Ctrl+F)");
	GetDlgItem(IDC_QP_FILTER)->SendMessage(EM_SETCUEBANNER, TRUE, (LPARAM)cue.GetString());

	for (auto combo : { &m_mouseType1, &m_mouseType2 })
	{
		auto add = [combo](CString label, int vk) {
			combo->SetItemData(combo->AddString(label), vk);
		};
		add(lang.GetString("QPSingle", "Click"), VK_MOUSE_CLICK);
		add(lang.GetString("QPDouble", "Double Click"), VK_MOUSE_DOUBLE_CLICK);
		add(lang.GetString("QPRight", "Right Click"), VK_MOUSE_RIGHT_CLICK);
		add(lang.GetString("QPMiddle", "Middle Click"), VK_MOUSE_MIDDLE_CLICK);
	}

	CRect rect;
	m_list.GetClientRect(rect);
	m_list.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
	m_list.InsertColumn(0, lang.GetString("QPHotKey", "Hot Key"), LVCFMT_LEFT, rect.Width() * 2 / 5);
	m_list.InsertColumn(1, lang.GetString("QPCommand", "Command"), LVCFMT_LEFT,
		rect.Width() * 3 / 5 - GetSystemMetrics(SM_CXVSCROLL));
	LoadItems();
	RefreshList();
	return TRUE;
}

void CQuickPasteKeyboard::LoadItems()
{
	auto load = [this](int id, ActionEnums::ActionEnumValues action, CString ref, CString name) {
		auto& keys = m_map[id];
		keys.name = name;
		keys.m_refData = ref;
		for (int i = 0; i < SlotCount; ++i)
		{
			keys.Array[i].A = CGetSetOptions::GetActionShortCutA(action, i, ref);
			keys.Array[i].B = CGetSetOptions::GetActionShortCutB(action, i, ref);
		}
	};
	for (int i = ActionEnums::FIRST_ACTION + 1; i < ActionEnums::LAST_ACTION; ++i)
	{
		auto action = static_cast<ActionEnums::ActionEnumValues>(i);
		if (ActionEnums::UserConfigurable(action))
			load(i, action, _T(""), ActionEnums::EnumDescription(action));
	}
	int id = -1;
	for (auto& script : CGetSetOptions::m_pasteScripts.m_list)
	{
		load(id--, ActionEnums::PASTE_SCRIPT, script.m_guid,
			ActionEnums::EnumDescription(ActionEnums::PASTE_SCRIPT) + _T(": ") + script.m_name);
	}
}

static CString SearchText(CString text)
{
	text.MakeLower();
	text.Remove(_T(' '));
	return text;
}

void CQuickPasteKeyboard::RefreshList()
{
	if (!m_list.GetSafeHwnd() || m_map.empty())
		return;
	int previous = SelectedCommandId();
	CString filter;
	GetDlgItemText(IDC_QP_FILTER, filter);
	filter = SearchText(filter);
	m_refreshing = true;
	m_list.SetRedraw(FALSE);
	m_list.DeleteAllItems();
	std::vector<int> ids;
	for (const auto& item : m_map)
		ids.push_back(item.first);
	std::sort(ids.begin(), ids.end(), [this](int a, int b) {
		return m_map.at(a).name.CompareNoCase(m_map.at(b).name) < 0;
	});
	int selected = 0;
	for (int id : ids)
	{
		const auto& keys = m_map.at(id);
		CString text = GetShortCutText(keys);
		if (!filter.IsEmpty() && SearchText(keys.name).Find(filter) < 0 && SearchText(text).Find(filter) < 0)
			continue;
		int row = m_list.InsertItem(m_list.GetItemCount(), text);
		m_list.SetItemText(row, 1, keys.name);
		m_list.SetItemData(row, id);
		if (id == previous)
			selected = row;
	}
	if (m_list.GetItemCount())
	{
		m_list.SetItemState(selected, LVIS_FOCUSED | LVIS_SELECTED, LVIS_FOCUSED | LVIS_SELECTED);
		m_list.EnsureVisible(selected, FALSE);
	}
	m_list.SetRedraw(TRUE);
	m_list.Invalidate();
	m_refreshing = false;
	RefreshBindings();
}

CString CQuickPasteKeyboard::GetShortCutText(const KeyboardAB& binding)
{
	if (binding.A <= 0)
		return CString();
	CString text = CHotKey::GetHotKeyDisplayStatic(binding.A);
	if (binding.B > 0)
		text += _T(" - ") + CHotKey::GetHotKeyDisplayStatic(binding.B);
	return text;
}

CString CQuickPasteKeyboard::GetShortCutText(const KeyboardArray& keys)
{
	CString result;
	for (const auto& binding : keys.Array)
	{
		if (binding.A <= 0)
			continue;
		if (!result.IsEmpty())
			result += _T(", ");
		result += GetShortCutText(binding);
	}
	return result;
}

int CQuickPasteKeyboard::SelectedCommandId()
{
	// Zero is FIRST_ACTION. Negative IDs belong to paste scripts.
	int row = m_list.GetNextItem(-1, LVNI_SELECTED);
	return row < 0 ? 0 : (int)m_list.GetItemData(row);
}

int CQuickPasteKeyboard::SelectedCommandShortCutId()
{
	int index = m_assignedCombo.GetCurSel();
	return index == CB_ERR ? -1 : (int)m_assignedCombo.GetItemData(index);
}

void CQuickPasteKeyboard::OnLvnItemchangedList1(NMHDR* header, LRESULT* result)
{
	auto change = reinterpret_cast<LPNMLISTVIEW>(header);
	if (!m_refreshing && (change->uChanged & LVIF_STATE) &&
		((change->uOldState ^ change->uNewState) & LVIS_SELECTED))
		RefreshBindings();
	*result = 0;
}

void CQuickPasteKeyboard::OnLvnItemActivateList1(NMHDR*, LRESULT* result)
{
	if (SelectedCommandId())
		(IsDlgButtonChecked(IDC_RADIO_KEYBOARD_1) ? GetDlgItem(IDC_HOTKEY1) : GetDlgItem(IDC_MOUSE_1))->SetFocus();
	*result = 0;
}

void CQuickPasteKeyboard::RefreshBindings(int preferred)
{
	int id = SelectedCommandId();
	m_assignedCombo.ResetContent();
	for (int control : { IDC_ASSIGN, IDC_BUTTON_ADD, IDC_QP_DEFAULT, IDC_COMBO_ALL_ASSIGNED,
		IDC_RADIO_KEYBOARD_1, IDC_RADIO_MOUSE_1, IDC_HOTKEY1, IDC_BUTTON_ENTER, IDC_CHECK_ENABLE_SECOND_PRESS })
		GetDlgItem(control)->EnableWindow(id != 0);

	if (!id)
	{
		m_assignedCombo.AddString(theApp.m_Language.GetString("QPNone", "No matching commands"));
		m_assignedCombo.SetCurSel(0);
		GetDlgItem(IDC_BUTTON_REMOVE)->EnableWindow(FALSE);
		LoadHotKey({});
		return;
	}

	auto& keys = m_map.at(id);
	m_list.SetItemText(m_list.GetNextItem(-1, LVNI_SELECTED), 0, GetShortCutText(keys));
	int selected = 0;
	for (int i = 0; i < SlotCount; ++i)
	{
		if (keys.Array[i].A <= 0)
			continue;
		int pos = m_assignedCombo.AddString(GetShortCutText(keys.Array[i]));
		m_assignedCombo.SetItemData(pos, i);
		if (preferred == i)
			selected = pos;
	}
	if (!m_assignedCombo.GetCount() || (preferred >= 0 && keys.Array[preferred].A <= 0))
	{
		selected = m_assignedCombo.AddString(theApp.m_Language.GetString("QPNew", "New shortcut"));
		m_assignedCombo.SetItemData(selected, preferred < 0 ? 0 : preferred);
	}
	m_assignedCombo.SetCurSel(selected);
	OnCbnSelchangeComboAllAssigned();
}

void CQuickPasteKeyboard::OnCbnSelchangeComboAllAssigned()
{
	int id = SelectedCommandId(), slot = SelectedCommandShortCutId();
	if (!id || slot < 0)
		return;
	const auto& binding = m_map.at(id).Array[slot];
	GetDlgItem(IDC_BUTTON_REMOVE)->EnableWindow(binding.A > 0 || m_assignedCombo.GetCount() > 1);
	GetDlgItem(IDC_BUTTON_ADD)->EnableWindow(binding.A > 0 && m_assignedCombo.GetCount() < SlotCount);
	LoadHotKey(binding);
}

void CQuickPasteKeyboard::OnBnClickedButtonAdd()
{
	int id = SelectedCommandId();
	if (!id)
		return;
	for (int i = 0; i < SlotCount; ++i)
	{
		if (m_map.at(id).Array[i].A <= 0)
		{
			RefreshBindings(i);
			m_hotKey1.SetFocus();
			break;
		}
	}
}

void CQuickPasteKeyboard::OnBnClickedButtonRemove()
{
	int id = SelectedCommandId(), slot = SelectedCommandShortCutId();
	if (!id || slot < 0)
		return;
	auto& binding = m_map.at(id).Array[slot];
	if (binding.A > 0)
		binding = { 0, 0, true };
	RefreshBindings();
}

void CQuickPasteKeyboard::LoadHotKey(const KeyboardAB& binding)
{
	auto load = [this](int key, CHotKeyCtrl& keyboard, CComboBox& mouse, int radio, int mouseRadio,
		int shift, int ctrl, int alt) {
		if (key < 0)
			key = 0;
		BYTE vk = LOBYTE(key), mod = HIBYTE(key);
		bool click = false;
		for (int i = 0; i < mouse.GetCount(); ++i)
		{
			if (mouse.GetItemData(i) == VK_MOUSE_CLICK && !click)
				mouse.SetCurSel(i);
			if (mouse.GetItemData(i) == vk)
			{
				mouse.SetCurSel(i);
				click = true;
				break;
			}
		}
		CheckDlgButton(radio, !click);
		CheckDlgButton(mouseRadio, click);
		CheckDlgButton(shift, click && (mod & HOTKEYF_SHIFT));
		CheckDlgButton(ctrl, click && (mod & HOTKEYF_CONTROL));
		CheckDlgButton(alt, click && (mod & HOTKEYF_ALT));
		if ((vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT || vk == VK_DELETE ||
			vk == VK_DIVIDE || vk == VK_NUMLOCK)
			mod |= HOTKEYF_EXT;
		keyboard.SetHotKey(click ? 0 : vk, click ? 0 : mod);
	};
	load(binding.A, m_hotKey1, m_mouseType1, IDC_RADIO_KEYBOARD_1, IDC_RADIO_MOUSE_1,
		IDC_CHECK_SHIFT_1, IDC_CHECK_CONTROL_1, IDC_CHECK_ALT_1);
	load(binding.B, m_hotKey2, m_mouseType2, IDC_RADIO_KEYBOARD_2, IDC_RADIO_MOUSE_2,
		IDC_CHECK_SHIFT_2, IDC_CHECK_CONTROL_2, IDC_CHECK_ALT_2);
	CheckDlgButton(IDC_CHECK_ENABLE_SECOND_PRESS, binding.B > 0);
	UpdateControls();
}

void CQuickPasteKeyboard::UpdateControls()
{
	bool second = IsDlgButtonChecked(IDC_CHECK_ENABLE_SECOND_PRESS) == BST_CHECKED;
	bool mouse1 = IsDlgButtonChecked(IDC_RADIO_MOUSE_1) == BST_CHECKED;
	bool mouse2 = IsDlgButtonChecked(IDC_RADIO_MOUSE_2) == BST_CHECKED;
	auto show = [this](bool visible, std::initializer_list<int> controls) {
		for (int id : controls)
			GetDlgItem(id)->ShowWindow(visible ? SW_SHOW : SW_HIDE);
	};
	show(!mouse1, { IDC_HOTKEY1, IDC_BUTTON_ENTER });
	show(mouse1, { IDC_MOUSE_1, IDC_CHECK_SHIFT_1, IDC_CHECK_CONTROL_1, IDC_CHECK_ALT_1 });
	show(second, { IDC_STATIC_SECOND_PRESS, IDC_RADIO_KEYBOARD_2, IDC_RADIO_MOUSE_2 });
	show(second && !mouse2, { IDC_HOTKEY2, IDC_BUTTON_ENTER2 });
	show(second && mouse2, { IDC_MOUSE_2, IDC_CHECK_SHIFT_2, IDC_CHECK_CONTROL_2, IDC_CHECK_ALT_2 });
}

int CQuickPasteKeyboard::ReadKey(bool second)
{
	if (IsDlgButtonChecked(second ? IDC_RADIO_MOUSE_2 : IDC_RADIO_MOUSE_1))
	{
		auto& mouse = second ? m_mouseType2 : m_mouseType1;
		if (mouse.GetCurSel() == CB_ERR)
			return 0;
		BYTE mod = 0;
		if (IsDlgButtonChecked(second ? IDC_CHECK_SHIFT_2 : IDC_CHECK_SHIFT_1))
			mod |= HOTKEYF_SHIFT;
		if (IsDlgButtonChecked(second ? IDC_CHECK_CONTROL_2 : IDC_CHECK_CONTROL_1))
			mod |= HOTKEYF_CONTROL;
		if (IsDlgButtonChecked(second ? IDC_CHECK_ALT_2 : IDC_CHECK_ALT_1))
			mod |= HOTKEYF_ALT;
		return MAKEWORD(mouse.GetItemData(mouse.GetCurSel()), mod);
	}
	DWORD key = (second ? m_hotKey2 : m_hotKey1).GetHotKey();
	return LOBYTE(key) ? MAKEWORD(LOBYTE(key), HIBYTE(key) & ~HOTKEYF_EXT) : 0;
}

bool CQuickPasteKeyboard::CheckConflict(int id, int slot, const KeyboardAB& candidate)
{
	if (candidate.A <= 0)
		return false;
	CString owner;
	// Shift reverses the description search and is implicitly bound too.
	for (const auto& item : m_map)
	{
		for (int i = 0; i < SlotCount; ++i)
		{
			if (item.first == id && i == slot)
				continue;
			const auto& other = item.second.Array[i];
			if (other.A <= 0 || (other.B != candidate.B && (other.B > 0 || candidate.B > 0)))
				continue;
			bool description = item.first == ActionEnums::SHOWDESCRIPTION || id == ActionEnums::SHOWDESCRIPTION;
			if (other.A == candidate.A || (description && (other.A ^ candidate.A) == (HOTKEYF_SHIFT << 8)))
			{
				owner = item.second.name;
				break;
			}
		}
		if (!owner.IsEmpty())
			break;
	}
	if (candidate.A == MAKEWORD('D', HOTKEYF_CONTROL) &&
		(candidate.B == MAKEWORD('F', HOTKEYF_CONTROL) || candidate.B == MAKEWORD('O', HOTKEYF_CONTROL)))
		owner = _T("Ditto Debug");
	if (candidate.B <= 0 && (candidate.A == VK_TAB || candidate.A == MAKEWORD(VK_TAB, HOTKEYF_CONTROL) ||
		candidate.A == VK_BACK || candidate.A == VK_DELETE || candidate.A == VK_HOME ||
		candidate.A == VK_APPS || candidate.A == MAKEWORD(VK_APPS, HOTKEYF_CONTROL)))
		owner = _T("Ditto");
	if (owner.IsEmpty())
		return false;

	MessageBox(GetShortCutText(candidate) + _T("\n") +
		theApp.m_Language.GetString("QPConflict", "Shortcut already assigned to") + _T(" - ") + owner,
		_T("Ditto"), MB_ICONWARNING);
	return true;
}

void CQuickPasteKeyboard::OnBnClickedAssign()
{
	int id = SelectedCommandId(), slot = SelectedCommandShortCutId();
	if (!id || slot < 0)
		return;
	bool second = IsDlgButtonChecked(IDC_CHECK_ENABLE_SECOND_PRESS) == BST_CHECKED;
	KeyboardAB candidate{ ReadKey(false), second ? ReadKey(true) : 0, true };
	if (!candidate.A || (second && !candidate.B))
	{
		MessageBox(theApp.m_Language.GetString("QPIncomplete",
			"Enter a key for each enabled step. Use Remove to clear a shortcut."), _T("Ditto"), MB_ICONWARNING);
		(candidate.A ? m_hotKey2 : m_hotKey1).SetFocus();
		return;
	}
	if (CheckConflict(id, slot, candidate))
		return;
	m_map.at(id).Array[slot] = candidate;
	RefreshBindings(slot);
}

void CQuickPasteKeyboard::OnBnClickedButtonEnter()
{
	m_hotKey1.SetHotKey(VK_RETURN, CAccels::GetKeyStateModifiers());
}

void CQuickPasteKeyboard::OnBnClickedButtonEnter2()
{
	m_hotKey2.SetHotKey(VK_RETURN, CAccels::GetKeyStateModifiers());
}

BOOL CQuickPasteKeyboard::PreTranslateMessage(MSG* msg)
{
	if (msg->message == WM_KEYDOWN || msg->message == WM_SYSKEYDOWN)
	{
		bool recording = msg->hwnd == m_hotKey1.m_hWnd || msg->hwnd == m_hotKey2.m_hWnd;
		if (recording && (msg->wParam == VK_ESCAPE || msg->wParam == VK_RETURN))
		{
			auto& control = msg->hwnd == m_hotKey1.m_hWnd ? m_hotKey1 : m_hotKey2;
			control.SetHotKey((WORD)msg->wParam, CAccels::GetKeyStateModifiers());
			return TRUE;
		}
		CWnd* filter = GetDlgItem(IDC_QP_FILTER);
		if (!recording && msg->wParam == 'F' && CAccels::GetKeyStateModifiers() == HOTKEYF_CONTROL)
		{
			filter->SetFocus();
			filter->SendMessage(EM_SETSEL, 0, -1);
			return TRUE;
		}
		if (msg->hwnd == filter->m_hWnd)
		{
			if (msg->wParam == VK_ESCAPE && filter->GetWindowTextLength())
			{
				filter->SetWindowText(_T(""));
				return TRUE;
			}
			if (msg->wParam == VK_DOWN || msg->wParam == VK_RETURN)
			{
				if (SelectedCommandId())
					m_list.SetFocus();
				return TRUE;
			}
		}
	}
	return CPropertyPage::PreTranslateMessage(msg);
}

void CQuickPasteKeyboard::ResetCommand(int id)
{
	auto action = id < 0 ? ActionEnums::PASTE_SCRIPT : static_cast<ActionEnums::ActionEnumValues>(id);
	auto& keys = m_map.at(id);
	for (int i = 0; i < SlotCount; ++i)
	{
		int a = ActionEnums::GetDefaultShortCutKeyA(action, i);
		int b = ActionEnums::GetDefaultShortCutKeyB(action, i);
		if (keys.Array[i].A != a || keys.Array[i].B != b)
			keys.Array[i] = { a, b, true };
	}
}

void CQuickPasteKeyboard::OnResetSelected()
{
	int id = SelectedCommandId();
	if (!id)
		return;
	auto previous = m_map.at(id);
	ResetCommand(id);
	for (int i = 0; i < SlotCount; ++i)
	{
		if (CheckConflict(id, i, m_map.at(id).Array[i]))
		{
			m_map.at(id) = previous;
			return;
		}
	}
	RefreshBindings();
}

void CQuickPasteKeyboard::OnBnClickedButtonReset()
{
	if (MessageBox(theApp.m_Language.GetString("QPResetAll", "Reset all Quick Paste shortcuts, including scripts?"),
		_T("Ditto"), MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES)
		return;
	for (const auto& item : m_map)
		ResetCommand(item.first);
	RefreshList();
}

BOOL CQuickPasteKeyboard::OnApply()
{
	for (auto& item : m_map)
	{
		int action = item.first < 0 ? ActionEnums::PASTE_SCRIPT : item.first;
		for (int i = 0; i < SlotCount; ++i)
		{
			auto& key = item.second.Array[i];
			if (!key.Dirty)
				continue;
			CGetSetOptions::SetActionShortCutA(action, key.A, i, item.second.m_refData);
			CGetSetOptions::SetActionShortCutB(action, key.B, i, item.second.m_refData);
			key.Dirty = false;
		}
	}
	return CPropertyPage::OnApply();
}
