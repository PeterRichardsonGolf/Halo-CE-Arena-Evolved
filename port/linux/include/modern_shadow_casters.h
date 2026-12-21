/*
MODERN_SHADOW_CASTERS.H

What of Modern Dynamic Shadows' renderer half is arithmetic alone, for the renderers that draw the lights' cubes through a
host (port/android/guest/modern_shadows_vk.c, port/switch/guest/modern_shadows_dk.c): a caster mesh's bounds, the cube
faces a posed caster can touch, and the receivers' GLSL. The OpenGL renderer's own copy is in modern_shadows_gl.c
(upstream's), which these follow line for line: a change there is one to make here.
*/

#ifndef MODERN_SHADOW_CASTERS_H
#define MODERN_SHADOW_CASTERS_H

#include "modern_shadows.h"

enum { MODERN_SHADOW_NODES = 64 };

struct modern_shadow_bounds
{
	int bounded;
	unsigned int nodes[2];
	float minimum[3], maximum[3];
};

/* A blend of two transformed vertices stays in the union's bounding box. Retaining all used bones makes this
conservative for animated models too. */
static inline void modern_shadow_mesh_bounds(struct modern_shadow_bounds *mesh, const struct modern_shadow_vertex *vertices,
	int count)
{
	int i, axis, node;
	mesh->nodes[0] = mesh->nodes[1] = 0;
	mesh->bounded = 0;
	for (i = 0; i < count; i++)
	{
		const struct modern_shadow_vertex *v = &vertices[i];
		if (!(v->weight >= 0 && v->weight <= 1)) return;
		for (axis = 0; axis < 3; axis++)
		{
			float p = v->position[axis];
			if (!(p > -1.e30f && p < 1.e30f)) return;
			if (!i || p < mesh->minimum[axis]) mesh->minimum[axis] = p;
			if (!i || p > mesh->maximum[axis]) mesh->maximum[axis] = p;
		}
		for (axis = 0; axis < 2; axis++)
		{
			if (!(v->nodes[axis] >= 0 && v->nodes[axis] < MODERN_SHADOW_NODES)) return;
			node = (int)v->nodes[axis];
			if ((axis ? 1.f - v->weight : v->weight) > 0)
				mesh->nodes[node / 32] |= 1U << (node % 32);
		}
	}
	mesh->bounded = count > 0;
}

/* Bounds of all posed mesh nodes relative to origin, including the rounding margin used by the point-light
projection. */
static inline int modern_shadow_posed_bounds(const struct modern_shadow_bounds *mesh, const float *matrices, int count,
	const float origin[3], float minimum[3], float maximum[3])
{
	int node, axis, j, first = 1;
	if (!mesh->bounded) return 0;
	for (node = 0; node < MODERN_SHADOW_NODES; node++)
	{
		const float *m;
		if (!(mesh->nodes[node / 32] & (1U << (node % 32)))) continue;
		if (node >= count) return 0;
		m = matrices + node * 16;
		if (m[3] != 0 || m[7] != 0 || m[11] != 0 || m[15] != 1) return 0;
		for (axis = 0; axis < 3; axis++)
		{
			float low = m[12 + axis], high = low, margin;
			for (j = 0; j < 3; j++)
			{
				float a = m[j * 4 + axis] * mesh->minimum[j];
				float b = m[j * 4 + axis] * mesh->maximum[j];
				low += a < b ? a : b;
				high += a > b ? a : b;
			}
			if (!(low > -1.e30f && high < 1.e30f)) return 0;
			margin = .0001f * (1.f + (low < 0 ? -low : low) + (high < 0 ? -high : high));
			low -= origin[axis] + margin;
			high -= origin[axis] - margin;
			if (first || low < minimum[axis]) minimum[axis] = low;
			if (first || high > maximum[axis]) maximum[axis] = high;
		}
		first = 0;
	}
	return !first;
}

