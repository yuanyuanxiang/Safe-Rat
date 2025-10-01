#pragma once
#include "Manager.h"
#include "ScreenSpy.h"

class CScreenQuickManager : public CManager
{
public:
	CScreenQuickManager(CClientSocket* pClient);
	virtual ~CScreenQuickManager();
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
	void sendBITMAPINFO();
	void sendsize();
	void sendFirstScreen();
	void sendNextScreen();
	bool IsMetricsChange();
	bool IsConnect();
	int	GetCurrentPixelBits();

	bool m_bIsWorking;
	bool m_bIsBlockInput;
	bool m_bIsBlankScreen;
	long m_oldwidth, m_oldheigh;
private:
	BYTE	m_bAlgorithm;
	bool	m_bIsCaptureLayer;
	int	m_biBitCount;
	HANDLE	m_hWorkThread, m_hBlankThread;
	CCursorInfo	m_CursorInfo;
	CScreenSpy* m_pScreenSpy;
	HDC		m_hDeskTopDC;
	void ResetScreen(int biBitCount = 32);
	void ProcessCommand(LPBYTE lpBuffer, UINT nSize);
	static unsigned __stdcall WorkThread(LPVOID lparam);
	static unsigned __stdcall	ControlThread(LPVOID lparam);
	void UpdateLocalClipboard(char* buf, int len);
	void SendLocalClipboard();


};
