#include "pch.h"
#include "TcpSocket.h"
#include "zlib/zlib.h"

CClientSocket::CClientSocket(void) :m_TcpClient(this)
{
	m_TcpClient->SetNoDelay(TRUE);
	m_TcpClient->SetMaxPackSize(4194303);
	m_TcpClient->SetPackHeaderFlag(1023);
	m_hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
}



CClientSocket::~CClientSocket(void)
{
	if (m_TcpClient->GetState() != SS_STOPPED)
		m_TcpClient->Stop();
	while (m_TcpClient->GetState() != SS_STOPPED)
	{
		Sleep(300);
	}
	CloseHandle(m_hEvent);
}


void CClientSocket::Disconnect()
{
	if (m_TcpClient->GetState() != SS_STOPPED)
		m_TcpClient->Stop();
	while (m_TcpClient->GetState() != SS_STOPPED)
	{
		Sleep(300);
	}
	SetEvent(m_hEvent);
}



bool CClientSocket::Connect(LPCTSTR lpszHost, UINT nPort)
{
	//重置事件对像
	ResetEvent(m_hEvent);
	BOOL ret = m_TcpClient->Start(lpszHost, nPort, 0);
	if (ret)
	{
		int  addlen = sizeof(m_szLocalIP);
		USHORT port;
		m_TcpClient->GetLocalAddress(m_szLocalIP,addlen,port);
	}
	return ret;
}

BOOL CClientSocket::Send(LPBYTE lpData, UINT nSize)
{
	//计算最大空间
	unsigned long	destLen = (unsigned long)((double)nSize * 1.001 + 12);
	//申请保存压缩的数据
	LPBYTE			pDest = new BYTE[destLen];
	if (pDest == NULL)
		return 0;
	//压缩数据
	if (compress(pDest, &destLen, lpData, nSize) != Z_OK)
	{
		delete[] pDest;
		return 0;
	}

	m_WriteBuffer.ClearBuffer();

	//计算数据包
	UINT nBufLen = destLen + 8;

	// 写入包压缩加头部的总长度
	m_WriteBuffer.Write((PBYTE)&nBufLen, sizeof(nBufLen));

	//写入包原本的长度
	m_WriteBuffer.Write((PBYTE)&nSize, sizeof(nSize));

	//写入数据
	m_WriteBuffer.Write((PBYTE)pDest, destLen);
	//释放内存
	delete[] pDest;

	//发送数据
	return SendWithSplit(m_WriteBuffer.GetBuffer(), m_WriteBuffer.GetBufferLen(), MAX_SEND_BUFFER);
}

BOOL CClientSocket::SendWithSplit(LPBYTE lpData, UINT nSize, UINT nSplitSize) //修改的
{

	int nSend = 0;
	UINT nSendRetry = 0;
	BOOL ret;
	if (nSize >= nSplitSize)
	{
		UINT i = 0;
		nSendRetry = nSize / nSplitSize;
		for (i = 0; i < nSendRetry; i++)
		{
			m_TcpClient->Send(lpData, nSplitSize);
			lpData += nSplitSize;
			nSend += nSplitSize;
		}
		if (nSize - nSend < nSplitSize)
		{
			if (nSize - nSend > 0)
			{
				ret = m_TcpClient->Send(lpData, nSize - nSend);
			}
		}
	}
	else
	{
		ret = m_TcpClient->Send(lpData, nSize);
	}

	return ret;
		
}

void CClientSocket::run_event_loop()
{
	WaitForSingleObject(m_hEvent, INFINITE);
}
BOOL CClientSocket::IsRunning()
{
	if (m_TcpClient->GetState() == SS_STARTED)
		return true;
	else
		return false;
}

EnHandleResult CClientSocket::OnConnect(ITcpClient* pSender, CONNID dwConnID)
{
	ResetEvent(m_hEvent);
	return HR_OK;
}

EnHandleResult CClientSocket::OnSend(ITcpClient* pSender, CONNID dwConnID, const BYTE* pData, int iLength)
{

	return HR_OK;
}

EnHandleResult CClientSocket::OnReceive(ITcpClient* pSender, CONNID dwConnID, const BYTE* pData, int iLength)
{

	try
	{
		//写入压缩数据
		m_CompressionBuffer.Write((PBYTE)pData, iLength);

		//检测数据包是否大于8
		while (m_CompressionBuffer.GetBufferLen() > 8)
		{
			//获取前四个字节 数据长度
			UINT nSize = 0;
			CopyMemory(&nSize, m_CompressionBuffer.GetBuffer(), sizeof(int));

			//判断数据包是否满足长度了
			if (nSize && (m_CompressionBuffer.GetBufferLen()) >= nSize)
			{
				int nUnCompressLength = 0;   
				//满足长度了取出数据包长度
				m_CompressionBuffer.Read((PBYTE)&nSize, sizeof(UINT));
				//读取解压后数据的大小
				m_CompressionBuffer.Read((PBYTE)&nUnCompressLength, sizeof(int));

				//生成空间用于保存解压数据
				PBYTE _pData = new BYTE[nUnCompressLength];
				if(_pData == NULL)
				{
					m_CompressionBuffer.ClearBuffer();
					return HR_OK;;
				}

				//解压
				if (uncompress(_pData, (uLongf*)&nUnCompressLength, m_CompressionBuffer.GetBuffer(), m_CompressionBuffer.GetBufferLen()) == Z_OK)
				{
					//清空解压的buff
					m_DeCompressionBuffer.ClearBuffer();
					//拷贝被解压的缓冲区
					m_DeCompressionBuffer.Write(_pData, nUnCompressLength);
					//回调
					m_pManager->OnReceive(m_DeCompressionBuffer.GetBuffer(0), m_DeCompressionBuffer.GetBufferLen());
				}

				m_CompressionBuffer.ClearBuffer();
				delete[] _pData;
			}
			else
				break;
		}
	}
	catch (...)
	{
		Disconnect();
		return HR_ERROR;
	}
	return HR_OK;
}

EnHandleResult CClientSocket::OnClose(ITcpClient* pSender, CONNID dwConnID, EnSocketOperation enOperation, int iErrorCode)
{
	SetEvent(m_hEvent);
	return HR_OK;
}

void CClientSocket::SetManagerCallBack(CManager* pManager)
{
	m_pManager = pManager;
}
