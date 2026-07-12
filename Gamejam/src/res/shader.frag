#version 330

uniform float screenScale;
uniform sampler2D texture0;

in vec2 fragTexCoord;
in vec4 fragColor;

out vec4 finalColor;

float rand(vec2 co){
    return fract(sin(dot(co, vec2(12.9898, 78.233))) * 43758.5453);
}

void main()
{
    finalColor = texture(texture0, fragTexCoord) * vec4(rand(fragTexCoord.xy), rand(fragTexCoord.xy + vec2(1242, 126)), 1, 1);
}

