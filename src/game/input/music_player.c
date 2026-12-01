/* Modular unit input/music_player: Music_StopCurrentTrack, Music_StopAmbientStream, Music_PlayAmbientStream and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"


void Music_StopCurrentTrack(void) {
    Music_ReleaseSequence();
}

void Music_StopAmbientStream(void) {
    if (gMusic_StopAmbientStream_State != -1) {
        SeqPlayer_StopBySeqId(gMusic_StopAmbientStream_State);
        gMusic_StopAmbientStream_State = -1;
    }
}

s32 Music_PlayAmbientStream(s32 stream_id, s32 flags) {
    s32 seq_handle;

    if (gMusic_PlayAmbientStream_Buffer[0] == 0) {
        return -1;
    }
    if (gMusic_StopAmbientStream_State != -1) {
        if ((SeqPlayer_IsSeqPlaying(gMusic_StopAmbientStream_State) & 0xFF) != 0) {
            SeqPlayer_StopBySeqId(gMusic_StopAmbientStream_State);
        }
    }
    seq_handle = SeqPlayer_PlaySequence((u32)stream_id, 0x2EE0, (s8)0xFF, (s8)(flags & 0xFF), 0x40, 0, 0);
    gMusic_StopAmbientStream_State = seq_handle;
    return seq_handle;
}

void Music_ReleaseSequence(void) {
    if (gMusic_ReleaseSequence_State_2 != -1) {
        AudioSeq_ReleaseAndStopPlayerLocked(gMusic_ReleaseSequence_State_2);
        gMusic_ReleaseSequence_State_2 = -1;
    }
    gMusic_ReleaseSequence_State_1 = -1;
}

void Input_RestartMusicTrackId(s32 track_id) {
    gMusic_ReleaseSequence_State_1 = -1;
    Music_PlaySequence(track_id);
}

void Music_RestartCurrentTrack(void) {
    Input_RestartMusicTrackId(gMusic_ReleaseSequence_State_1);
}

s32 Music_PlaySequence(s32 track_id) {
    const InputMusicTrackEntry *tracks = Input_GetMusicTrackTable();
    s32 idx;

    if (gSfx_Play2D_Flag == 0 || track_id == gMusic_ReleaseSequence_State_1) {
        return -1;
    }
    idx = 0;
    while (tracks[idx].rom_start != 0) {
        if (tracks[idx].track_id == (u16)track_id) {
            s32 player_handle;

            Music_ReleaseSequence();
            gMusic_ReleaseSequence_State_1 = track_id;
            Dma_RomReadSync(
                (OpaquePtr)(uintptr_t)(u32)(gMusic_PlaySequence_State),
                (s32)tracks[idx].rom_start,
                tracks[idx].rom_end - tracks[idx].rom_start);
            player_handle = AudioBank_StartMusicTrack(
                tracks[idx].bank_id,
                tracks[idx].track_id,
                gMusic_PlaySequence_State,
                NULL);
            gMusic_ReleaseSequence_State_2 = player_handle;
            return player_handle;
        }
        idx++;
    }
    return -1;
}
