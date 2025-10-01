#pragma once
class CPublic
{
public:
	static bool      g_bServiceExit;		//全局卸载标志 
	static bool		 g_Mov;					//移机标志
};

bool SetREGInfo(char*Vname,LPTSTR lpBuffer);
char* GetREGInfo(char*Vname);