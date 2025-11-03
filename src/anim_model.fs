#version 330 core
out vec4 FragColor;

in vec2 TexCoords;
in vec3 FragPos;
in vec3 Normal;

uniform sampler2D texture_diffuse1;

void main()
{
    // Simple lighting
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.3));
    vec3 norm = normalize(Normal);
    float diff = max(dot(norm, lightDir), 0.0);

    // Ambient + diffuse lighting
    vec3 ambient = vec3(0.4);
    vec3 diffuse = vec3(0.6) * diff;

    vec4 texColor = texture(texture_diffuse1, TexCoords);
    vec3 result = (ambient + diffuse) * texColor.rgb;

    FragColor = vec4(result, texColor.a);
}
