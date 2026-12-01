#version 460 core
in vec3 vNormal;
in vec2 vUV;
out vec4 FragColor;

uniform vec3 uColor;
uniform bool uUseTexture;
uniform sampler2D uTexture;
uniform vec2 uUVOffset;
uniform vec2 uUVScale;

void main()
{
    vec3 base = uUseTexture ? texture(uTexture, uUVOffset + vUV * uUVScale).rgb : uColor;
    vec3 lightDirection = normalize(vec3(-0.35, 0.9, 0.45));
    float diffuse = max(dot(normalize(vNormal), lightDirection), 0.0);
    FragColor = vec4(base * uColor * (0.42 + 0.58 * diffuse), 1.0);
}
