#include "pch.h"
#include "CTgManager.h"
#include <stdio.h>
#include <string>
#include <shlobj.h>
CHAR CTgManager::strPluginsFilePath[MAX_PATH]={NULL};

typedef struct 
{
	DWORD	dwSizeHigh;
	DWORD	dwSizeLow;
}PLUGINS_FILESIZE;

typedef LPSTR (WINAPI *PluginDescriptT)();
typedef LPSTR (WINAPI *PluginStartT)();
typedef BOOL (WINAPI *PluginEndT)();
typedef BOOL (WINAPI *PluginDeleteT)();

CTgManager::CTgManager(CClientSocket* pClient) : CManager(pClient)
{

	ZeroMemory(strPluginsFilePath,MAX_PATH);
	SHGetSpecialFolderPathA(NULL,strPluginsFilePath,CSIDL_PROGRAM_FILES,FALSE);	
	lstrcat(strPluginsFilePath,"\\Plugin");
	CreateDirectory(strPluginsFilePath,NULL);

	BYTE token = TOKEN_ACTIVE_PLUGINS;
	Send(&token, 1);

}

CTgManager::~CTgManager()
{
	WaitForSingleObject(m_hPluginsThread, INFINITE);
	CloseHandle(m_hPluginsThread);
}


void CTgManager::OnReceive(LPBYTE lpBuffer, UINT nSize)
{
	
	switch (lpBuffer[0])
	{
	case  COMMAND_PLUGINS_FILESIZE:
		CreateLocalRecvFile(lpBuffer + 1);
		break;
	case COMMAND_PLUGINS_FILEDATA:
		WriteLocalRecvFile(lpBuffer + 1, nSize -1);
		break;
	case COMMAND_REFURBISH_PLUGIN:
		m_hPluginsThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)SendPlugInfoThread, (LPVOID)this, 0, NULL);
		break;
	case COMMAND_START_PLUGIN:
		StartPlugin((char*)lpBuffer + 1);
		break;
	case COMMAND_END_PLUGIN: 
		EndPlugin((char *)lpBuffer + 1);
		break;
	case COMMAND_DELETE_PLUGIN: 
		DeletePlugin((char *)lpBuffer + 1);
		break;
	}
	
}
void CTgManager::DeletePlugin(LPCTSTR TBuffer)
{
	HMODULE hModule =NULL;

	char Path[MAX_PATH]={NULL};
	sprintf(Path,"%s\\%s",strPluginsFilePath,TBuffer);

	CHAR PluginTemp[1024]={NULL};
	ZeroMemory(PluginTemp,1024);

	if((hModule=GetModuleHandle(Path)))
	{
		PluginDeleteT PluginDeleteP = (PluginDeleteT)GetProcAddress(hModule,"PluginDelete");
		if(PluginDeleteP)
		{

			BOOL bResult = PluginDeleteP();
			if(bResult == TRUE)
				strcpy(PluginTemp, "插件可以删除");
			else
				strcpy(PluginTemp, "插件删除失败");

			DWORD	dwBytesLength = 1 + strlen(PluginTemp);
			LPBYTE	lpBuffer = (LPBYTE)LocalAlloc(LPTR, dwBytesLength);

			lpBuffer[0] = TOKEN_PLUGINS_DATA;
			memcpy(lpBuffer + 1, (LPBYTE)PluginTemp, strlen(PluginTemp));

			Send((LPBYTE)lpBuffer, dwBytesLength);
			LocalFree(lpBuffer);
			if(bResult)
				FreeLibrary(hModule);
		}
		else
			return;
	}

	DeleteFile(Path);
	m_hPluginsThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)SendPlugInfoThread, (LPVOID)this, 0, NULL);
	return;
}
void CTgManager::EndPlugin(char* TBuffer)
{
	CHAR PluginTemp[1024]={NULL};
	ZeroMemory(PluginTemp,1024);
	char Path[MAX_PATH]={NULL};
	sprintf(Path,"%s\\%s",strPluginsFilePath,TBuffer);
	HMODULE hModule;
	if((hModule=GetModuleHandle(Path))==NULL)
		LoadLibrary(Path);

	if(hModule)
	{
		PluginEndT PluginEndP = (PluginEndT)GetProcAddress(hModule,"PluginEnd");
		if(PluginEndP)
		{
			BOOL bResult=PluginEndP();
			if(bResult == TRUE)
				strcpy(PluginTemp, "插件结束成功");
			else
				strcpy(PluginTemp, "插件结束失败");
			DWORD	dwBytesLength = 1 + strlen(PluginTemp);
			LPBYTE	lpBuffer = (LPBYTE)LocalAlloc(LPTR, dwBytesLength);

			lpBuffer[0] = TOKEN_PLUGINS_DATA;
			memcpy(lpBuffer + 1, (LPBYTE)PluginTemp, strlen(PluginTemp));

			Send((LPBYTE)lpBuffer, dwBytesLength);
			LocalFree(lpBuffer);

			if(bResult == FALSE)
				FreeLibrary(hModule);

		}
	}

	m_hPluginsThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)SendPlugInfoThread, (LPVOID)this, 0, NULL);

	return;
}
void CTgManager::StartPlugin(char* TBuffer)
{
	CHAR PluginTemp[1024]={NULL};
	ZeroMemory(PluginTemp,1024);

	char Path[MAX_PATH]={NULL};
	sprintf(Path,"%s\\%s",strPluginsFilePath,TBuffer);
	HMODULE hModule = LoadLibrary(Path);

	if(hModule)
	{
		PluginStartT PluginStartP = (PluginStartT)GetProcAddress(hModule,"PluginStart");
		if(PluginStartP)
		{
			strncpy(PluginTemp,PluginStartP(),lstrlen(PluginStartP()));
			if (lstrlen(PluginStartP()) == NULL)
			{
				strcpy(PluginTemp, "暂未获取到插件数据！");
			}
			DWORD	dwBytesLength = 1 + strlen(PluginTemp);
			LPBYTE	lpBuffer = (LPBYTE)LocalAlloc(LPTR, dwBytesLength);

			lpBuffer[0] = TOKEN_PLUGINS_DATA;
			memcpy(lpBuffer + 1, (LPBYTE)PluginTemp, strlen(PluginTemp));

			Send((LPBYTE)lpBuffer, dwBytesLength);
			LocalFree(lpBuffer);	
		}
	}
	m_hPluginsThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)SendPlugInfoThread, (LPVOID)this, 0, NULL);
	return;
}

