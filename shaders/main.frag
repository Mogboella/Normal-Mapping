#version 330 core
out vec4 FragColor;

in vec3 Position;
in vec2 TexCoords;
in mat3 TBN;

uniform vec3 cameraPos;
uniform samplerCube skybox;
uniform sampler2D normalMap;
uniform sampler2D diffuseMap;

uniform int useNormalMap;
uniform bool hasDiffuseMap;

uniform float normalMappingIntensity;

uniform float ambientStrength;
uniform float roughness;
uniform float metallic;
uniform vec3 lightPos;
uniform vec3 lightColor;

const float PI = 3.14159265359;

float fresnel(float cosTheta, float F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

float beckmannDistribution(float NdotH, float roughness)
{
    float m_squared = roughness * roughness;
    float r1 = 1.0 / (4.0 * m_squared * pow(NdotH, 4.0));
    float r2 = (NdotH * NdotH - 1.0) / (m_squared * NdotH * NdotH);
    return r1 * exp(r2);
}

float geometricShadowing(float NdotH, float NdotV, float NdotL, float VdotH)
{
    float two_NdotH = 2.0 * NdotH;
    float g1 = (two_NdotH * NdotV) / VdotH;
    float g2 = (two_NdotH * NdotL) / VdotH;
    return min(1.0, min(g1, g2));
}

void main()
{
    vec3 normal;
    if (useNormalMap == 1){
        vec3 tangentNormal = texture(normalMap, TexCoords).rgb;
        tangentNormal = tangentNormal * 2.0 - 1.0;
        tangentNormal.xy *= normalMappingIntensity;
        tangentNormal = normalize(tangentNormal);
        normal = normalize(TBN * tangentNormal);
    } else {
        normal = normalize(TBN[2]);
    }
    
    vec3 viewDir = normalize(cameraPos - Position);
    
    vec3 diffuseColor;
    if (hasDiffuseMap)
        diffuseColor = texture(diffuseMap, TexCoords).rgb;
    else
        diffuseColor = vec3(1.0, 0.0, 1.0);
    
    vec3 lightDir = normalize(lightPos - Position);
    float distance = length(lightPos - Position);
    float attenuation = 1.0 / (1.0 + 0.09 * distance + 0.032 * distance * distance);
    
    float NdotL = max(0.0, dot(normal, lightDir));
    vec3 color = vec3(0.0);
    
    if (NdotL > 0.0) 
    {
        vec3 H = normalize(lightDir + viewDir);
        float NdotH = max(0.0, dot(normal, H));
        float NdotV = max(0.0, dot(normal, viewDir));
        float VdotH = max(0.0, dot(viewDir, H));
        
        float F0 = mix(0.04, 1.0, metallic);
        float F = fresnel(VdotH, F0);
      
        float D = beckmannDistribution(NdotH, roughness);
        float G = geometricShadowing(NdotH, NdotV, NdotL, VdotH);
        
        float specular = (F * D * G) / (PI * NdotL * NdotV + 0.001);
        
        vec3 diffuse = diffuseColor * (1.0 - metallic) / PI;
        
        color = (diffuse + specular * diffuseColor) * lightColor * attenuation * NdotL;
    }
   
    vec3 ambient = vec3(ambientStrength) * diffuseColor * texture(skybox, normal).rgb;
    
    color += ambient;
    color = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(color, 1.0);
}
