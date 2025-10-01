#include "pch.h"
#include "until.h"
#include <process.h>
#include <tlhelp32.h>
 


unsigned long _beginthreadex_EX(
    void* security,
    unsigned stack_size,
    unsigned (__stdcall *start_address)(void*),
    void* arglist,
    unsigned initflag,
    unsigned* thrdaddr)
{
  HANDLE NewThread;

  NewThread = CreateThread ((LPSECURITY_ATTRIBUTES) security, stack_size,
    (LPTHREAD_START_ROUTINE)start_address,
    arglist, initflag, (PULONG)thrdaddr );

  return (unsigned long) NewThread;
}

unsigned int __stdcall ThreadLoader(LPVOID param)
{
	unsigned int	nRet = 0;
 	try
 	{	
		THREAD_ARGLIST	arg;
		memcpy(&arg, param, sizeof(arg));
		SetEvent(arg.hEventTransferArg);
		// 与卓面交互
		if (arg.bInteractive)
			SelectDesktop(NULL);

		nRet = arg.start_address(arg.arglist);
	}catch(...){};

	return nRet;
}


HANDLE MyCreateThread (LPSECURITY_ATTRIBUTES lpThreadAttributes, // SD
					   SIZE_T dwStackSize,                       // initial stack size
					   LPTHREAD_START_ROUTINE lpStartAddress,    // thread function
					   LPVOID lpParameter,                       // thread argument
					   DWORD dwCreationFlags,                    // creation option
					   LPDWORD lpThreadId, bool bInteractive)
{
	HANDLE	hThread = INVALID_HANDLE_VALUE;
	THREAD_ARGLIST	arg;
	arg.start_address = (unsigned ( __stdcall *)( void * ))lpStartAddress;
	arg.arglist = (void *)lpParameter;
	arg.bInteractive = bInteractive;
	arg.hEventTransferArg = CreateEvent(NULL, false, false, NULL);
	hThread = (HANDLE)_beginthreadex_EX((void *)lpThreadAttributes, dwStackSize, ThreadLoader, &arg, dwCreationFlags, (unsigned *)lpThreadId);
	WaitForSingleObject(arg.hEventTransferArg, INFINITE);
	CloseHandle(arg.hEventTransferArg);
	
	return hThread;
}

// 获取进程PID
DWORD GetProcessID(LPCTSTR lpProcessName)
{
	DWORD RetProcessID = 0;
	HANDLE handle=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	PROCESSENTRY32* info=new PROCESSENTRY32;
	if(NULL == info)
		return 0;
	info->dwSize=sizeof(PROCESSENTRY32);

	if(Process32First(handle,info))
	{
		if (lstrcmpi(info->szExeFile,lpProcessName) == 0)
		{
			RetProcessID = info->th32ProcessID;
			goto over;
		}

		while(Process32Next(handle,info) != FALSE)
		{
			if (lstrcmpi(info->szExeFile,lpProcessName) == 0)
			{
				RetProcessID = info->th32ProcessID;
				goto over;
			}
		}
	}

over:
	CloseHandle(handle);
	delete info;
	return RetProcessID;
}
 //检查文件是否存在
BOOL CheckFileExist(LPCTSTR lpszPath)
{
	if ( GetFileAttributes(lpszPath) == -1 ) 
		return FALSE;
	else
		return TRUE;
}
 
bool SwitchInputDesktop()
{
	bool	bRet = false;
	DWORD	dwLengthNeeded;

	HDESK	hOldDesktop, hNewDesktop;
	char	strCurrentDesktop[256], strInputDesktop[256];

	hOldDesktop = GetThreadDesktop(GetCurrentThreadId());
	memset(strCurrentDesktop, 0, sizeof(strCurrentDesktop));
	GetUserObjectInformation(hOldDesktop, UOI_NAME, &strCurrentDesktop, sizeof(strCurrentDesktop), &dwLengthNeeded);


	hNewDesktop = OpenInputDesktop(0, FALSE, MAXIMUM_ALLOWED);
	memset(strInputDesktop, 0, sizeof(strInputDesktop));
	GetUserObjectInformation(hNewDesktop, UOI_NAME, &strInputDesktop, sizeof(strInputDesktop), &dwLengthNeeded);

	if (lstrcmpi(strInputDesktop, strCurrentDesktop) != 0)
	{
		SetThreadDesktop(hNewDesktop);
		bRet = true;
	}
	CloseDesktop(hOldDesktop);
	CloseDesktop(hNewDesktop);

	return bRet;
}