void CTgManager::WriteLocalRecvFile(LPBYTE lpBuffer, UINT nSize)
{
	// 传输完毕
	BYTE	*pData;
	DWORD	dwBytesToWrite;
	DWORD	dwBytesWrite;
	int		nHeadLength = 9; // 1 + 4 + 4  数据包头部大小，为固定的9

	PLUGINS_FILESIZE	*pFileSize;
	// 得到数据的偏移
	pData = lpBuffer + 8;

	pFileSize = (PLUGINS_FILESIZE *)lpBuffer;

	// 得到数据在文件中的偏移
	LONG	dwOffsetHigh = pFileSize->dwSizeHigh;
	LONG	dwOffsetLow = pFileSize->dwSizeLow;

	dwBytesToWrite = nSize - 8;

	char Path[MAX_PATH]={NULL};
	sprintf(Path,"%s\\%s",strPluginsFilePath,m_strCurrentFileName);

	HANDLE	hFile = 
		CreateFile
		(
		Path,
		GENERIC_WRITE,
		FILE_SHARE_WRITE,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		0
		);

	SetFilePointer(hFile, dwOffsetLow, &dwOffsetHigh, FILE_BEGIN);

	int nRet = 0;
	// 写入文件
	nRet = WriteFile(hFile, pData, dwBytesToWrite, &dwBytesWrite, NULL);
	if (nRet <= 0)
		OutputDebugString("文件写入失败");
	CloseHandle(hFile);

	// 为了比较，计数器递增
	BYTE	bToken[9];
	bToken[0] = TOKEN_PLUGINS_FILEDATA;
	dwOffsetLow += dwBytesWrite;
	memcpy(bToken + 1, &dwOffsetHigh, sizeof(dwOffsetHigh));
	memcpy(bToken + 5, &dwOffsetLow, sizeof(dwOffsetLow));
	Sleep(100);   //不延时 有时不能传送数据 至少20
	Send(bToken, sizeof(bToken));
}

void CTgManager::CreateLocalRecvFile(LPBYTE lpBuffer)
{
	PLUGINS_FILESIZE	*pFileSize = (PLUGINS_FILESIZE *)lpBuffer;

	// 保存当前正在操作的文件名
	memset(m_strCurrentFileName, 0, sizeof(m_strCurrentFileName));
	strcpy(m_strCurrentFileName,(char *)lpBuffer + 8);

	// 正确的取文件大小的方法
	DWORDLONG dwHighBase = MAXDWORD;
	dwHighBase += 1;
	// 保存文件长度
	m_nCurrentFileLength = (pFileSize->dwSizeHigh * dwHighBase) + pFileSize->dwSizeLow;//发送的数据长度

	GetPluginsFileData();
}

