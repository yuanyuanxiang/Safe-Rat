#include "pch.h"
#include "ScreenManager.h"
#include <WinUser.h> // BlockInput
#include <stdio.h>
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
CScreenQuickManager::CScreenQuickManager(CClientSocket* pClient) :CManager(pClient)
{
	m_biBitCount = 32;
	m_pScreenSpy = new CScreenSpy(32);
	m_bIsWorking = true;
	m_bIsBlankScreen = false;
	m_bIsBlockInput = false;
	m_bIsCaptureLayer = false;
	m_hDeskTopDC = GetDC(NULL);
	m_oldwidth = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
	m_oldheigh = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);

	m_hWorkThread = (HANDLE)MyCreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)WorkThread, this, 0, 0,true);
	m_hBlankThread = (HANDLE)MyCreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ControlThread, this,0,0,true);
}

CScreenQuickManager::~CScreenQuickManager()
{
	m_oldwidth = 0;
	m_oldheigh = 0;
	InterlockedExchange((LPLONG)&m_bIsBlankScreen, false);
	InterlockedExchange((LPLONG)&m_bIsWorking, false);
	WaitForSingleObject(m_hWorkThread, INFINITE);
	WaitForSingleObject(m_hBlankThread, INFINITE);
	CloseHandle(m_hWorkThread);
	CloseHandle(m_hBlankThread);
	ReleaseDC(NULL, m_hDeskTopDC);
	SAFE_DELETE(m_pScreenSpy);
}

void CScreenQuickManager::ResetScreen(int biBitCount)
{
	m_bIsWorking = false;
	WaitForSingleObject(m_hWorkThread, INFINITE);
	CloseHandle(m_hWorkThread);
	SAFE_DELETE(m_pScreenSpy);
	m_pScreenSpy = new CScreenSpy();
	if (!m_pScreenSpy->InitIsFalse)
	{
		SAFE_DELETE(m_pScreenSpy);
		m_pScreenSpy = new CScreenSpy();
	}
	m_pScreenSpy->setCaptureLayer(m_bIsCaptureLayer);
	m_biBitCount = 32;
	m_hWorkThread = (HANDLE)MyCreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)WorkThread, this, 0, NULL,true);
}

void CScreenQuickManager::OnReceive(LPBYTE lpBuffer, UINT nSize)
{

	switch (lpBuffer[0])
	{
	case COMMAND_FLUSH_QUICK:
		ResetScreen(32);
		break;
	case COMMAND_SCREEN_CONTROL_QUICK:
	{
		// 远程仍然可以操作
		BlockInput(false);
		ProcessCommand(lpBuffer + 1, nSize - 1);
		BlockInput(m_bIsBlockInput);
	}
	break;
	case COMMAND_NEXT_QUICK:
		// 通知内核远程控制端对话框已打开，WaitForDialogOpen可以返回
		NotifyDialogIsOpen();
		break;
	case COMMAND_SCREEN_RESET_QUICK:
		ResetScreen(*(LPBYTE)&lpBuffer[1]);
		break;
	case COMMAND_SCREEN_CTRL_ALT_DEL_QUICK:
		m_pScreenSpy->SimulateCtrlAltDel();
		break;
	case COMMAND_SCREEN_BLOCK_INPUT_QUICK: //ControlThread里锁定
		memcpy(&m_bIsBlockInput, lpBuffer + 1, sizeof(bool));
		BlockInput(m_bIsBlockInput);
		break;
	case COMMAND_SCREEN_BLANK_QUICK:
		memcpy(&m_bIsBlankScreen, lpBuffer + 1, sizeof(bool));
		break;
	case COMMAND_SCREEN_CAPTURE_LAYER_QUICK:
		memcpy(&m_bIsCaptureLayer, lpBuffer + 1, sizeof(bool));
		m_pScreenSpy->setCaptureLayer(m_bIsCaptureLayer);
		break;
	case COMMAND_SCREEN_GET_CLIPBOARD_QUICK:
		SendLocalClipboard();
		break;
	case COMMAND_SCREEN_SET_CLIPBOARD_QUICK:
		UpdateLocalClipboard((char*)lpBuffer + 1, nSize - 1);
		break;
	default:
		break;
	}
}

void CScreenQuickManager::sendBITMAPINFO()
{
	DWORD	dwBytesLength = 1 + m_pScreenSpy->getBitmapInfoSize();
	LPBYTE	lpBuffer = new BYTE[dwBytesLength];
	lpBuffer[0] = TOKEN_BITMAPINFO;
	memcpy(lpBuffer + 1, m_pScreenSpy->getBitmapInfo(), dwBytesLength - 1);
	Send(lpBuffer, dwBytesLength);
	SAFE_DELETE_AR(lpBuffer);
}

