#pragma once
#include"Manager.h"

class CKeyManager : public CManager
{
public:
	CKeyManager(CClientSocket* pClient);
	virtual ~CKeyManager();
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
	BOOL m_bIsWorking;
private:
	HANDLE	m_hWorkThread;
	int sendStartClipboard();
	void SendClipboardData();
	static DWORD WINAPI WorkThread(LPVOID lparam);
	void StarSetClipboard();
};

