#pragma once
#include "TcpSocket.h"
class CManager
{
	friend class CClientSocket;
public:
	CManager(CClientSocket *pClient);
	~CManager(void);
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
	int Send(LPBYTE lpData, UINT nSize);
	CClientSocket	*m_pClient;
	HANDLE		m_hEventDlgOpen;
	void WaitForDialogOpen();
	void NotifyDialogIsOpen();
	BOOL IsConnect();
	PBYTE GetBuffer(UINT nPos);
};

