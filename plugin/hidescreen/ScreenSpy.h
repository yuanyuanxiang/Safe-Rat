#pragma once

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


struct EnumHwndsPrintData
{
	HDC hDc;
	HDC hDcScreen;
};

class CScreenSpy
{
public:
	CScreenSpy(HDESK temp_g_hDeskint, int biBitCount = 32, bool bIsGray = false, UINT nMaxFrameRate = 50);
	virtual ~CScreenSpy();
	LPVOID getFirstScreen(LPDWORD lpdwBytes);
	LPVOID getNextScreen(LPDWORD lpdwBytes);
	HDESK      g_hDesk;
	LPBITMAPINFO getBitmapInfo();
	UINT getBitmapInfoSize();
	BOOL SimulateCtrlAltDel();
	BOOL SelectDesktop(TCHAR* name);
	BOOL SelectHDESK(HDESK new_desktop);
	BOOL SelectInputWinStation();

	int m_iScreenX;//获取桌面x坐标
	int m_iScreenY;//获取桌面y坐标
	float	fDpiRatio;  //DPI
	int    m_nFullWidth;
	int    m_nFullHeight;
	bool InitIsFalse;
private:
	int    m_biBitCount;
	UINT   m_bAlgorithm;
	UINT   m_nMaxFrameRate;
	bool   m_bIsGray;

	BYTE   m_nIncSize;
	int    m_nScanLine;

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
	DWORD m_dwLastCapture;
	DWORD m_dwSleep;
	CCursorInfo	m_CursorInfo;
	LPBITMAPINFO ConstructBitmapInfo(int biBitCount, int biWidth, int biHeight);
	void WriteChangedBuffer(LPBYTE lpData, int nCount);
	EnumHwndsPrintData data;

	//速度限制
	LARGE_INTEGER nFreq;

	LARGE_INTEGER nBeginTime;

	LARGE_INTEGER nEndTime;

	double time;
};



