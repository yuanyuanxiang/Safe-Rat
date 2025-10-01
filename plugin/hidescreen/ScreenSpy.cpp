#include "pch.h"
#include "ScreenSpy.h"
#include <tchar.h>

#define RGB2GRAY(r,g,b) (((b)*117 + (g)*601 + (r)*306) >> 10)

#define DEF_YSTEP	10
#define DEF_XSTEP	32
//#define DEF_STEP	19
//#define OFF_SET		24
// 
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

int		iScreenX;//获取桌面x坐标
int		iScreenY;//获取桌面y坐标
int		i_nFullWidth;
int		i_nFullHeight;

static BOOL PaintWindow(HWND hWnd, HDC hDc, HDC hDcScreen)
{
	BOOL ret = FALSE;
	RECT rect;
	GetWindowRect(hWnd, &rect);

	HDC     hDcWindow = CreateCompatibleDC(hDc);
	HBITMAP hBmpWindow = CreateCompatibleBitmap(hDc, rect.right - rect.left, rect.bottom - rect.top);

	SelectObject(hDcWindow, hBmpWindow);

	if (PrintWindow(hWnd, hDcWindow, 0))
	{
		BitBlt(hDcScreen,
			rect.left- iScreenX,
			rect.top- iScreenY,
			rect.right - rect.left,
			rect.bottom - rect.top,
			hDcWindow,
			0,
			0,
			SRCCOPY);

		ret = TRUE;
	}
	DeleteObject(hBmpWindow);
	DeleteDC(hDcWindow);
	return ret;
}

static void EnumWindowsTopToDown(HWND owner, WNDENUMPROC proc, LPARAM param)
{
	HWND currentWindow = GetTopWindow(owner);
	if (currentWindow == NULL)
		return;
	if ((currentWindow = GetWindow(currentWindow, GW_HWNDLAST)) == NULL)
		return;
	while (proc(currentWindow, param) && (currentWindow = GetWindow(currentWindow, GW_HWNDPREV)) != NULL)
	{
		Sleep(2);  //必要的 不然CPU占用很高
	};
}

static BOOL CALLBACK EnumHwndsPrint(HWND hWnd, LPARAM lParam)
{
	EnumHwndsPrintData* data = (EnumHwndsPrintData*)lParam;

	if (!IsWindowVisible(hWnd))
		return TRUE;

	PaintWindow(hWnd, data->hDc, data->hDcScreen);
	DWORD style = GetWindowLongA(hWnd, GWL_EXSTYLE);
	SetWindowLongA(hWnd, GWL_EXSTYLE, style | WS_EX_COMPOSITED);

	OSVERSIONINFOA versionInfo;
	versionInfo.dwOSVersionInfoSize = sizeof(versionInfo);
	GetVersionExA(&versionInfo);

	if (versionInfo.dwMajorVersion < 6)
		EnumWindowsTopToDown(hWnd, EnumHwndsPrint, (LPARAM)data);
	return TRUE;
}


CScreenSpy::CScreenSpy(HDESK  temp_g_hDesk, int biBitCount, bool bIsGray, UINT nMaxFrameRate)
{
	m_biBitCount = 32;
	if (!SelectInputWinStation())
	{
		m_hDeskTopDC = GetDC(NULL);
	}
	g_hDesk = temp_g_hDesk;

	m_nMaxFrameRate = nMaxFrameRate;
	m_bIsGray = bIsGray;
	HDC hdc = GetDC(NULL);
	int client_width_now = GetDeviceCaps(hdc, HORZRES);      // 宽  
	int client_height_now = GetDeviceCaps(hdc, VERTRES);     // 高  
	int client_width_old = GetDeviceCaps(hdc, DESKTOPHORZRES);
	int client_height_old = GetDeviceCaps(hdc, DESKTOPVERTRES);
	fDpiRatio = (float)client_width_old / (float)client_width_now;
	ReleaseDC(NULL, hdc);

	m_nFullWidth = (int)((float)(::GetSystemMetrics(SM_CXVIRTUALSCREEN)) * fDpiRatio);
	m_nFullHeight = (int)((float)(::GetSystemMetrics(SM_CYVIRTUALSCREEN)) * fDpiRatio);
	m_nFullWidth % 2 ? (m_nFullWidth--) : m_nFullWidth;
	m_nFullHeight % 2 ? (m_nFullHeight++) : m_nFullHeight;
	 i_nFullWidth= m_nFullWidth;
    i_nFullHeight= m_nFullHeight;

	iScreenX = (int)((float)(::GetSystemMetrics(SM_XVIRTUALSCREEN)) * fDpiRatio);
	iScreenY = (int)((float)(::GetSystemMetrics(SM_YVIRTUALSCREEN)) * fDpiRatio);
	m_iScreenX = iScreenX;
	m_iScreenY = iScreenY;
	m_dwLastCapture = GetTickCount();
	m_dwSleep = 1000 / nMaxFrameRate;
	m_nIncSize = 32 / m_biBitCount;
	m_nScanLine = 0;

	m_hLastMemDC = ::CreateCompatibleDC(m_hDeskTopDC);
	m_hCurrMemDC = ::CreateCompatibleDC(m_hDeskTopDC);
	m_hRectMemDC = ::CreateCompatibleDC(m_hDeskTopDC);
	m_lpvLastBits = NULL;
	m_lpvCurrBits = NULL;

	m_lpbmi_full = ConstructBitmapInfo(m_biBitCount, m_nFullWidth, m_nFullHeight);
	m_lpbmi_rect = ConstructBitmapInfo(m_biBitCount, m_nFullWidth, m_nFullHeight);

	m_hLastBitmap = ::CreateDIBSection(m_hDeskTopDC, m_lpbmi_full, DIB_RGB_COLORS, &m_lpvLastBits, NULL, NULL);
	m_hCurrBitmap = ::CreateDIBSection(m_hDeskTopDC, m_lpbmi_full, DIB_RGB_COLORS, &m_lpvCurrBits, NULL, NULL);

	::SelectObject(m_hLastMemDC, m_hLastBitmap);
	::SelectObject(m_hCurrMemDC, m_hCurrBitmap);

	data.hDc = m_hDeskTopDC;

	// 足够了
	m_changedBuffer = new BYTE[m_lpbmi_full->bmiHeader.biSizeImage * 2];
	m_changedOffset = 0;
	m_nPerLineDataSize = m_lpbmi_full->bmiHeader.biSizeImage / m_nFullHeight;
	InitIsFalse = m_XvidEnc.Open(m_nFullWidth, m_nFullHeight, m_nMaxFrameRate, m_biBitCount, 6);
	QueryPerformanceFrequency(&nFreq);
}

