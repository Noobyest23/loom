#version 330 core

in vec3 vCol;
in vec2 vUV;

uniform sampler2D albedo;

out vec4 FragColor;

void main() {
   FragColor = texture(albedo, vUV);
}