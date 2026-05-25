
#version 430 core

in vec2 texCoord;

out vec4 fragColour;

uniform sampler2D sampler;

void main()
{
    vec3 colour = texture(sampler, texCoord).rgb;
    fragColour = vec4(colour, 1.0f);
}

