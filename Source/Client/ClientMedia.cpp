#include "Core.h"

#include "Client.h"
#include "FileSystem.h"
#include "GameOptions.h"
#include "Log.h"
#include "MsgStr.h"
#include "SoundManager.h"
#include "Text.h"
#include "Timer.h"
#include "Utils.h"

using namespace std;

void FOClient::SoundProcess()
{
    // Manager
    SndMngr.Process();

    // Ambient
    static uint next_ambient = 0;
    if( Timer::GameTick() > next_ambient )
    {
        if( IsMainScreen( CLIENT_MAIN_SCREEN_GAME ) )
            SndMngr.PlayAmbient( MsgGM->GetStr( STR_MAP_AMBIENT_( HexMngr.GetCurPidMap() ) ) );
        next_ambient = Timer::GameTick() + Random( AMBIENT_SOUND_TIME / 2, AMBIENT_SOUND_TIME );
    }
}

void FOClient::AddVideo( const char* video_name, bool can_stop, bool clear_sequence )
{
    // Stop current
    if( clear_sequence && ShowVideos.size() )
        StopVideo();

    // Show parameters
    ShowVideo sw;

    // Paths
    char  str[MAX_FOPATH];
    Str::Copy( str, video_name );
    char* sound = Str::Substring( str, "|" );
    if( sound )
    {
        *sound = 0;
        sound++;
        if( !Str::Substring( sound, "/" ) )
            sw.SoundName = FileManager::GetPath( PATH_VIDEO );
        sw.SoundName += sound;
    }
    if( !Str::Substring( str, "/" ) )
        sw.FileName = FileManager::GetPath( PATH_VIDEO );
    sw.FileName += str;

    // Add video in sequence
    sw.CanStop = can_stop;
    ShowVideos.push_back( sw );

    // Instant play
    if( ShowVideos.size() == 1 )
    {
        // Clear screen
        if( SprMngr.BeginScene( COLOR_XRGB( 0, 0, 0 ) ) )
            SprMngr.EndScene();

        // Play
        PlayVideo();
    }
}

void FOClient::PlayVideo()
{
    // Start new context
    ShowVideo& video = ShowVideos[0];
    CurVideo = new VideoContext();
    CurVideo->CurFrame = 0;
    CurVideo->StartTime = Timer::AccurateTick();
    CurVideo->AverageRenderTime = 0.0;

    // Open file
    if( !CurVideo->RawData.LoadFile( video.FileName.c_str(), PATH_DATA ) )
    {
        WriteLogF( _FUNC_, " - Video file<%s> not found.\n", video.FileName.c_str() );
        SAFEDEL( CurVideo );
        NextVideo();
        return;
    }

    // Initialize Theora stuff
    ogg_sync_init( &CurVideo->SyncState );

    for( uint i = 0; i < CurVideo->SS.COUNT; i++ )
        CurVideo->SS.StreamsState[i] = false;
    CurVideo->SS.MainIndex = -1;

    th_info_init( &CurVideo->VideoInfo );
    th_comment_init( &CurVideo->Comment );
    CurVideo->SetupInfo = NULL;
    while( true )
    {
        int stream_index = VideoDecodePacket();
        if( stream_index < 0 )
        {
            WriteLogF( _FUNC_, " - Decode header packet fail.\n" );
            SAFEDEL( CurVideo );
            NextVideo();
            return;
        }
        int r = th_decode_headerin( &CurVideo->VideoInfo, &CurVideo->Comment, &CurVideo->SetupInfo, &CurVideo->Packet );
        if( !r )
        {
            if( stream_index != CurVideo->SS.MainIndex )
            {
                while( true )
                {
                    stream_index = VideoDecodePacket();
                    if( stream_index == CurVideo->SS.MainIndex )
                        break;
                    if( stream_index < 0 )
                    {
                        WriteLogF( _FUNC_, " - Seek first data packet fail.\n" );
                        SAFEDEL( CurVideo );
                        NextVideo();
                        return;
                    }
                }
            }
            break;
        }
        else
        {
            CurVideo->SS.MainIndex = stream_index;
        }
    }

    CurVideo->Context = th_decode_alloc( &CurVideo->VideoInfo, CurVideo->SetupInfo );

    // Create texture
    if( !SprMngr.CreateRenderTarget( CurVideo->RT, false, false, CurVideo->VideoInfo.pic_width, CurVideo->VideoInfo.pic_height ) )
    {
        WriteLogF( _FUNC_, " - Can't create render target.\n" );
        SAFEDEL( CurVideo );
        NextVideo();
        return;
    }

    // Start sound
    if( video.SoundName != "" )
    {
        MusicVolumeRestore = SndMngr.GetMusicVolume();
        SndMngr.SetMusicVolume( 100 );
        SndMngr.PlayMusic( video.SoundName.c_str(), 0, 0 );
    }
}

