// ShellManager.cpp: implementation of the CShellManager class.
//
//////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "ServiceManager.h"

//////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////


CServiceManager::CServiceManager(CClientSocket* pClient) : CManager(pClient)
{
	//打开控制窗体
	BYTE	bToken = TOKEN_SERVER_START;
	Send((LPBYTE)&bToken, 1);


}

CServiceManager::~CServiceManager()
{

}

void CServiceManager::OnReceive(LPBYTE lpBuffer, UINT nSize)
{
	switch (lpBuffer[0])
	{
	case COMMAND_SERVICE_LIST:
		SendServicesList();						//发送服务列表
		break;
	case  SERVICE_WIN32:						//发送WIN32类型的
		SendServicesList(SERVICE_WIN32);
		break;
	case  SERVICE_KERNEL_DRIVER:				//发送驱动类型的
		SendServicesList(SERVICE_KERNEL_DRIVER);
		break;
	case COMMAND_DELETESERVERICE:				//删除
		DeleteService((LPBYTE)lpBuffer + 1, nSize - 1);
		break;
	case COMMAND_STARTSERVERICE:				//启动
		MyControlService((LPBYTE)lpBuffer + 1, 0);
		break;
	case COMMAND_STOPSERVERICE:					//停止
		MyControlService((LPBYTE)lpBuffer + 1, 1);
		break;
	case COMMAND_PAUSESERVERICE:				//暂停
		MyControlService((LPBYTE)lpBuffer + 1, 2);
		break;
	case COMMAND_CONTINUESERVERICE:				//恢复
		MyControlService((LPBYTE)lpBuffer + 1, 3);
		break;
	case COMMAND_CREATSERVERICE:
		CreateSer((LPBYTE)lpBuffer + 1);
		break;
	default:
		break;
	}
}
void CServiceManager::CreateSer(LPBYTE lpBuffer)
{
	SC_HANDLE sc;
	SC_HANDLE server;
	BOOL result = FALSE;
	char* servername = (char*)lpBuffer;
	char* ShowName = (char*)lpBuffer + strlen(servername) + 1;
	char* path = (char*)lpBuffer + strlen(servername) + strlen(ShowName) + 2;

	sc = OpenSCManagerA(NULL, NULL, SC_MANAGER_CREATE_SERVICE);
	if (sc)
	{
		server = CreateServiceA(sc, servername, ShowName, SC_MANAGER_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS | SERVICE_INTERACTIVE_PROCESS, SERVICE_AUTO_START, SERVICE_ERROR_NORMAL, path, NULL, NULL, NULL, NULL, NULL);
		if (server)
		{
			result = TRUE;
			CloseServiceHandle(server);
		}
		CloseServiceHandle(sc);
	}

	if (result)
	{
		SendServicesList();
	}
}
void CServiceManager::SendServicesList(DWORD dwScType)
{
	LPBYTE	lpBuffer = getServiceList(dwScType);
	if (lpBuffer == NULL)
		return;

	Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);
}

