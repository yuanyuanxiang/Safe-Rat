#include "pch.h"
#include "Public.h"
#include "RegEditEx.h"

bool      CPublic::g_bServiceExit = false;  // 全局卸载标志 
bool	  CPublic::g_Mov = false;


/***********************************************************/
// 要区分多用户安装配置文件 需要创建唯一注册表键项
/***********************************************************/
bool SetREGInfo(char*Vname,LPTSTR lpBuffer)
{
	char				szPcName[512] = {0};
	DWORD				dwNameLen = 512;

	if (!GetComputerNameA(szPcName, &dwNameLen)) 
		lstrcpyA(szPcName,"UnKnow");

	char	strSubKey[1024];
	memset(strSubKey, 0, sizeof(strSubKey));
	wsprintf(strSubKey, "SOFTWARE\\%s\\", szPcName);

	return WriteRegEx(HKEY_CURRENT_USER, strSubKey, Vname , REG_SZ, (char *)lpBuffer, lstrlen(lpBuffer), 0) ?true:false;
}

char* GetREGInfo(char*Vname)
{
	static char lpBuffer[1024];
	memset(lpBuffer ,0, 1024);
	UINT uSize = 1024;
	char  szPcName[512] = {0};
	DWORD dwNameLen = 512;
	if (!GetComputerNameA(szPcName, &dwNameLen)) 
		lstrcpyA(szPcName,"UnKnow");

	char	strSubKey[1024];
	memset(strSubKey, 0, sizeof(strSubKey));
	wsprintf(strSubKey, "SOFTWARE\\%s\\", szPcName);

	ReadRegEx(HKEY_CURRENT_USER, strSubKey, Vname, REG_SZ, lpBuffer, NULL, uSize, 0);
	return lpBuffer;
}
