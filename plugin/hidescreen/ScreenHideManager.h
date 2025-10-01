#pragma once
#include "Manager.h"
#include "ScreenSpy.h"


class CScreenHideManager : public CManager
{
public:

	CScreenHideManager(CClientSocket* pClient);
	virtual ~CScreenHideManager();
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
	void sendBITMAPINFO();
	void sendsize();
	void sendFirstScreen();
	void sendNextScreen();
	bool IsMetricsChange();
	bool IsConnect();
	int	GetCurrentPixelBits();

	bool m_bIsWorking;
	long m_oldwidth, m_oldheigh;
private:
	BYTE	m_bAlgorithm;
	bool	m_bIsCaptureLayer;
	int		m_biBitCount;
	HANDLE	m_hWorkThread, m_hBlankThread;
	CCursorInfo	m_CursorInfo;
	CScreenSpy* m_pScreenSpy;
	void ResetScreen(int biBitCount=32);
	void ProcessCommand(LPBYTE lpBuffer, UINT nSize);
	static unsigned __stdcall WorkThread(LPVOID lparam);
	static unsigned __stdcall	ControlThread(LPVOID lparam);
	void UpdateLocalClipboard(char* buf, int len);
	void SendLocalClipboard();
	void MyCreateProcess(char* path ,char* command);
	POINT		point;
	POINT      lastPoint;
	BOOL       lmouseDown ;
	HWND       hResMoveWindow ;
	LRESULT    resMoveType ;

};

