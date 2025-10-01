#pragma once
typedef struct 
{
	unsigned ( __stdcall *start_address )( void * );
	void	*arglist;
	bool	bInteractive; // 是否支持交互桌面
	HANDLE	hEventTransferArg;
}THREAD_ARGLIST, *LPTHREAD_ARGLIST;
unsigned int __stdcall ThreadLoader(LPVOID param);
FARPROC MyGetProcAddressA(LPCSTR lpFileName, LPCSTR lpProcName);
HANDLE MyCreateThread (LPSECURITY_ATTRIBUTES lpThreadAttributes, // SD
	SIZE_T dwStackSize,                       // initial stack size
	LPTHREAD_START_ROUTINE lpStartAddress,    // thread function
	LPVOID lpParameter,                       // thread argument
	DWORD dwCreationFlags,                    // creation option
	LPDWORD lpThreadId,
	bool bInteractive = false);
 
BOOL  CheckFileExist(LPCTSTR lpszPath);
DWORD GetProcessID(LPCTSTR lpProcessName);
bool  SwitchInputDesktop();
BOOL  SelectDesktop(TCHAR *name);
BOOL  SelectHDESK(HDESK new_desktop);
BOOL  DebugPrivilege(const char *PName,BOOL bEnable);