int FOClient::VideoDecodePacket()
{
    ogg_stream_state* streams = CurVideo->SS.Streams;
    bool*             initiated_stream = CurVideo->SS.StreamsState;
    uint              num_streams = CurVideo->SS.COUNT;
    ogg_packet*       packet = &CurVideo->Packet;

    int               b = 0;
    int               rv = 0;
    for( uint i = 0; initiated_stream[i] && i < num_streams; i++ )
    {
        int a = ogg_stream_packetout( &streams[i], packet );
        switch( a )
        {
            case  1:
                b = i + 1;
            case  0:
            case -1:
                break;
        }
    }
    if( b )
        return rv = b - 1;

    do
    {
        ogg_page op;
        while( ogg_sync_pageout( &CurVideo->SyncState, &op ) != 1 )
        {
            int left = CurVideo->RawData.GetFsize() - CurVideo->RawData.GetCurPos();
            int bytes = min( 1024, left );
            if( !bytes )
                return -2;
            char* buffer = ogg_sync_buffer( &CurVideo->SyncState, bytes );
            CurVideo->RawData.CopyMem( buffer, bytes );
            ogg_sync_wrote( &CurVideo->SyncState, bytes );
        }

        if( ogg_page_bos( &op ) && rv != 1 )
        {
            uint i = 0;
            while( initiated_stream[i] && i < num_streams )
                i++;
            if( !initiated_stream[i] )
            {
                int a = ogg_stream_init( &streams[i], ogg_page_serialno( &op ) );
                initiated_stream[i] = true;
                if( a )
                    return -1;
                else
                    rv = 1;
            }
        }

        for( uint i = 0; initiated_stream[i] && i < num_streams; i++ )
        {
            ogg_stream_pagein( &streams[i], &op );
            int a = ogg_stream_packetout( &streams[i], packet );
            switch( a )
            {
                case  1:
                    rv = i;
                    b = i + 1;
                case  0:
                case -1:
                    break;
            }
        }
    }
    while( !b );

    return rv;
}

