#include "pch.h"
#include "Manager.h"


CManager::CManager(CClientSocket *pClient)
{
	m_pClient = pClient;
	m_pClient->SetManagerCallBack(this);
	m_hEventDlgOpen = CreateEvent(NULL, TRUE, FALSE, NULL);
}


CManager::~CManager(void)
{
}


void CManager::OnReceive(LPBYTE lpBuffer, UINT nSize)
{

}

int CManager::Send(LPBYTE lpData, UINT nSize)
{
	int	nRet = 0;
	try
	{
		nRet = m_pClient->Send((LPBYTE)lpData, nSize);
	}catch(...){};
	return nRet;
}

void CManager::WaitForDialogOpen()
{
	WaitForSingleObject(m_hEventDlgOpen, INFINITE);
	Sleep(150);
}

void CManager::NotifyDialogIsOpen()
{
	SetEvent(m_hEventDlgOpen);
}

BOOL CManager::IsConnect()
{
	try
	{
		return m_pClient->IsRunning();
	}
	catch (...)
	{
		return FALSE;
	}
}

PBYTE CManager::GetBuffer(UINT nPos)
{	
	try
	{
		return m_pClient->m_DeCompressionBuffer.GetBuffer(nPos);
	}
	catch(...)
	{
		return NULL;
	}
}