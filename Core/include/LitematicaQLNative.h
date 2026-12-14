#ifndef LITEMATICAQL_NATIVE_H
#define LITEMATICAQL_NATIVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct NQLSchematic NQLSchematic;
typedef struct NQLResourcePack NQLResourcePack;

// One resource-pack layer. `layers[0]` has the lowest priority. `name` is
// UTF-8 and names this layer in a failure message.
typedef struct {
    const uint8_t *data;
    size_t len;
    const char *name;
    size_t name_len;
} NQLPackLayer;

typedef enum {
    NQL_OK = 0,
    NQL_ERR_NULL = 1,
    NQL_ERR_FORMAT = 2,
    NQL_ERR_LIMIT = 3,
    NQL_ERR_NO_BLOCKS = 4,
    NQL_ERR_MESH = 5,
    NQL_ERR_PACK = 6,
    NQL_ERR_INTERNAL = 7,
    NQL_ERR_CANCELLED = 8,
    NQL_DONE = 9
} NQLStatus;
typedef struct NQLMeshStream NQLMeshStream;
typedef struct NQLMeshBatch NQLMeshBatch;

// Vertices are 24 bytes: UNORM16x4 position, float2 UV, SNORM8x4 normal,
// UNORM8x4 color. Indices are uint16 or uint32, local to each part. A texture
// index names an entry in the textures of the batch view below. `min` and
// `max` are the meshed-geometry bounds of this part, in block-center
// coordinates. They use the same coordinate space as the batch `origin` and
// `extent`. Together they form the box that the host tests against the
// frustum before it encodes the draws of this part.
typedef struct {
    size_t vertex_offset;
    size_t index_offset;
    uint32_t vertex_count;
    uint32_t index_count;
    uint32_t index_size;
    uint32_t alpha_mode;
    uint32_t texture_index;
    float min[3];
    float max[3];
} NQLMeshPart;

// One first-use RGBA8 sRGB texture. The batch owns it. Texture zero is the
// clamped atlas, delivered once at stream open. Block textures repeat and can
// generate mipmaps. Font pages clamp and use no mipmaps.
typedef struct {
    uint32_t index;
    uint32_t width;
    uint32_t height;
    bool repeats;
    const uint8_t *pixels;
    size_t length;
} NQLBatchTexture;

typedef struct {
    const uint8_t *geometry;
    size_t geometry_length;
    const NQLMeshPart *parts;
    size_t part_count;
    const NQLBatchTexture *textures;
    size_t texture_count;
    float origin[3];
    float extent[3];
} NQLBatchView;

typedef struct {
    int64_t block_count;
    int64_t block_entity_count;
    int32_t content_x;
    int32_t content_y;
    int32_t content_z;
    // Lower corner of the occupied-block box. Blocks span [min, min + size),
    // so max is not tight_max + 1 until the core meshes the geometry. Zero
    // when the schematic has no blocks.
    int32_t content_min_x;
    int32_t content_min_y;
    int32_t content_min_z;
} NQLSchematicInfo;

typedef struct {
    uint32_t batch_count;
    int64_t triangle_count;
} NQLMeshInfo;

typedef struct {
    uint32_t width;
    uint32_t height;
} NQLAtlasInfo;

typedef struct {
    uint32_t batch_index;
    uint32_t part_count;
    uint32_t vertex_count;
    uint32_t index_count;
    uint32_t triangle_count;
    uint32_t payload_length;
    float bounds_min[3];
    float bounds_max[3];
} NQLBatchInfo;

typedef struct {
    uint8_t *message;
    size_t message_len;
} NQLError;

NQLStatus nql_schematic_open(const uint8_t *data, size_t len, NQLSchematic **out, NQLError *err);
// Reads a schematic with no preview quotas. Use it only for a limit hit that
// the host already offered to render past. The caller owns the admission
// decision.
NQLStatus nql_schematic_open_override(const uint8_t *data, size_t len,
                                      NQLSchematic **out, NQLError *err);
void nql_schematic_free(NQLSchematic *schematic);
NQLStatus nql_schematic_cancel(const NQLSchematic *schematic);
NQLStatus nql_schematic_info(const NQLSchematic *schematic, NQLSchematicInfo *out);
NQLStatus nql_schematic_warnings(const NQLSchematic *schematic, uint8_t **out, size_t *out_len);
NQLStatus nql_resource_pack_open(const uint8_t *data, size_t len, NQLResourcePack **out, NQLError *err);
// Creates an immutable stack over the base and does not modify the base.
// Layers apply in array order, so the last layer has the highest priority.
NQLStatus nql_resource_pack_compose(const NQLResourcePack *base,
                                    const NQLPackLayer *layers, size_t layer_count,
                                    NQLResourcePack **out, NQLError *err);
void nql_resource_pack_free(NQLResourcePack *pack);
NQLStatus nql_mesh_stream_open(const NQLSchematic *schematic,
                               const NQLResourcePack *pack,
                               uint8_t **atlas_rgba_out, size_t *atlas_rgba_len,
                               NQLAtlasInfo *atlas_info_out, NQLMeshInfo *info_out,
                               NQLMeshStream **stream_out, NQLError *err);
// Lifts the block budget of the render stage and the ceiling of the shared
// texture atlas. Call it after NQL_ERR_LIMIT from nql_mesh_stream_open, when
// the user agrees to the cost that the refusal described.
NQLStatus nql_mesh_stream_open_override(const NQLSchematic *schematic,
                                        const NQLResourcePack *pack,
                                        uint8_t **atlas_rgba_out, size_t *atlas_rgba_len,
                                        NQLAtlasInfo *atlas_info_out, NQLMeshInfo *info_out,
                                        NQLMeshStream **stream_out, NQLError *err);
NQLStatus nql_mesh_stream_next(NQLMeshStream *stream, uint32_t expected_batch,
                               NQLMeshBatch **batch_out,
                               NQLBatchInfo *info_out, NQLError *err);
// The schematic and the resource pack must outlive the stream. A returned
// batch view is valid until nql_mesh_batch_free. The caller can release the
// view before it requests the next batch.
NQLBatchView nql_mesh_batch_view(const NQLMeshBatch *batch);
void nql_mesh_batch_free(NQLMeshBatch *batch);
void nql_mesh_stream_free(NQLMeshStream *stream);
void nql_buffer_free(uint8_t *buffer, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* LITEMATICAQL_NATIVE_H */