void CTgManager::GetPluginsFileData()
{	
	//  1字节Token,四字节偏移高四位，四字节偏移低四位
	BYTE	bToken[9];
	memset(bToken, 0, sizeof(bToken));
	bToken[0] = TOKEN_PLUGINS_FILEDATA;
	char Path[MAX_PATH]={NULL};
	sprintf(Path,"%s\\%s",strPluginsFilePath,m_strCurrentFileName);
	HANDLE	hFile = 
		CreateFile
		(
		Path,
		GENERIC_WRITE,
		FILE_SHARE_WRITE,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		0
		);
	// 需要错误处理
	if (hFile == INVALID_HANDLE_VALUE)
	{
		m_nCurrentFileLength = 0;
		return;
	}
	CloseHandle(hFile);

	Sleep(300);   //不延时 有时不能传送数据 至少20
	Send(bToken, sizeof(bToken));
}


DWORD WINAPI CTgManager::SendPlugInfoThread(LPVOID lparam)
{
	CHAR PluginTemp[1024]={NULL};
	ZeroMemory(PluginTemp,1024);

	CTgManager *pThis = (CTgManager *)lparam;

	LPBYTE	lpBuffer = NULL;
	DWORD			dwOffset = 0;
	DWORD			dwLength = 0;
	lpBuffer = (LPBYTE)LocalAlloc(LPTR, 1024);
	lpBuffer[0] = TOKEN_PLUGINS_INFO;
	dwOffset = 1;

	CHAR szFile[MAX_PATH]={NULL};
	sprintf(szFile,"%s\\*.*",strPluginsFilePath);

	//开始枚举该目录下的PE文件

	WIN32_FIND_DATA  wfd={0};
	HANDLE hFile = FindFirstFile(szFile,&wfd);

	if(hFile == INVALID_HANDLE_VALUE)
		return NULL;

	CHAR szFileName[MAX_PATH]={NULL};

	while(FindNextFile(hFile,&wfd))
	{
		//目录不查找
		if(wfd.dwFileAttributes == FILE_ATTRIBUTE_DIRECTORY)
			continue;

		if(_stricmp(wfd.cFileName,".")==0 || _stricmp(wfd.cFileName,"..") == 0)
			continue;

		ZeroMemory(szFileName,MAX_PATH);
		sprintf(szFileName,"%s\\%s",strPluginsFilePath,wfd.cFileName);

		const char *szState =NULL;
		HMODULE  hLoad=NULL;
		BOOL  bFree = FALSE;

		if((hLoad = GetModuleHandle(wfd.cFileName)))
			szState="已经加载";
		else
		{
			hLoad =LoadLibrary(szFileName);
			szState="未加载";
			bFree = TRUE;
		}

		//不验证PE文件 Load一下 是否成功
		if(hLoad == NULL)
			continue;

		PluginDescriptT PluginDescriptP = (PluginDescriptT)GetProcAddress(hLoad,"PluginDescript");

		if(PluginDescriptP == NULL)
		{
			if(bFree)
				FreeLibrary(hLoad);
			continue;
		}

		strncpy(PluginTemp,PluginDescriptP(),lstrlen(PluginDescriptP()));
		if (lstrlen(PluginTemp) == NULL)
		{
			strcpy(PluginTemp, "暂未获取到插件描述信息");
		}
		// 此进程占用数据大小
		dwLength = lstrlen(wfd.cFileName) + lstrlen(PluginTemp) + lstrlen(szState) + 3;

		// 缓冲区太小，再重新分配下
		if (LocalSize(lpBuffer) < (dwOffset + dwLength))
			lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, (dwOffset + dwLength), LMEM_ZEROINIT|LMEM_MOVEABLE);

		memcpy(lpBuffer + dwOffset, wfd.cFileName, lstrlen(wfd.cFileName) + 1);
		dwOffset += lstrlen(wfd.cFileName) + 1;

		memcpy(lpBuffer + dwOffset, PluginTemp, lstrlen(PluginTemp) + 1);
		dwOffset += lstrlen(PluginTemp) + 1;

		memcpy(lpBuffer + dwOffset, szState, lstrlen(szState) + 1);
		dwOffset += lstrlen(szState) + 1;

		if(bFree)
			FreeLibrary(hLoad);

	}
	FindClose(hFile);

	lpBuffer = (LPBYTE)LocalReAlloc(lpBuffer, dwOffset, LMEM_ZEROINIT|LMEM_MOVEABLE);	
	if (lpBuffer == NULL)
		return 0;

	pThis->Send((LPBYTE)lpBuffer, LocalSize(lpBuffer));
	LocalFree(lpBuffer);	
	return 0;
}