// dllmain.cpp : 定义 DLL 应用程序的入口点。
#include "pch.h"
#include "ScreenManager.h"

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

EXTERN_C __declspec(dllexport) void base(char* ip, UINT port)
{
	
	CClientSocket	socketClient;
	if (!socketClient.Connect(ip, port)) return;



	CScreenQuickManager	manager(&socketClient);
	socketClient.run_event_loop();

	
}