#version 150

#ifdef VERTEX_SHADER
uniform mat4 ProjectionMatrix;

in vec2 InPosition;
in vec4 InColor;

out vec4 Color;

void main( void )
{
    gl_Position = ProjectionMatrix * vec4( InPosition, 0.0, 1.0 );
    Color = InColor;
}
#endif

#ifdef FRAGMENT_SHADER
out vec4 FragColor;
in vec4 Color;

void main( void )
{
    FragColor = Color;
}
#endif
