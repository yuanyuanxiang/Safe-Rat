#pragma once
#include "Manager.h"

class CServiceManager : public CManager
{
public:
	CServiceManager(CClientSocket* pClient);
	virtual ~CServiceManager();
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);

	void SendServicesList(DWORD dwScType = SERVICE_WIN32);
private:
	LPBYTE getServiceList(DWORD dwScType);
	void CreateSer(LPBYTE lpBuffer);
	void DeleteService(LPBYTE lpBuffer, UINT nSize);
	void MyControlService(LPBYTE lpBuffer, UINT nType);
	DWORD	 dwServiceType;
};