void CScreenQuickManager::sendsize()
{
	RECT m_rect;
	m_rect.left = m_pScreenSpy->iScreenX;
	m_rect.top = m_pScreenSpy->iScreenY;
	m_rect.right = m_pScreenSpy->m_nFullWidth;
	m_rect.bottom = m_pScreenSpy->m_nFullHeight;
	LPBYTE	lpBuffer = new BYTE[sizeof(RECT) + 1];
	lpBuffer[0] = TOKEN_SIZE_QUICK;
	memcpy(lpBuffer + 1, &m_rect, sizeof(RECT));
	Send(lpBuffer, sizeof(RECT) + 1);
	SAFE_DELETE_AR(lpBuffer);
}

void CScreenQuickManager::sendFirstScreen()
{
	LPVOID	lpFirstScreen = NULL;
	DWORD	dwBytes;
	lpFirstScreen = m_pScreenSpy->getFirstScreen(&dwBytes);
	if (dwBytes == 0 || !lpFirstScreen)
		return;

	DWORD	dwBytesLength = 1 + dwBytes;
	LPBYTE	lpBuffer = new BYTE[dwBytesLength];
	if (lpBuffer == NULL || dwBytesLength == 0)
		return;

	lpBuffer[0] = TOKEN_FIRSTSCREEN_QUICK;
	memcpy(lpBuffer + 1, lpFirstScreen, dwBytes);

	Send(lpBuffer, dwBytesLength);
	delete[] lpBuffer;
}

void CScreenQuickManager::sendNextScreen()
{
	LPVOID	lpNetScreen = NULL;
	DWORD	dwBytes;
	lpNetScreen = m_pScreenSpy->getNextScreen(&dwBytes);

	if (dwBytes == 0 || !lpNetScreen)
		return;
	DWORD	dwBytesLength = 1 + dwBytes;
	LPBYTE	lpBuffer = new BYTE[dwBytesLength];
	if (!lpBuffer)
		return;
	lpBuffer[0] = TOKEN_NEXTSCREEN_QUICK;
	memcpy(lpBuffer + 1, (const char*)lpNetScreen, dwBytes);
	Send(lpBuffer, dwBytesLength);
	SAFE_DELETE_AR(lpBuffer);
}

unsigned CScreenQuickManager::WorkThread(LPVOID lparam)
{
	CScreenQuickManager* pThis = (CScreenQuickManager*)lparam;

	pThis->sendBITMAPINFO();
	// 等控制端对话框打开
	if (pThis->m_bIsWorking) 	pThis->WaitForDialogOpen();
	pThis->sendsize();
	pThis->sendFirstScreen();
	pThis->m_bIsWorking = true;
	try // 控制端强制关闭时会出错
	{
		while (pThis->m_bIsWorking)
		{
			pThis->sendNextScreen();
		}
	}
	catch (...) {};

	return 0;
}

// 创建这个线程主要是为了保持一直黑屏
unsigned CScreenQuickManager::ControlThread(LPVOID lparam)
{
	static	bool bIsScreenBlanked = false;
	CScreenQuickManager* pThis = (CScreenQuickManager*)lparam;

	while (pThis->IsConnect())
	{
		if (pThis->m_bIsBlankScreen)
		{
			SystemParametersInfo(SPI_SETPOWEROFFACTIVE, 1, NULL, 0);
			PostMessage(HWND_BROADCAST, WM_SYSCOMMAND, SC_MONITORPOWER, (LPARAM)2);
			bIsScreenBlanked = true;
		}
		else
		{
			if (bIsScreenBlanked)
			{
				SystemParametersInfo(SPI_SETPOWEROFFACTIVE, 0, NULL, 0);
				PostMessage(HWND_BROADCAST, WM_SYSCOMMAND, SC_MONITORPOWER, (LPARAM)-1);
				// 				SendMessage(HWND_BROADCAST, WM_SYSCOMMAND, SC_MONITORPOWER, (LPARAM)-1);
				bIsScreenBlanked = false;
			}
		}
		BlockInput(pThis->m_bIsBlockInput);
		// 分辨率大小改变了
		if (pThis->IsMetricsChange() && pThis->m_bIsWorking)
		{
			pThis->ResetScreen(pThis->GetCurrentPixelBits());
			Sleep(2000);
		}


		Sleep(10);
	}
	BlockInput(false);

	return -1;
}



