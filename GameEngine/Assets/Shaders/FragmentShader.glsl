#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 FragColorOut;

uniform sampler2D texture1;
uniform vec3 uLightDir;
uniform vec3 uColor;

void main()
{
	float ambientStrength = 0.25f;
	vec3 ambient = ambientStrength * vec3(1.0f);

	vec3 norm = normalize(Normal);
	vec3 lightDir = normalize(-uLightDir);
	float diff = max(dot(norm, lightDir), 0.0f);
	vec3 diffuse = diff * vec3(1.0f);

	vec4 texColor = texture(texture1, TexCoords);

	vec3 result = (ambient + diffuse) * texColor.rgb * uColor;
	FragColorOut = vec4(result, 1.0f);
}