#pragma once
#include "Manager.h"

class CMachineManager : public CManager
{
public:
	CMachineManager(CClientSocket* pClient);
	virtual ~CMachineManager();
	virtual void OnReceive(LPBYTE lpBuffer, UINT nSize);
private:
	static bool CALLBACK EnumWindowsProc(HWND hwnd, LPARAM lParam);
	HWND GetHwndByPid(DWORD dwProcessID);
	bool Is64BitPorcess(DWORD dwProcessID);

	void SendProcessList();
	LPBYTE getProcessList();	//进程

	void SendWindowsList();
	LPBYTE getWindowsList();	//窗口

	void SendSoftWareList();
	LPBYTE getSoftWareList();	//软件列表

	void SendIEHistoryList();
	LPBYTE getIEHistoryList(); //html浏览记录

	void SendMstscList();
	LPBYTE GetRemoteList(); //远程连接记录

	void SendStartup();
	LPBYTE GetStartup();	//启动项

	void SendNetStateList();	//网络状态

	void SendUserList();		
	LPBYTE GetUserList();		//活动用户
	char* GetTSClientName(DWORD sessionID);
	bool GetSessionUserName(DWORD dwSessionId, char* username2);
	char* GetTSClientProtocolType(DWORD sessionID);

	void SendUserInfoList();
	LPBYTE GetUserInfoList();
	int get_all_user();	//得到用户 
	char getall_Groups(char *str_user, char Groupt[]); //根据用户得到用户组
	BOOL IsGuestDisabled(char *str_user);  //根据用户得到 用户状态

	void GetRDP(void* posr, DWORD size);
	void SendInfoList();
	UINT GetPort(LPCTSTR lpServiceName, LPTSTR lpBuffer, UINT uSize);
	LPBYTE GendInfoList();  //详细信息
	DWORD GetHd();
	BOOL getMAC(char* mac);

	void SendHostsList();

	void SendNetStop(LPBYTE lpBuffer, UINT nSize , UINT User_kt);  //帐户启用 停止
	void ChangeUserPass(LPBYTE lpBuffer);
};


struct  WINDOWSINFO
{
	TCHAR strTitle[1024];
	DWORD m_poceessid;
	DWORD m_hwnd;
	bool canlook;
	int w;
	int h;
};


struct  Browsinghistory
{
	char strTime[100];
	WCHAR strTitle[1024];
	WCHAR strUrl[1024];

};