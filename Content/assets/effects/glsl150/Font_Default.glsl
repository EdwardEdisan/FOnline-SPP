#version 150

#ifdef VERTEX_SHADER
uniform mat4 ProjectionMatrix;

in vec2 InPosition;
in vec4 InColor;
in vec2 InTexCoord;

out vec4 Color;
out vec2 TexCoord;

void main( void )
{
    gl_Position = ProjectionMatrix * vec4( InPosition, 0.0, 1.0 );
    Color = InColor;
    TexCoord = InTexCoord;
}
#endif

#ifdef FRAGMENT_SHADER
out vec4 FragColor;
uniform sampler2D ColorMap;

in vec4 Color;
in vec2 TexCoord;

void main( void )
{
    vec4 texColor = texture( ColorMap, TexCoord );
    FragColor.rgb = ( texColor.rgb * Color.rgb ) * 2.0;
    FragColor.a = texColor.a * Color.a;
}
#endif