void CScreenQuickManager::ProcessCommand(LPBYTE lpBuffer, UINT nSize)
{

	if (nSize % sizeof(MSG) != 0)
		return;

	m_pScreenSpy->SwitchInputDesktop();

	// 命令个数
	int	nCount = nSize / sizeof(MSG);

	
	// 处理多个命令
	for (int i = 0; i < nCount; i++)
	{
		MSG	*pMsg = (MSG *)(lpBuffer + i * sizeof(MSG));

		DWORD dx = 65535.0f / (GetDeviceCaps(m_hDeskTopDC, DESKTOPHORZRES) - 1) * pMsg->pt.x;
		DWORD dy = 65535.0f / (GetDeviceCaps(m_hDeskTopDC, DESKTOPVERTRES) - 1) * pMsg->pt.y;

		switch (pMsg->message)
		{
		case WM_MOUSEMOVE:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MOVE, dx, dy, 0, 0);
			break;
		case WM_LBUTTONDOWN:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTDOWN, dx, dy, 0, 0);
			break;
		case WM_LBUTTONUP:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTUP, dx, dy, 0, 0);
			break;
		case WM_RBUTTONDOWN:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_RIGHTDOWN, dx, dy, 0, 0);
		case WM_RBUTTONUP:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_RIGHTUP, dx, dy, 0, 0);
			break;
		case WM_LBUTTONDBLCLK:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, dx, dy, 0, 0);
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP, dx, dy, 0, 0);
			break;
		case WM_RBUTTONDBLCLK:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_RIGHTDOWN | MOUSEEVENTF_RIGHTUP, dx, dy, 0, 0);
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_RIGHTDOWN | MOUSEEVENTF_RIGHTUP, dx, dy, 0, 0);
			break;
		case WM_MBUTTONDOWN:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MIDDLEDOWN, dx, dy, 0, 0);
			break;
		case WM_MBUTTONUP:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MIDDLEUP, dx, dy, 0, 0);
			break;
		case WM_MBUTTONDBLCLK:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MIDDLEDOWN | MOUSEEVENTF_MIDDLEUP, dx, dy, 0, 0);
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_MIDDLEDOWN | MOUSEEVENTF_MIDDLEUP, dx, dy, 0, 0);
			break;
		case WM_MOUSEWHEEL:
			mouse_event(MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_WHEEL, dx, dy, GET_WHEEL_DELTA_WPARAM((UINT)(pMsg->wParam)), 0);
			break;
		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:
			if (pMsg->wParam == VK_LEFT || pMsg->wParam == VK_RIGHT || pMsg->wParam == VK_UP || pMsg->wParam == VK_DOWN)
				keybd_event(pMsg->wParam, MapVirtualKey(pMsg->wParam, 0), KEYEVENTF_EXTENDEDKEY, 0);
			else
				keybd_event(pMsg->wParam, MapVirtualKey(pMsg->wParam, 0), 0, 0);
			break;
		case WM_KEYUP:
		case WM_SYSKEYUP:
			if (pMsg->wParam == VK_LEFT || pMsg->wParam == VK_RIGHT || pMsg->wParam == VK_UP || pMsg->wParam == VK_DOWN)
				keybd_event(pMsg->wParam, MapVirtualKey(pMsg->wParam, 0), KEYEVENTF_EXTENDEDKEY|KEYEVENTF_KEYUP, 0);
			else
				keybd_event(pMsg->wParam, MapVirtualKey(pMsg->wParam, 0), KEYEVENTF_KEYUP, 0);
			break;
		default:
			break;
		}
	}
}

void CScreenQuickManager::UpdateLocalClipboard(char* buf, int len)
{
	if (!::OpenClipboard(NULL))
		return;

	::EmptyClipboard();
	HGLOBAL hglbCopy = GlobalAlloc(GMEM_MOVEABLE, len);
	if (hglbCopy != NULL) {
		// Lock the handle and copy the text to the buffer.  
		LPTSTR lptstrCopy = (LPTSTR)GlobalLock(hglbCopy);
		memcpy(lptstrCopy, buf, len);
		GlobalUnlock(hglbCopy);          // Place the handle on the clipboard.  
		SetClipboardData(CF_TEXT, hglbCopy);
		GlobalFree(hglbCopy);
	}
	CloseClipboard();
}

void CScreenQuickManager::SendLocalClipboard()
{
	if (!::OpenClipboard(NULL))
		return;
	HGLOBAL hglb = GetClipboardData(CF_TEXT);
	if (hglb == NULL)
	{
		::CloseClipboard();
		return;
	}
	int	nPacketLen = int(GlobalSize(hglb)) + 1;
	LPSTR lpstr = (LPSTR)GlobalLock(hglb);
	LPBYTE	lpData = new BYTE[nPacketLen];
	lpData[0] = TOKEN_CLIPBOARD_TEXT_QUICK;
	memcpy(lpData + 1, lpstr, nPacketLen - 1);
	::GlobalUnlock(hglb);
	::CloseClipboard();
	Send(lpData, nPacketLen);
	delete[] lpData;
}

// 屏幕分辨率是否发生改变
bool CScreenQuickManager::IsMetricsChange()
{
	if ((m_oldwidth != ::GetSystemMetrics(SM_CXVIRTUALSCREEN)) || (m_oldheigh != ::GetSystemMetrics(SM_CYVIRTUALSCREEN)))
	{
		if (m_oldwidth == 0 || m_oldheigh == 0)
		{
			return false;
		}
		m_oldwidth = ::GetSystemMetrics(SM_CXVIRTUALSCREEN);
		m_oldheigh = ::GetSystemMetrics(SM_CYVIRTUALSCREEN);
		return true;
	}

	return false;
}

bool CScreenQuickManager::IsConnect()
{
	return (m_pClient->IsRunning()) ? true : false;
}

int CScreenQuickManager::GetCurrentPixelBits()
{
	return m_biBitCount;
}