LPBYTE CServiceManager::getServiceList(DWORD dwScType)
{
	LPBYTE	 lpBuffer = NULL;
	DWORD	 dwOffset = 0;
	DWORD	 dwLength = 1024 * 8;
	char     strState[100], strStartType[100], lpDescription[1024];


	LPENUM_SERVICE_STATUS lpServices = NULL;
	SC_HANDLE sc = NULL;
	SC_HANDLE sh;
	dwServiceType = dwScType;	//SERVICE_WIN32 ;//SERVICE_KERNEL_DRIVER;  

	DWORD size = 0;
	DWORD ret = 0;

	char* szInfo[1024 * 8];
	DWORD dwSize = 1024 * 8;

	sc = OpenSCManagerA(NULL, NULL, SC_MANAGER_ALL_ACCESS);

	//第一次调用来得到需要多大的内存区
	EnumServicesStatusA(sc, dwServiceType, SERVICE_STATE_ALL, lpServices, size, &size, &ret, NULL);
	//申请需要的内存
	lpServices = (LPENUM_SERVICE_STATUS)LocalAlloc(LPTR, size);
	EnumServicesStatusA(sc, dwServiceType, SERVICE_STATE_ALL, lpServices, size, &size, &ret, NULL);

	// 申请Buffer内存
	lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1024);
	lpBuffer[0] = TOKEN_SERVICE_LIST;
	dwOffset = 1;

	for (DWORD i = 0; i < ret; i++)
	{
		dwSize = 1024 * 8;
		ZeroMemory(szInfo, dwSize);

		sh = OpenService(sc, lpServices[i].lpServiceName, SERVICE_ALL_ACCESS);
		if (sh == NULL) //打开失败
			continue;

		QueryServiceConfig2(sh, SERVICE_CONFIG_DESCRIPTION, (LPBYTE)szInfo, dwSize, &dwSize);
		// 描述
		memset(lpDescription, 0, sizeof(lpDescription));
		if (((LPSERVICE_DESCRIPTION)szInfo)->lpDescription != NULL)
			lstrcpy(lpDescription, ((LPSERVICE_DESCRIPTION)szInfo)->lpDescription);

		// 状态
		memset(strState, 0, sizeof(strState));
		switch (lpServices[i].ServiceStatus.dwCurrentState)
		{
		case SERVICE_CONTINUE_PENDING:
			lstrcpy(strState, "Continue");
			break;
		case SERVICE_PAUSE_PENDING:
			lstrcpy(strState, "Pausing");
			break;
		case SERVICE_PAUSED:
			lstrcpy(strState, "Paused");
			break;
		case SERVICE_RUNNING:
			lstrcpy(strState, "Running");
			break;
		case SERVICE_START_PENDING:
			lstrcpy(strState, "Starting");
			break;
		case SERVICE_STOP_PENDING:
			lstrcpy(strState, "Stopping");
			break;
		case SERVICE_STOPPED:
			lstrcpy(strState, "Stopped");
			break;
		default:
			lstrcpy(strState, "Erro");
			break;
		}

		ZeroMemory(szInfo, dwSize);
		dwSize = 1024 * 8;
		QueryServiceConfig(sh, (LPQUERY_SERVICE_CONFIG)szInfo, dwSize, &dwSize);

		// 启动类型
		memset(strStartType, 0, sizeof(strStartType));
		switch (((LPQUERY_SERVICE_CONFIG)szInfo)->dwStartType)
		{
		case SERVICE_AUTO_START:
			lstrcpy(strStartType, "Auto Start");
			break;
		case SERVICE_BOOT_START:
			lstrcpy(strStartType, ("Boot Start"));
			break;
		case SERVICE_DEMAND_START:
			lstrcpy(strStartType, ("Demand Start"));
			break;
		case SERVICE_DISABLED:
			lstrcpy(strStartType, ("Disabled"));
			break;
		case SERVICE_SYSTEM_START:
			lstrcpy(strStartType, ("System Start"));
			break;
		default:
			lstrcpy(strStartType, "Erro");
			break;
		}


		// 是否与桌面交互
		char* InterActive = (char*)"";
		if (((LPQUERY_SERVICE_CONFIG)szInfo)->dwServiceType >= SERVICE_INTERACTIVE_PROCESS)
			InterActive = (char*)"是";

//==========================================================================================
		// 缓冲区太小，再重新分配下
		if (LocalSize(lpBuffer) < (dwOffset + dwLength))
			lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, (dwOffset + dwLength), LMEM_ZEROINIT | LMEM_MOVEABLE);


		// 显示名称
		memcpy(lpBuffer + dwOffset, lpServices[i].lpDisplayName, lstrlen(lpServices[i].lpDisplayName)*sizeof(TCHAR) + sizeof(TCHAR));
		dwOffset += lstrlen(lpServices[i].lpDisplayName) * sizeof(TCHAR) + sizeof(TCHAR);

		// 描述
		memcpy(lpBuffer + dwOffset, lpDescription, lstrlen(lpDescription) * sizeof(TCHAR) + sizeof(TCHAR));
		dwOffset += lstrlen(lpDescription) * sizeof(TCHAR) + sizeof(TCHAR);

		// 状态
		memcpy(lpBuffer + dwOffset, strState, lstrlen(strState) * sizeof(TCHAR) + sizeof(TCHAR));
		dwOffset += lstrlen(strState) * sizeof(TCHAR) + sizeof(TCHAR);

		// 启动类型
		memcpy(lpBuffer + dwOffset, strStartType, lstrlen(strStartType) * sizeof(TCHAR) + sizeof(TCHAR));
		dwOffset += lstrlen(strStartType) * sizeof(TCHAR) + sizeof(TCHAR);


		if (((LPQUERY_SERVICE_CONFIG)szInfo)->lpServiceStartName != 0)
		{
			// 登陆身份
			memcpy(lpBuffer + dwOffset, ((LPQUERY_SERVICE_CONFIG)szInfo)->lpServiceStartName, lstrlen(((LPQUERY_SERVICE_CONFIG)szInfo)->lpServiceStartName) * sizeof(TCHAR) + sizeof(TCHAR));
			dwOffset += lstrlen(((LPQUERY_SERVICE_CONFIG)szInfo)->lpServiceStartName) * sizeof(TCHAR) + sizeof(TCHAR);
		}
		else
		{
			// 登陆身份
			memcpy(lpBuffer + dwOffset, "-", lstrlen("-") * sizeof(TCHAR) + sizeof(TCHAR));
			dwOffset += lstrlen("-") * sizeof(TCHAR) + sizeof(TCHAR);

		}



		// 桌面交互
		memcpy(lpBuffer + dwOffset, InterActive, lstrlen(InterActive) * sizeof(TCHAR) + sizeof(TCHAR));
		dwOffset += lstrlen(InterActive) * sizeof(TCHAR) + sizeof(TCHAR);

		// 服务名
		memcpy(lpBuffer + dwOffset, lpServices[i].lpServiceName, lstrlen(lpServices[i].lpServiceName) * sizeof(TCHAR) + sizeof(TCHAR));
		dwOffset += lstrlen(lpServices[i].lpServiceName) * sizeof(TCHAR) + sizeof(TCHAR);


		if (((LPQUERY_SERVICE_CONFIG)szInfo)->lpServiceStartName != 0)
		{
			// 可执行文件路径
			memcpy(lpBuffer + dwOffset, ((LPQUERY_SERVICE_CONFIG)szInfo)->lpBinaryPathName, lstrlen(((LPQUERY_SERVICE_CONFIG)szInfo)->lpBinaryPathName) * sizeof(TCHAR) + sizeof(TCHAR));
			dwOffset += lstrlen(((LPQUERY_SERVICE_CONFIG)szInfo)->lpBinaryPathName) * sizeof(TCHAR) + sizeof(TCHAR);
		}
		else
		{
			// 可执行文件路径
			memcpy(lpBuffer + dwOffset, "-", lstrlen("-") * sizeof(TCHAR) + sizeof(TCHAR));
			dwOffset += lstrlen("-") * sizeof(TCHAR) + sizeof(TCHAR);

		}
		// 控制通知
		CloseServiceHandle(sh);
	}

	CloseServiceHandle(sc);
	if (lpServices) LocalFree(lpServices);
	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT | LMEM_MOVEABLE);
	return lpBuffer;
}