BOOL SelectHDESK(HDESK new_desktop)
{
	//////////////////////////////////////////////////////////////////////////
	HINSTANCE user32 = LoadLibrary("user32.dll");

	typedef HDESK (WINAPI *TGetThreadDesktop)(DWORD); 
	typedef BOOL (WINAPI *TGetUserObjectInformationA)(HANDLE,int,PVOID,DWORD,LPDWORD); 
	typedef BOOL (WINAPI *TSetThreadDesktop)(HDESK); 
	typedef BOOL (WINAPI *TCloseDesktop)(HDESK); 

	TGetThreadDesktop MyGetThreadDesktop= (TGetThreadDesktop)GetProcAddress(user32, "GetThreadDesktop"); 
	TGetUserObjectInformationA MyGetUserObjectInformation= (TGetUserObjectInformationA)GetProcAddress(user32, "GetUserObjectInformationA");
	TSetThreadDesktop MySetThreadDesktop= (TSetThreadDesktop)GetProcAddress(user32, "SetThreadDesktop");
	TCloseDesktop MyCloseDesktop= (TCloseDesktop)GetProcAddress(user32, "CloseDesktop"); 

	HINSTANCE kernel32 = LoadLibrary("kernel32.dll"); 
	typedef DWORD (WINAPI *TGetCurrentThreadId)(VOID); 
	TGetCurrentThreadId MyGetCurrentThreadId= (TGetCurrentThreadId)GetProcAddress(kernel32, "GetCurrentThreadId"); 

	//////////////////////////////////////////////////////////////////////////
	HDESK old_desktop = MyGetThreadDesktop(MyGetCurrentThreadId());
	DWORD dummy;
	char new_name[256];

	BOOL   iResult = TRUE;
	__try
	{

		if (!MyGetUserObjectInformation(new_desktop, UOI_NAME, &new_name, 256, &dummy))
		{
			iResult = FALSE;
			__leave;
		}

		// Switch the desktop
		if(!MySetThreadDesktop(new_desktop)) 
		{
			iResult = FALSE;
			__leave;
		}

		// Switched successfully - destroy the old desktop
		MyCloseDesktop(old_desktop);

	}__finally
	{
		if(user32)
			FreeLibrary(user32);

		if (kernel32)
			FreeLibrary(kernel32);
	}

	return iResult;
}

BOOL SelectDesktop(TCHAR *name)
{
	//////////////////////////////////////////////////////////////////////////
	HINSTANCE user32 = LoadLibrary("user32.dll");

	typedef HDESK (WINAPI *TOpenDesktopA)(LPCSTR,DWORD,BOOL,ACCESS_MASK); 
	typedef HDESK (WINAPI *TOpenInputDesktop)(DWORD,BOOL,ACCESS_MASK); 
	typedef BOOL (WINAPI *TCloseDesktop)(HDESK); 

	TOpenInputDesktop MyOpenInputDesktop= (TOpenInputDesktop)GetProcAddress(user32, "OpenInputDesktop"); 
	TOpenDesktopA MyOpenDesktop= (TOpenDesktopA)GetProcAddress(user32, "OpenDesktopA"); 
	TCloseDesktop MyCloseDesktop= (TCloseDesktop)GetProcAddress(user32, "CloseDesktop"); 
	//////////////////////////////////////////////////////////////////////////
	HDESK desktop;

	BOOL   iResult = TRUE;
	__try
	{

		if (name != NULL)
		{
			// Attempt to open the named desktop
			desktop = MyOpenDesktop(name, 0, FALSE,0x1FF);
		}
		else
		{
			// No, so open the input desktop
			desktop = MyOpenInputDesktop(0, FALSE,0x1FF);
		}

		// Did we succeed?
		if (desktop == NULL) 
		{
			iResult = FALSE;
			__leave;
		}

		// Switch to the new desktop
		if (!SelectHDESK(desktop)) 
		{
			// Failed to enter the new desktop, so free it!
			MyCloseDesktop(desktop);
			iResult =  FALSE;
			__leave;
		}
	}__finally
	{
		if(user32)
			FreeLibrary(user32);
	}

	return iResult;
}