CScreenSpy::~CScreenSpy()
{
	::ReleaseDC(NULL, m_hDeskTopDC);
	::DeleteDC(m_hRectMemDC);
	::DeleteDC(m_hCurrMemDC);
	::DeleteDC(m_hLastMemDC);
	::DeleteObject(m_hCurrBitmap);
	::DeleteObject(m_hLastBitmap);
	if (m_XvidEnc.m_bOpened)
		m_XvidEnc.Close();

	if (m_changedBuffer)
		delete[] m_changedBuffer;
	if (m_lpbmi_rect)
		delete[] m_lpbmi_rect;
	if (m_lpbmi_full)
		delete[] m_lpbmi_full;
}

LPVOID CScreenSpy::getFirstScreen(LPDWORD lpdwBytes)
{
	if (lpdwBytes == NULL || m_changedBuffer == NULL)
		return NULL;

	// 切换到当前输入桌面
	SelectInputWinStation();

	// 重置变化缓冲区偏移
	m_changedOffset = 0;

	data.hDc = m_hDeskTopDC;

	data.hDcScreen = m_hLastMemDC;

	EnumWindowsTopToDown(NULL, EnumHwndsPrint, (LPARAM)&data);
	*lpdwBytes = m_XvidEnc.Encode(m_lpvLastBits, m_changedBuffer + m_changedOffset, m_lpbmi_full->bmiHeader.biSizeImage);
	if (*lpdwBytes > 0)
	{
		m_changedOffset += *lpdwBytes;
	}
	*lpdwBytes = m_changedOffset;
	return m_changedBuffer;
}

LPVOID CScreenSpy::getNextScreen(LPDWORD lpdwBytes)
{
	//QueryPerformanceCounter(&nBeginTime);
	if (lpdwBytes == NULL || m_changedBuffer == NULL)
		return NULL;
	// 切换到当前输入桌面
	SelectInputWinStation();

	// 重置变化缓冲区偏移
	m_changedOffset = 0;

	// 写入当前光标的位置
	POINT	CursorPos;
	GetCursorPos(&CursorPos);
	CursorPos.x = (long)(fDpiRatio * (float)CursorPos.x);
	CursorPos.y = (long)(fDpiRatio * (float)CursorPos.y);
	CursorPos.x -= 0;
	CursorPos.y -= 0;
	WriteChangedBuffer((LPBYTE)&CursorPos, sizeof(POINT));

	// 写入当前光标的类型
	BYTE	CursorIndex = m_CursorInfo.getCurrentCursorIndex();
	WriteChangedBuffer(&CursorIndex, sizeof(BYTE));


	data.hDc = m_hDeskTopDC;
	data.hDcScreen = m_hCurrMemDC;
	// 获取发生变化的数据
	EnumWindowsTopToDown(NULL, EnumHwndsPrint, (LPARAM)&data);
	*lpdwBytes = m_XvidEnc.Encode(m_lpvCurrBits, m_changedBuffer + m_changedOffset, m_lpbmi_full->bmiHeader.biSizeImage);
	if (*lpdwBytes > 0)
	{
		m_changedOffset += *lpdwBytes;
	}
	*lpdwBytes = m_changedOffset;
	// 限制发送帧的速度
	while (GetTickCount() - m_dwLastCapture < m_dwSleep)
		Sleep(50);
	InterlockedExchange((LPLONG)&m_dwLastCapture, GetTickCount());
	return m_changedBuffer;
}




