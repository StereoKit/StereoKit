#include "stereokit.hlsli"

// The caster for cutout surfaces like leaves. The texture comes from whatever
// Material this is a variant of, so the shadow always matches it.

//--tex_trans = 0,0,1,1
//--diffuse   = white
//--cutoff    = 0.5

float4       tex_trans;
float        cutoff;
Texture2D    diffuse   : register(t0);
SamplerState diffuse_s : register(s0);

///////////////////////////////////////////

struct vsIn {
	float4 pos  : SV_Position;
	float3 norm : NORMAL0;
	float2 uv   : TEXCOORD0;
	float4 col  : COLOR0;
};
struct psIn {
	float4 pos : SV_Position;
	float2 uv  : TEXCOORD0;
};

///////////////////////////////////////////

psIn vs(vsIn input, sk_ids_t ids) {
	psIn o;

	float4 world = mul(input.pos, sk_inst[ids.inst].world);
	o.pos        = mul(world,     sk_viewproj[ids.view]);
	o.uv         = (input.uv * tex_trans.zw) + tex_trans.xy;
	return o;
}

///////////////////////////////////////////

float4 ps(psIn input) : SV_TARGET {
	clip(diffuse.Sample(diffuse_s, input.uv).a - cutoff);
	return float4(1, 1, 1, 1);
}
