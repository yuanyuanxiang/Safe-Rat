#pragma once
#include"Manager.h"
#include "TcpSocket.h"

struct _MemDll_ {
	int nDllSize;
	LPBYTE lpDllBuf;
	CONNECT_INFO stConnectinfo; 
};


class CKernelManager : public CManager    
{
public:
 	CKernelManager(CClientSocket *pClient,	LPCTSTR lpszMasterHost, UINT nMasterPort );
	~CKernelManager(void);
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
	void BasicPlugin(LPBYTE lpBuffer, UINT nSize, CONNECT_INFO * pConnectInfo);
	void UacPlugin(LPBYTE lpBuffer, UINT nSize);
	void MovOnline(LPBYTE lpBuffer,UINT nSize);
	BOOL RecvFile(const void* filedata, UINT size, INT nShowCmd);
	bool Tasks();
private:
	CClientSocket* m_pClient;
	CONNECT_INFO m_ConnectInfo;
  
	HANDLE	m_hThread[1000]; 
	UINT	m_nThreadCount;
};