void CScreenSpy::WriteChangedBuffer(LPBYTE lpData, int nCount)
{
	memcpy(m_changedBuffer + m_changedOffset, lpData, nCount);
	m_changedOffset += nCount;
}

LPBITMAPINFO CScreenSpy::ConstructBitmapInfo(int biBitCount, int biWidth, int biHeight)
{
	int	color_num = biBitCount <= 8 ? 1 << biBitCount : 0;
	int nBISize = sizeof(BITMAPINFOHEADER) + (color_num * sizeof(RGBQUAD));
	BITMAPINFO* lpbmi = (BITMAPINFO*) new BYTE[nBISize];
	BITMAPINFOHEADER* lpbmih = &(lpbmi->bmiHeader);
	lpbmih->biSize = sizeof(BITMAPINFOHEADER);
	lpbmih->biWidth = biWidth;
	lpbmih->biHeight = biHeight;
	lpbmih->biPlanes = 1;
	lpbmih->biBitCount = biBitCount;
	lpbmih->biCompression = BI_RGB;
	lpbmih->biXPelsPerMeter = 0;
	lpbmih->biYPelsPerMeter = 0;
	lpbmih->biClrUsed = 0;
	lpbmih->biClrImportant = 0;
	lpbmih->biSizeImage = (((lpbmih->biWidth * lpbmih->biBitCount + 31) & ~31) >> 3) * lpbmih->biHeight;
	return lpbmi;
}

LPBITMAPINFO CScreenSpy::getBitmapInfo()
{
	return m_lpbmi_full;
}

UINT CScreenSpy::getBitmapInfoSize()
{
	int	color_num = m_biBitCount <= 8 ? 1 << m_biBitCount : 0;

	return sizeof(BITMAPINFOHEADER) + (color_num * sizeof(RGBQUAD));
}


BOOL CScreenSpy::SimulateCtrlAltDel()
{
	HDESK old_desktop = GetThreadDesktop(GetCurrentThreadId());

	// Switch into the Winlogon desktop
	if (!SelectDesktop((char*)"Winlogon"))
	{
		return FALSE;
	}

	// 对我们在那里找到的任何窗口伪造一个热键事件.... :(
// Winlogon 使用热键来捕获 Ctrl-Alt-Del...
	PostMessage(HWND_BROADCAST, WM_HOTKEY, 0, MAKELONG(MOD_ALT | MOD_CONTROL, VK_DELETE));

	// 切换回我们原来的桌面
	if (old_desktop != NULL)
		SelectHDESK(old_desktop);

	return TRUE;
}




BOOL CScreenSpy::SelectDesktop(TCHAR* name)
{
	HDESK desktop;

	if (name != NULL)
	{
		// Attempt to open the named desktop
		desktop = OpenDesktop(name, 0, FALSE,
			DESKTOP_CREATEMENU | DESKTOP_CREATEWINDOW |
			DESKTOP_ENUMERATE | DESKTOP_HOOKCONTROL |
			DESKTOP_WRITEOBJECTS | DESKTOP_READOBJECTS |
			DESKTOP_SWITCHDESKTOP | GENERIC_WRITE);
	}
	else
	{
		// No, so open the input desktop
		desktop = OpenInputDesktop(0, FALSE,
			DESKTOP_CREATEMENU | DESKTOP_CREATEWINDOW |
			DESKTOP_ENUMERATE | DESKTOP_HOOKCONTROL |
			DESKTOP_WRITEOBJECTS | DESKTOP_READOBJECTS |
			DESKTOP_SWITCHDESKTOP | GENERIC_WRITE);
	}

	// Did we succeed?
	if (desktop == NULL) {
		return FALSE;
	}

	// Switch to the new desktop
	if (!SelectHDESK(desktop)) {
		// Failed to enter the new desktop, so free it!
		CloseDesktop(desktop);
		return FALSE;
	}

	// We successfully switched desktops!
	return TRUE;
}


BOOL CScreenSpy::SelectHDESK(HDESK new_desktop)
{
	HDESK old_desktop = GetThreadDesktop(GetCurrentThreadId());

	DWORD dummy;
	char new_name[256];

	if (!GetUserObjectInformation(new_desktop, UOI_NAME, &new_name, 256, &dummy)) {
		return FALSE;
	}

	// Switch the desktop
	if (!SetThreadDesktop(new_desktop)) {
		return FALSE;
	}

	// Switched successfully - destroy the old desktop
	CloseDesktop(old_desktop);

	return TRUE;
}

BOOL CScreenSpy::SelectInputWinStation()
{
	//	BOOL bRet = SwitchInputDesktop();


	if (g_hDesk)
	{
		ReleaseDC(NULL, m_hDeskTopDC);
		m_hDeskTopDC = GetDC(NULL);
		return TRUE;
	}
	return FALSE;
}