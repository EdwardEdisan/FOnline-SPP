#version 150

#ifdef VERTEX_SHADER
uniform mat4 ProjectionMatrix;

in vec2 InPosition;
in vec2 InTexCoord;

out vec2 TexCoord;

void main( void )
{
    gl_Position = ProjectionMatrix * vec4( InPosition, 0.0, 1.0 );
    TexCoord = InTexCoord;
}
#endif

#ifdef FRAGMENT_SHADER
out vec4 FragColor;
uniform sampler2D ColorMap;

in vec2 TexCoord;

void main( void )
{
    vec4 color = texture( ColorMap, TexCoord );
    float gray = (color.r + color.g + color.b) / 3.0;
    FragColor = vec4( vec3( gray < 0.2 || gray > 0.9 ? 0.0 : 1.0 ), color.a );
}
#endif
