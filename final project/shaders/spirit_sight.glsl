#version 330

uniform sampler2D texture0;
uniform float spiritSight;

in vec2 fragTexCoord;
in vec2 fragPosition;

out vec4 finalColor;

void main()
{
    vec4 color = texture(texture0, fragTexCoord);
    if (spiritSight > 0.5)
    {
        finalColor = vec4(color.r * 0.18, color.g * 0.90, color.b * 0.92, color.a * 0.18);
    }
    else
    {
        finalColor = vec4(color.rgb, 0.0);
    }
}
