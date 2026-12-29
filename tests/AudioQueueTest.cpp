#include "SdlSoundManager.h"

#include <stdio.h>

int main()
{
    SdlSoundSource source;
    const SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, 8000};
    source.m_Stream = SDL_CreateAudioStream(&spec, &spec);
    if (!source.m_Stream) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }

    // A partial stereo frame is rejected by SDL.
    source.m_Buffer = new CKBYTE[1601]();
    source.m_BufferSize = 1;
    source.m_IsLooping = TRUE;
    source.QueueFromPosition(0);
    if (source.m_TotalBytesPushed || source.m_HasQueuedMixMatrix || source.GetPendingSourceBytes() != 0) {
        fprintf(stderr, "Rejected audio advanced the playback cursor\n");
        return 1;
    }

    // The tail fits the stream. Repeating the full buffer would add a partial frame.
    source.m_BufferSize = 1601;
    source.m_Format.nSamplesPerSec = spec.freq;
    source.QueueFromPosition(1);
    if (source.m_TotalBytesPushed != 1600 || source.GetPendingSourceBytes() != 1600 ||
        source.GetSourcePosition() != 1) {
        fprintf(stderr, "Rejected loop changed the accepted tail or source position\n");
        return 1;
    }

    source.m_BufferSize = 1600;
    source.QueueFromPosition(0);
    if (source.m_TotalBytesPushed != 32000 || source.GetPendingSourceBytes() != 32000) {
        fprintf(stderr, "Short loop did not queue one second of stereo audio\n");
        return 1;
    }

    source.m_Format.nChannels = 1;
    source.m_Format.nBlockAlign = 2;
    source.m_IsLooping = FALSE;
    source.QueueFromPosition(200);
    if (source.m_TotalBytesPushed != 1400 || SDL_GetAudioStreamQueued(source.m_Stream) != 2800 ||
        source.GetSourcePosition() != 200) {
        fprintf(stderr, "Mono playback position must use source bytes\n");
        return 1;
    }
    // Remix the same unread bytes across the ring boundary.
    source.m_IsPlaying = TRUE;
    source.m_IsStreamed = TRUE;
    source.m_WritePos = 600;
    source.RefreshQueuedAudio();
    if (source.m_TotalBytesPushed != 1400 || source.GetPendingSourceBytes() != 1400 ||
        source.GetSourcePosition() != 200) {
        fprintf(stderr, "Replaying pending audio advanced the source position\n");
        return 1;
    }
    return 0;
}