/* the faces of a light's cube a posed mesh can touch (bit n: face n), 0 if it is out of the light's reach, all six
when its bounds are not known */
static inline int modern_shadow_mesh_faces(const struct modern_shadow_bounds *mesh, const float *matrices, int count,
	const float light[4])
{
	float minimum[3], maximum[3], distance = 0.f;
	int axis, j, face, faces = 0;
	if (!modern_shadow_posed_bounds(mesh, matrices, count, light, minimum, maximum)) return 63;
	for (axis = 0; axis < 3; axis++)
	{
		float d = minimum[axis] > 0 ? minimum[axis] : maximum[axis] < 0 ? -maximum[axis] : 0;
		distance += d * d;
	}
	if (distance > light[3] * light[3]) return 0;
	for (face = 0; face < 6; face++)
	{
		float depth;
		axis = face / 2;
		depth = face & 1 ? -minimum[axis] : maximum[axis];
		if (depth < .00001f) continue;
		for (j = 0; j < 3; j++)
			if (j != axis && (depth + maximum[j] < 0 || depth - minimum[j] < 0)) break;
		if (j == 3) faces |= 1 << face;
	}
	return faces;
}

/* the casters' shaders (modern_shadows_gl.c's create_resources), GLSL 450: the bones are a buffer the draw's bone_base
counts from, the rest push constants; set and binding declarations as the renderer has them */
#define MODERN_SHADOW_CASTER_CONSTANTS \
	"layout(push_constant) uniform caster { vec4 light; vec4 uv_transform[2]; int face; int alpha_test; int bone_base; int unused; };\n"

static inline const char *modern_shadow_caster_vertex_glsl(void)
{
	/* Keep the perspective near plane below the receiver tolerance. Reversed 32-bit floating depth retains relative
	precision at distance; mesh_faces and the receiver decoder use the same 0.00001 value. */
	return
		"#version 450\n"
		"layout(location=0) in vec3 position;\n"
		"layout(location=1) in vec2 nodes;\n"
		"layout(location=2) in float weight;\n"
		"layout(location=3) in vec2 uv;\n"
		"layout(std430, set=0, binding=0) readonly buffer bones_block { mat4 bones[]; };\n"
		MODERN_SHADOW_CASTER_CONSTANTS
		"layout(location=0) out vec2 texcoord;\n"
		"void main() {\n"
		" vec4 p = mix(bones[bone_base+int(nodes.y)]*vec4(position,1), bones[bone_base+int(nodes.x)]*vec4(position,1),weight);\n"
		" texcoord=vec2(dot(vec4(uv,0,1),uv_transform[0]),dot(vec4(uv,0,1),uv_transform[1]));\n"
		" vec3 d=p.xyz-light.xyz; vec3 v;\n"
		" if(face==0) v=vec3(-d.z,-d.y,d.x);\n"
		" else if(face==1) v=vec3(d.z,-d.y,-d.x);\n"
		" else if(face==2) v=vec3(d.x,d.z,d.y);\n"
		" else if(face==3) v=vec3(d.x,-d.z,-d.y);\n"
		" else if(face==4) v=vec3(d.x,-d.y,d.z);\n"
		" else v=vec3(-d.x,-d.y,-d.z);\n"
		" float n=0.00001; float f=light.w;\n"
		" gl_Position=vec4(v.xy,n*(f-v.z)/(f-n),v.z);\n}\n";
}

static inline const char *modern_shadow_caster_fragment_glsl(void)
{
	return
		"#version 450\n"
		"layout(location=0) in vec2 texcoord;\n"
		"layout(set=1, binding=0) uniform sampler2D alpha_map;\n"
		MODERN_SHADOW_CASTER_CONSTANTS
		"void main() {\n"
		" if(alpha_test!=0 && texture(alpha_map,texcoord).a <= (127.0/255.0)) discard;\n"
		"}\n";
}

