
/*
 *   Shader [rose.vert]
 */

#version 450

layout(location = 0) in vec2 in_position;
layout(location = 1) in vec2 in_uv;
layout(location = 2) in vec4 in_color;

layout(location = 0) out vec2 out_uv;
layout(location = 1) out vec4 out_color;

layout(set = 1, binding = 0, std140) uniform Draw {
	vec4  tint;
	vec4  uv_rect;
	vec2  screen;
	vec2  offset;
	float scale;
} draw;

void main()
{
	vec2 pixel = (in_position * draw.scale) + draw.offset;
	vec2 ndc   = ((pixel / draw.screen) * 2.0) - 1.0;
	
	gl_Position  = vec4(ndc.x, -ndc.y, 0.0, 1.0);
	gl_PointSize = 1.0;
	out_uv       = draw.uv_rect.xy + (in_uv * draw.uv_rect.zw);
	out_color    = in_color * draw.tint;
}

