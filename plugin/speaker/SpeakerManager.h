#pragma once

#include "Manager.h"
#include "PlaybackAudioCapture.h"

class CSpeakerManager : public CManager
{
public:
	void OnReceive(LPBYTE lpBuffer, UINT nSize);
	CSpeakerManager(CClientSocket* ClientObject);
	virtual ~CSpeakerManager();
	CClientSocket* ClientObjectsec;
	CPlaybackCaptureImpl GetSpeakerDate;
	bool playaudio;
};
