#pragma once

// Last smoke frame only. Exercise the actual linked programs over the map.
static bool CheckScenePixels()
{
    const float quad[] = { -1,-1,0,0, 1,-1,1,0, -1,1,0,1, 1,1,1,1 };
    const float identity[] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
    const float bone[] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, .25f,0,0,1 };
    uint texels[64] = {};
    for( int y = 2; y < 6; ++y )
        for( int x = 2; x < 6; ++x )
            texels[y * 8 + x] = 0xffffffff;

    GLuint vao, buffer, texture;
    glGenVertexArrays( 1, &vao );
    glBindVertexArray( vao );
    glGenBuffers( 1, &buffer );
    glBindBuffer( GL_ARRAY_BUFFER, buffer );
    glBufferData( GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW );
    glActiveTexture( GL_TEXTURE0 );
    glGenTextures( 1, &texture );
    glBindTexture( GL_TEXTURE_2D, texture );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, texels );
    glDisable( GL_BLEND );
    glDisable( GL_DEPTH_TEST );
    glEnable( GL_SCISSOR_TEST );
    glClearColor( 0, 0, 0, 1 );
    bool ok = true;
    int x = 0;
    for( auto* effect : { Effect::Simple3d, Effect::Skinned3d, Effect::Contour } )
    {
        const GLuint program = effect->Program;
        glUseProgram( program );
        auto uniform = [program]( const char* name ) { return glGetUniformLocation( program, name ); };
        glUniformMatrix4fv( uniform( "ProjectionMatrix" ), 1, GL_FALSE, identity );
        glUniform1i( uniform( "ColorMap" ), 0 );
        const bool contour = effect == Effect::Contour;
        const GLuint uv = contour ? 2 : 3;
        glEnableVertexAttribArray( 0 );
        glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr );
        glEnableVertexAttribArray( uv );
        glVertexAttribPointer( uv, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)) );
        if( contour )
        {
            glVertexAttrib4f( 1, 1, 0, 0, 0 );
            glUniform4f( uniform( "ColorMapSize" ), 8, 8, .125f, .125f );
            glUniform4f( uniform( "SpriteBorder" ), 0, 0, 1, 1 );
        }
        else
        {
            glVertexAttrib3f( 1, 0, 0, 1 );
            glVertexAttrib4f( 8, 1, 0, 0, 0 );
            glVertexAttrib4f( 9, 0, 0, 0, 0 );
            glUniform1f( uniform( "BoneInfluences" ), 1 );
            glUniformMatrix4fv( uniform( "WorldMatrix" ), 1, GL_FALSE, identity );
            glUniformMatrix4fv( uniform( "WorldMatrices[0]" ), 1, GL_FALSE, bone );
            glUniform4f( uniform( "MaterialDiffuse" ), 0, 1, 0, 1 );
            glUniform4f( uniform( "MaterialAmbient" ), 0, 0, 0, 0 );
        }
        glViewport( x, 0, 64, 64 );
        glScissor( x, 0, 64, 64 );
        glClear( GL_COLOR_BUFFER_BIT );
        glDrawArrays( GL_TRIANGLE_STRIP, 0, 4 );
        uint pixels[64];
        glReadPixels( x, 36, 64, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels );
        for( int i = 0; i < 64; ++i )
        {
            const bool edge = (i >= 8 && i < 16) || (i >= 48 && i < 56);
            const int left = effect == Effect::Skinned3d ? 24 : 16;
            const uint expected = contour ? (edge ? 255 : 0) : (i >= left && i < left + 32 ? 0xff00 : 0);
            if( (pixels[i] & 0xffffff) != expected )
                ok = false;
        }
        x += 64;
    }
    glDisable( GL_SCISSOR_TEST );
    glUseProgram( 0 );
    glDeleteVertexArrays( 1, &vao );
    glDeleteBuffers( 1, &buffer );
    glDeleteTextures( 1, &texture );
    return ok;
}