/* The receivers' functions (modern_shadows_gl.c's modern_shadow_emit, the local lights' part): the pixel shader declares
before them its two cubes, modern_depth and modern_depth_other, and vec4 modern_light, modern_light_other and
modern_parameters (x, y: whether light 0, 1 has a cube; z: 1 for the soft filter; w: the world receivers' extent). */
static inline const char *modern_shadow_receiver_glsl(void)
{
	return
		"#define modern_slots modern_parameters.xy\n"
		"#define modern_soft int(modern_parameters.z)\n"
		"#define modern_extent modern_parameters.w\n"
		"float shadow_visible(float receiver, float blocker) { return step(receiver,blocker); }\n"
		"float shadow_filter4(vec4 samples, vec2 f) {\n"
		"    return mix(mix(samples.x,samples.y,f.x),mix(samples.z,samples.w,f.x),f.y);\n"
		"}\n"
		/* Compare at the sampled texel's ray on the receiver plane. A fixed depth offset either stripes grazing surfaces
		or detaches shadows. */
		"float modern_compare(samplerCube depth, float radius, vec3 sample_direction, vec3 receiver, vec3 normal) {\n"
		" vec3 a=abs(sample_direction); float major=max(a.x,max(a.y,a.z));\n"
		" vec3 d=sample_direction/major;\n"
		" float size=float(textureSize(depth,0).x);\n"
		" vec3 q=(clamp(floor((d*0.5+0.5)*size),vec3(0),vec3(size-1.0))+0.5)*(2.0/size)-1.0;\n"
		" bool x=a.x==major, y=!x && a.y==major; q=mix(q,sign(d),bvec3(x,y,!x && !y));\n"
		" float distance=length(receiver); float denominator=dot(q,normal);\n"
		" float numerator=dot(receiver,normal);\n"
		" if(dot(normal,normal)>0.5 && numerator*denominator<=0.0) return 1.0;\n"
		" float plane=abs(denominator)>0.000001?numerator/denominator*length(q):distance;\n"
		" float z=min((plane-max(0.0005,plane*0.00001))/radius,1.0);\n"
		" float stored=min(0.00001*length(q)/(0.00001+textureLod(depth,q,0.0).r*(radius-0.00001)),1.0);\n"
		" return shadow_visible(z,stored);\n}\n"
		"float modern_visibility_map(samplerCube depth, vec4 light, vec3 d, bool contributes, bool model) {\n"
		" vec3 n=cross(dFdx(d),dFdy(d)); float nl=length(n); n=nl>1.0e-20?n/nl:vec3(0);\n"
		" float distance=length(d); if(!contributes || distance<0.00001 || distance>=light.w) return 1.0;\n"
		" if(!model && modern_soft==0) return modern_compare(depth,light.w,d,d,n);\n"
		" vec3 direction=d, u=vec3(0), v=vec3(0); vec2 f=vec2(0);\n"
		" if(modern_soft!=0) {\n"
		"  vec3 a=abs(d); direction=d/max(a.x,max(a.y,a.z));\n"
		"  if(a.x>=a.y && a.x>=a.z) { u.y=1; v.z=1; f=direction.yz; }\n"
		"  else if(a.y>=a.z) { u.x=1; v.z=1; f=direction.xz; }\n"
		"  else { u.x=1; v.y=1; f=direction.xy; }\n"
		"  float half_size=float(textureSize(depth,0).x)*0.5;\n"
		"  f=fract(f*half_size+half_size-0.5); u/=half_size; v/=half_size; direction-=u*f.x+v*f.y;\n"
		" }\n"
		" if(!model) return shadow_filter4(vec4(modern_compare(depth,light.w,direction,d,n),modern_compare(depth,light.w,direction+u,d,n),\n"
		"  modern_compare(depth,light.w,direction+v,d,n),modern_compare(depth,light.w,direction+u+v,d,n)),f);\n"
		" vec4 samples=vec4(0);\n"
		" for(int tap=0;tap<=3*modern_soft;tap++) {\n"
		"  vec3 ray=direction; if((tap&1)!=0) ray+=u; if(tap>=2) ray+=v;\n"
		"  samples[tap]=modern_compare(depth,light.w,ray,d,n);\n"
		" }\n"
		" return shadow_filter4(samples,f);\n}\n"
		"float modern_visibility(vec3 d) { return modern_visibility_map(modern_depth,modern_light,d,true,true); }\n"
		"float modern_world(vec3 d,vec4 attenuation) { return modern_visibility_map(modern_depth,modern_light,d,any(notEqual(attenuation,vec4(0))),false); }\n"
		"float modern_model(int slot,vec3 p) { if(modern_slots[slot]<0.5) return 1.0;\n"
		" return slot==0?modern_visibility(p-modern_light.xyz):modern_visibility_map(modern_depth_other,modern_light_other,p-modern_light_other.xyz,true,true); }\n";
}

#endif
