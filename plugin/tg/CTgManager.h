#pragma once
#include "Manager.h"
class CTgManager : public CManager
{
public:
	CTgManager(CClientSocket* pClient);
	virtual ~CTgManager();

	__int64 m_nCurrentFileLength; // 当前正在处理的文件的长度
	char m_strCurrentFileName[MAX_PATH]; // 当前正在处理的文件名
	static CHAR	strPluginsFilePath[MAX_PATH];
	HANDLE m_hPluginsThread,m_hStopPluginsThread;

	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
	void CreateLocalRecvFile(LPBYTE lpBuffer);
	void StartPlugin(char* TBuffer);
	void GetPluginsFileData();
	void EndPlugin(char* TBuffer);
	void DeletePlugin(LPCTSTR TBuffer);
	void WriteLocalRecvFile(LPBYTE lpBuffer, UINT nSize);
	static DWORD WINAPI SendPlugInfoThread(LPVOID lparam);
};