void FOClient::RenderVideo()
{
    // Count function call time to interpolate output time
    double render_time = Timer::AccurateTick();

    // Calculate next frame
    double cur_second = (render_time - CurVideo->StartTime + CurVideo->AverageRenderTime) / 1000.0;
    uint   new_frame = (uint)floor( cur_second * (double)CurVideo->VideoInfo.fps_numerator / (double)CurVideo->VideoInfo.fps_denominator + 0.5 );
    uint   skip_frames = new_frame - CurVideo->CurFrame;
    if( !skip_frames )
        return;
    bool last_frame = false;
    CurVideo->CurFrame = new_frame;

    // Process frames
    for( uint f = 0; f < skip_frames; f++ )
    {
        // Decode frame
        int r = th_decode_packetin( CurVideo->Context, &CurVideo->Packet, NULL );
        if( r != TH_DUPFRAME )
        {
            if( r )
            {
                WriteLogF( _FUNC_, " - Frame does not contain encoded video data, error<%d>.\n", r );
                NextVideo();
                return;
            }

            // Decode color
            r = th_decode_ycbcr_out( CurVideo->Context, CurVideo->ColorBuffer );
            if( r )
            {
                WriteLogF( _FUNC_, " - th_decode_ycbcr_out() fail, error<%d>\n.", r );
                NextVideo();
                return;
            }
        }

        // Seek next packet
        do
        {
            r = VideoDecodePacket();
            if( r == -2 )
            {
                last_frame = true;
                break;
            }
        }
        while( r != CurVideo->SS.MainIndex );
        if( last_frame )
            break;
    }

    // Data offsets
    char di, dj;
    switch( CurVideo->VideoInfo.pixel_fmt )
    {
        case TH_PF_420:
            di = 2;
            dj = 2;
            break;
        case TH_PF_422:
            di = 2;
            dj = 1;
            break;
        case TH_PF_444:
            di = 1;
            dj = 1;
            break;
        default:
            WriteLogF( _FUNC_, " - Wrong pixel format.\n" );
            NextVideo();
            return;
    }

    // Render
    uint w = CurVideo->VideoInfo.pic_width;
    uint h = CurVideo->VideoInfo.pic_height;
    SprMngr.PushRenderTarget( CurVideo->RT );
    GL( glMatrixMode( GL_PROJECTION ) );
    GL( glLoadIdentity() );
    GL( gluOrtho2D( 0, w, h, 0 ) );
    GL( glMatrixMode( GL_MODELVIEW ) );
    GL( glLoadIdentity() );
    GL( glDisable( GL_TEXTURE_2D ) );
    GL( glDisable( GL_POINT_SMOOTH ) );
    glBegin( GL_POINTS );
    for( uint y = 0; y < h; y++ )
    {
        for( uint x = 0; x < w; x++ )
        {
            // Get YUV
            th_ycbcr_buffer& cbuf = CurVideo->ColorBuffer;
            uint8            cy = *(cbuf[0].data + y * cbuf[0].stride + x);
            uint8            cu = *(cbuf[1].data + y / dj * cbuf[1].stride + x / di);
            uint8            cv = *(cbuf[2].data + y / dj * cbuf[2].stride + x / di);

            // Convert YUV to RGB
            float cr = cy + 1.402f * (cv - 127);
            float cg = cy - 0.344f * (cu - 127) - 0.714f * (cv - 127);
            float cb = cy + 1.722f * (cu - 127);

            // Draw
            glColor3f( cr / 255.0f, cg / 255.0f, cb / 255.0f );
            glVertex2f( (float)x, (float)y + 1.0f );
        }
    }
    GL( glEnd() );
    GL( glEnable( GL_TEXTURE_2D ) );
    GL( glEnable( GL_POINT_SMOOTH ) );
    SprMngr.PopRenderTarget();

    // Render to window
    float mw = (float)MODE_WIDTH;
    float mh = (float)MODE_HEIGHT;
    float k = min( mw / w, mh / h );
    w = (uint)( (float)w * k );
    h = (uint)( (float)h * k );
    int x = (MODE_WIDTH - w) / 2;
    int y = (MODE_HEIGHT - h) / 2;
    if( SprMngr.BeginScene( COLOR_XRGB( 0, 0, 0 ) ) )
    {
        Rect r = Rect( x, y, x + w, y + h );
        SprMngr.DrawRenderTarget( CurVideo->RT, false, NULL, &r );
        SprMngr.EndScene();
    }

    // Store render time
    render_time = Timer::AccurateTick() - render_time;
    if( CurVideo->AverageRenderTime > 0.0 )
        CurVideo->AverageRenderTime = (CurVideo->AverageRenderTime + render_time) / 2.0;
    else
        CurVideo->AverageRenderTime = render_time;

    // Last frame
    if( last_frame )
        NextVideo();
}

void FOClient::NextVideo()
{
    if( ShowVideos.size() )
    {
        // Clear screen
        if( SprMngr.BeginScene( COLOR_XRGB( 0, 0, 0 ) ) )
            SprMngr.EndScene();

        // Stop current
        StopVideo();
        ShowVideos.erase( ShowVideos.begin() );

        // Manage next
        if( ShowVideos.size() )
        {
            PlayVideo();
        }
        else
        {
            ScreenFadeOut();
            if( MusicAfterVideo != "" )
            {
                SndMngr.PlayMusic( MusicAfterVideo.c_str() );
                MusicAfterVideo = "";
            }
        }
    }
}

void FOClient::StopVideo()
{
    // Video
    if( CurVideo )
    {
        ogg_sync_clear( &CurVideo->SyncState );
        th_info_clear( &CurVideo->VideoInfo );
        th_setup_free( CurVideo->SetupInfo );
        th_decode_free( CurVideo->Context );
        SprMngr.DeleteRenderTarget( CurVideo->RT );
        SAFEDEL( CurVideo );
    }

    // Music
    SndMngr.StopMusic();
    if( MusicVolumeRestore != -1 )
    {
        SndMngr.SetMusicVolume( MusicVolumeRestore );
        MusicVolumeRestore = -1;
    }
}