void CServiceManager::DeleteService(LPBYTE lpBuffer, UINT nSize)   //删除服务
{

	SC_HANDLE scm;
	SC_HANDLE service;
	SERVICE_STATUS status;

	scm = OpenSCManager(NULL, NULL, SC_MANAGER_CREATE_SERVICE);

	TCHAR temp[500];
	TCHAR* ServerName = NULL;
	lstrcpy(temp, (TCHAR*)(lpBuffer));
	ServerName = temp;
	DWORD _err = 0;
	service = OpenService(scm, ServerName, SERVICE_ALL_ACCESS);

	_err = GetLastError();
	BOOL isSuccess = QueryServiceStatus(service, &status);

	if (status.dwCurrentState != SERVICE_STOPPED)
	{
		isSuccess = ControlService(service, SERVICE_CONTROL_STOP, &status);
	}
	isSuccess = ::DeleteService(service);
	CloseServiceHandle(service);
	CloseServiceHandle(scm);

	if (isSuccess)
	{
		// 稍稍Sleep下，防止出错
		Sleep(500);
		SendServicesList(dwServiceType);
	}
}

void CServiceManager::MyControlService(LPBYTE lpBuffer, UINT nType)  //启动 停止服务
{

	SC_HANDLE scm;
	SC_HANDLE service;
	SERVICE_STATUS status;

	scm = OpenSCManager(NULL, NULL, SC_MANAGER_CREATE_SERVICE);  // 打开服务管理对象

	service = OpenService(scm, (TCHAR*)lpBuffer, SERVICE_ALL_ACCESS);  // 打开www服务

	BOOL isSuccess = QueryServiceStatus(service, &status);


	switch (nType)
	{
	case 0:
		if (status.dwCurrentState == SERVICE_STOPPED)  //服务停止状态 就启动服务
		{
			isSuccess = StartService(service, NULL, NULL);
		}
		break;
	case 1:
		if (status.dwCurrentState != SERVICE_STOPPED)
		{
			isSuccess = ControlService(service, SERVICE_CONTROL_STOP, &status);
		}
		break;
	case 2:
		if (status.dwCurrentState == SERVICE_RUNNING)
		{
			isSuccess = ControlService(service, SERVICE_CONTROL_PAUSE, &status);
		}
		break;
	case 3:
		if (status.dwCurrentState == SERVICE_PAUSED)
		{
			isSuccess = ControlService(service, SERVICE_CONTROL_CONTINUE, &status);
		}
		break;
	}

	CloseServiceHandle(service);
	CloseServiceHandle(scm);
	if (isSuccess)
	{
		// 稍稍Sleep下，防止出错
		Sleep(500);
		SendServicesList(dwServiceType);
	}
}

