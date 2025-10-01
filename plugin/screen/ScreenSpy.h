#pragma once
#include <windows.h>
#include "../../common/CursorInfo.h"
#include "XvidEnc.h"



#ifdef _WIN64

#ifdef _DEBUG
#pragma comment(lib, "xvid_64_d.lib")

#else
#pragma comment(lib, "xvid_64.lib")

#endif


#else

#ifdef _DEBUG
#pragma comment(lib, "xvid_32_d.lib")

#else
#pragma comment(lib, "xvid_32.lib")

#endif
#endif

class CScreenSpy
{
public:
	CScreenSpy(int biBitCount = 32, bool bIsGray = false, UINT nMaxFrameRate = 50);
	virtual ~CScreenSpy();
	LPVOID getFirstScreen(LPDWORD lpdwBytes);
	LPVOID getNextScreen(LPDWORD lpdwBytes);

	LPBITMAPINFO getBitmapInfo();
	UINT getBitmapInfoSize();
	void setCaptureLayer(BOOL bIsCaptureLayer);
	BOOL SimulateCtrlAltDel();
	BOOL SelectDesktop(TCHAR* name);
	BOOL SelectHDESK(HDESK new_desktop);
	bool SwitchInputDesktop();
	HWND m_hDeskTopWnd;
	int iScreenX;//获取桌面x坐标
	int iScreenY;//获取桌面y坐标
	float	fDpiRatio;  //DPI
	int    m_nFullWidth;
	int    m_nFullHeight;
	bool InitIsFalse;
private:
	int    m_biBitCount;
	DWORD  m_dwBitBltRop;
	UINT   m_bAlgorithm;
	UINT   m_nMaxFrameRate;
	bool   m_bIsGray;

	BYTE   m_nIncSize;
	int    m_nScanLine;

	DWORD m_dwLastCapture;
	DWORD m_dwSleep;

	HDC    m_hDeskTopDC;
	HDC    m_hLastMemDC;
	HDC    m_hCurrMemDC;
	HDC    m_hRectMemDC;
	LPVOID m_lpvLastBits;
	LPVOID m_lpvCurrBits;
	LPVOID m_lpvRectBits;
	CXvidEnc m_XvidEnc;
	LPBITMAPINFO m_lpbmi_full;
	LPBITMAPINFO m_lpbmi_rect;
	HBITMAP m_hLastBitmap;
	HBITMAP m_hCurrBitmap;
	HBITMAP m_hRectBitmap;

	LPBYTE m_changedBuffer;
	UINT   m_changedOffset;
	int    m_nPerLineDataSize;

	CCursorInfo	m_CursorInfo;
	LPBITMAPINFO ConstructBitmapInfo(int biBitCount, int biWidth, int biHeight);
	void WriteChangedBuffer(LPBYTE lpData, int nCount);

	BOOL SelectInputWinStation();



	//速度限制
	LARGE_INTEGER nFreq;

	LARGE_INTEGER nBeginTime;

	LARGE_INTEGER nEndTime;

	double time;
};