BOOL DebugPrivilege(const char *PName,BOOL bEnable)
{
	bool              bResult = TRUE;
	HANDLE            hToken;
	TOKEN_PRIVILEGES  TokenPrivileges;


	HINSTANCE advapi32 = LoadLibrary("ADVAPI32.dll"); 

	typedef BOOL (WINAPI *OPT)(HANDLE ProcessHandle,DWORD DesiredAccess,PHANDLE TokenHandle); 
	OPT myopt; 
	myopt= (OPT)GetProcAddress(advapi32, "OpenProcessToken"); 

	typedef BOOL (WINAPI *ATP)(HANDLE TokenHandle,BOOL DisableAllPrivileges,PTOKEN_PRIVILEGES NewState,DWORD BufferLength,PTOKEN_PRIVILEGES PreviousState,PDWORD ReturnLength); 
	ATP myapt; 
	myapt= (ATP)GetProcAddress(advapi32, "AdjustTokenPrivileges");

	typedef BOOL (WINAPI *LPV)(LPCTSTR lpSystemName, LPCTSTR lpName,PLUID lpLuid); 
	LPV mylpv;
#ifdef UNICODE
	mylpv= (LPV)GetProcAddress(advapi32, "LookupPrivilegeValueW");
#else
	mylpv= (LPV)GetProcAddress(advapi32, "LookupPrivilegeValueA");
#endif

	HINSTANCE kernel32 = LoadLibrary("kernel32.dll"); 
	typedef HANDLE (WINAPI *TGetCurrentProcess)(VOID); 
	TGetCurrentProcess myGetCurrentProcess = (TGetCurrentProcess)GetProcAddress(kernel32, "GetCurrentProcess"); 


	if (!myopt(myGetCurrentProcess(), TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES, &hToken))
	{
		bResult = FALSE;
		return bResult;
	}
	TokenPrivileges.PrivilegeCount = 1;
	TokenPrivileges.Privileges[0].Attributes = bEnable ? SE_PRIVILEGE_ENABLED : 0;


	mylpv(NULL, PName, &TokenPrivileges.Privileges[0].Luid);

	myapt(hToken, FALSE, &TokenPrivileges, sizeof(TOKEN_PRIVILEGES), NULL, NULL);

	typedef int (WINAPI *GLE)(void); 
	GLE myGetLastError; 
	HINSTANCE hdlxxe = LoadLibrary("KERNEL32.dll"); 
	myGetLastError= (GLE)GetProcAddress(hdlxxe, "GetLastError"); 

	if (myGetLastError() != ERROR_SUCCESS)
	{
		bResult = FALSE;
	}

	CloseHandle(hToken);
	if(advapi32)
		FreeLibrary(advapi32);
	if(kernel32)
		FreeLibrary(kernel32);
	return bResult;	
}

FARPROC MyGetProcAddressA(LPCSTR lpFileName, LPCSTR lpProcName)
{
	HMODULE hModule;
	hModule = GetModuleHandleA(lpFileName);
	if (hModule == NULL)
		hModule = LoadLibraryA(lpFileName);
	if (hModule != NULL)
		return GetProcAddress(hModule, lpProcName);
	else
		return NULL;

}



