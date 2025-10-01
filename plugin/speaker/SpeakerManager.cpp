#include "pch.h"
#include "SpeakerManager.h"
#include <IOSTREAM>

using namespace std;

CSpeakerManager* m_CSpeakerManager;

CSpeakerManager::CSpeakerManager(CClientSocket* ClientObject) :CManager(ClientObject)
{
	m_CSpeakerManager = this;
	ClientObjectsec = ClientObject;
	BYTE	bToken = TOKEN_SPEAK_START;
	Send((LPBYTE)&bToken, 1);
	playaudio = false;
	
}


void  CSpeakerManager::OnReceive(LPBYTE szBuffer, UINT ulLength)
{
	switch (szBuffer[0])
	{
	case COMMAND_SPEAK_START:
	{
		if (!GetSpeakerDate.IsCapturing()) //·¢ËÍ
		{
			CoInitialize(nullptr);
			GetSpeakerDate.Initialize();
			GetSpeakerDate.Start();
		}
		break;
	}
	case COMMAND_SPEAK_STOP:
	{
		if (GetSpeakerDate.IsCapturing())
		{
			GetSpeakerDate.Stop();
			GetSpeakerDate.Destroy();
			CoUninitialize();
			
		}
		break;
	}
	default:
		break;
	}
}

CSpeakerManager::~CSpeakerManager()
{ 

	if (GetSpeakerDate.IsCapturing())
	{
		GetSpeakerDate.Stop();
		GetSpeakerDate.Destroy();
	}

	CoUninitialize();
}

