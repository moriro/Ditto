#include "stdafx.h"
#include "Accels.h"
#include "HotKeys.h"
#include "Options.h"

CAccels::CAccels()
{
	m_handleRepeatKeys = false;
	m_firstMapTick = 0;
	m_activeFirstKey = 0;
	m_checkModifierKeys = true;
}


void CAccels::AddAccel(CAccel a)
{
	m_multiMap.insert(pair<DWORD, CAccel>(a.Key, a));
}

void CAccels::AddAccel(DWORD cmd, DWORD key, DWORD key2, CString refData)
{
	if ((int)key2 <= 0)
	{
		key2 = 0;
	}
	CAccel a(key, cmd, key2, refData);

	m_multiMap.insert(pair<DWORD, CAccel>(key, a));
}

void CAccels::RemoveAll()
{
	m_multiMap.clear();
	CancelSequence();
}

CString CAccels::GetCmdKeyText(DWORD cmd, CString refData)
{
	CString cmdShortcutText;
	for (multimap<DWORD, CAccel>::iterator it = m_multiMap.begin(); it != m_multiMap.end(); ++it)
	{
		if (it->second.Cmd == cmd &&
			(refData == _T("") || it->second.RefData == refData))
		{
			if (it->second.Key != 0)
			{
				cmdShortcutText = CHotKey::GetHotKeyDisplayStatic(it->second.Key);
				if (it->second.Key2 != 0)
				{
					CString cmdShortcutText2 = CHotKey::GetHotKeyDisplayStatic(it->second.Key2);

					if (cmdShortcutText2.GetLength() > 0)
					{
						cmdShortcutText += _T(" - ");
						cmdShortcutText += cmdShortcutText2;
					}
				}
			}
			break;
		}
	}	

	return cmdShortcutText;
}

void CAccels::CancelSequence()
{
	m_activeFirstKey = 0;
	m_firstMapTick = 0;
}

bool CAccels::OnMsg(MSG* msg, CAccel& a, bool* prefix)
{
	a = CAccel();
	if (prefix)
		*prefix = false;
	if (!msg || (msg->message != WM_KEYDOWN && msg->message != WM_SYSKEYDOWN))
		return false;
	if ((msg->lParam & 0x40000000) && !m_handleRepeatKeys)
		return false;
	m_handleRepeatKeys = false;

	const BYTE vk = LOBYTE(msg->wParam);
	// Changing modifiers between strokes must not cancel the sequence.
	if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_LWIN || vk == VK_RWIN)
		return false;
	const DWORD key = MAKEWORD(vk, m_checkModifierKeys ? GetKeyStateModifiers() : 0);
	const auto now = GetTickCount64();
	if (m_activeFirstKey && now - m_firstMapTick < CGetSetOptions::m_doubleKeyStrokeTimeout)
	{
		auto range = m_multiMap.equal_range(m_activeFirstKey);
		CancelSequence();
		for (auto it = range.first; it != range.second; ++it)
		{
			if (it->second.Key2 == key)
			{
				a = it->second;
				return true;
			}
		}
		// Retry a mismatched stroke as a new shortcut.
	}

	CancelSequence();
	auto range = m_multiMap.equal_range(key);
	for (auto it = range.first; it != range.second; ++it)
	{
		if (!it->second.Key2)
			a = it->second;
		else
		{
			m_activeFirstKey = key;
			m_firstMapTick = now;
		}
	}
	if (prefix)
		*prefix = m_activeFirstKey != 0;
	return a.Cmd && !m_activeFirstKey;
}

bool CAccels::ContainsKey(int vKey)
{
	CString cmdShortcutText;
	for (auto it = m_multiMap.begin(); it != m_multiMap.end(); ++it)
	{
		if (LOBYTE(it->second.Key) == vKey || LOBYTE(it->second.Key2) == vKey)
		{
			return true;
		}
	}

	return false;
}

BYTE CAccels::GetKeyStateModifiers()
{
    BYTE m = 0;
    if(GetKeyState(VK_SHIFT) &0x8000)
    {
        m |= HOTKEYF_SHIFT;
    }
    if(GetKeyState(VK_CONTROL) &0x8000)
    {
        m |= HOTKEYF_CONTROL;
    }
    if(GetKeyState(VK_MENU) &0x8000)
    {
        m |= HOTKEYF_ALT;
    }
    if(GetKeyState(VK_LWIN) &0x8000)
    {
        m |= HOTKEYF_EXT;
    }
    if(GetKeyState(VK_RWIN) &0x8000)
    {
        m |= HOTKEYF_EXT;
    }
    return m;
}
