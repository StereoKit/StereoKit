#pragma once

#include "../stereokit.h"
#include <sk_renderer.h>
#include "assets.h"

namespace sk {

struct material_gpu_t;

// Cache keys compare this as raw memory. The queue offset is separate, since
// it's the only part that isn't pipeline state.
struct material_state_t {
	uint32_t cull         : 2; // skr_cull_
	uint32_t depth_test   : 4; // skr_compare_
	uint32_t transparency : 3; // transparency_
	uint32_t depth_write  : 1;
	uint32_t depth_clamp  : 1;
	uint32_t wireframe    : 1;
	int32_t  queue_offset;
};

// Flags, so a lookup can accept more than one kind
enum material_prop_ {
	material_prop_value    = 1 << 0,
	material_prop_spec     = 1 << 1,
	material_prop_tex      = 1 << 2,
	material_prop_storage  = 1 << 3,
	material_prop_constant = 1 << 4,
	material_prop_asset    = material_prop_tex | material_prop_storage | material_prop_constant,
};

// Loads copy shared Materials on other threads while they're being edited, so
// a property never moves, and only its set flag and content ever change.
struct material_prop_t {
	material_prop_t *next;
	id_hash_t        name;
	material_prop_   kind;
	uint16_t         type;  // sksc_shader_var_, for values
	uint32_t         size;  // bytes, for values, which follow this struct
	int32_t          set;   // atomic, content is only meaningful when true
	union {
		asset_header_t *asset; // atomic, owned ref while set
		double          spec;
	};
};

// A cached lookup, valid while the version and texture state match
struct material_result_t {
	material_gpu_t *gpu;       // owned ref, null until first resolved
	uint32_t        version;   // sum of the Material's and the variant's
	int32_t         tex_count; // tex_change_count when tex_state was checked
	uint64_t        tex_state;
};

struct material_variant_t {
	material_t        material; // owned ref, null when unassigned
	material_result_t result;
};

// Not counting 0, which is the Material itself
#define MATERIAL_VARIANT_MAX 3

// A Material is only properties, the GPU side is found by content when drawn
struct _material_t {
	asset_header_t           header;
	shader_t                 shader;
	material_state_t         state;
	material_prop_t         *props;    // atomic, includes un-set ones
	int32_t                  version;  // atomic, goes up after every change that affects drawing
	material_result_t        result;
	material_variant_t       variants[MATERIAL_VARIANT_MAX]; // variant 1 is at 0
	material_t               chain;
};

struct _material_buffer_t {
	asset_header_t header;
	int32_t        size;
	skr_buffer_t   buffer;
};

void   material_buffer_destroy (material_buffer_t buffer);
void   material_destroy        (material_t material);
tex_t  material_get_default_tex(material_t material, const char *name);
size_t material_param_size     (material_param_ type);

// Index of a shader's declaration, or -1. Values index the global buffer's vars,
// constants index meta->buffers, textures and storage index meta->resources.
int32_t                shader_find_decl    (const shader_t shader, material_prop_ kind, id_hash_t name);
const uint8_t*         shader_value_default(const shader_t shader, const sksc_shader_var_t *var); // null for zeros
const material_prop_t* material_find_prop  (const material_t material, material_prop_ kind, id_hash_t name);
const uint8_t*         material_prop_data  (const material_prop_t *prop);
material_prop_t*       material_first_prop (const material_t material); // follow with material_next_prop, skips un-set ones
material_prop_t*       material_next_prop  (const material_prop_t *prop);
double                 spec_constant_value (const sksc_shader_spec_constant_t *sc, uint32_t bits);
uint32_t               spec_constant_bits  (const sksc_shader_spec_constant_t *sc, double   value);

// Finds the shared GPU material for a variant, 0 being the material itself.
// Null means it shouldn't draw. Main thread only.
skr_material_t* material_resolve (material_t material, int32_t variant);
// The last material_resolve result, without checking for changes.
skr_material_t* material_resolved(material_t material, int32_t variant);
// An unshared GPU material the caller destroys, safe on any thread.
bool32_t        material_create_private(material_t material, skr_material_t *out_gpu);

void    material_result_release   (material_result_t *result);
void    material_cache_drop_shader(shader_t shader);
void    material_cache_shutdown   ();
int32_t material_cache_count      (); // GPU materials in use

// Shaders pad cbuffers to 16 bytes, while C# sizes buffers by the unpadded struct.
inline int32_t material_buffer_gpu_size(int32_t size) { return (size + 15) & ~15; }

} // namespace sk