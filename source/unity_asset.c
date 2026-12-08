#define UNITY_SERIALIZED_VERSION 9
#define UNITY_HEADER_SIZE 20
#define UNITY_NAME_MAX 64

typedef enum {
    UNITY_CLASS_TEXTURE_2D = 28,
    UNITY_CLASS_MESH = 43,
    UNITY_CLASS_AUDIO_CLIP = 83,
    UNITY_CLASS_FONT = 128,
} UnityClassId;

typedef enum {
    UNITY_AUDIO_MPEG = 13,
    UNITY_AUDIO_WAV = 20,
} UnityAudioType;

typedef struct {
    unsigned int offset;
    unsigned int size;
    int class_id;
    int path_id;
} UnityObject;

typedef struct {
    const unsigned char *data;
    unsigned int size;
    unsigned int pos;
    bool failed;
} UnityReader;

static UnityReader UnityReaderOver(const unsigned char *data, unsigned int size) {
    return (UnityReader){.data = data, .size = size};
}

static bool UnityReaderHas(UnityReader *r, unsigned int bytes) {
    if (r->failed || bytes > r->size - r->pos) r->failed = true;
    return !r->failed;
}

static unsigned int UnityReadBigU32(UnityReader *r) {
    if (!UnityReaderHas(r, 4)) return 0;
    const unsigned char *p = r->data + r->pos;
    r->pos += 4;
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

static int UnityReadI32(UnityReader *r) {
    if (!UnityReaderHas(r, 4)) return 0;
    unsigned int v = ReadU32(r->data + r->pos);
    r->pos += 4;
    return (int)v;
}

static int UnityReadI16(UnityReader *r) {
    if (!UnityReaderHas(r, 2)) return 0;
    unsigned int v = ReadU16(r->data + r->pos);
    r->pos += 2;
    return (short)v;
}

static void UnitySkip(UnityReader *r, unsigned int bytes) {
    if (UnityReaderHas(r, bytes)) r->pos += bytes;
}

static void UnityAlign(UnityReader *r) {
    UnitySkip(r, (4 - r->pos % 4) % 4);
}

static void UnitySkipCString(UnityReader *r) {
    while (UnityReaderHas(r, 1) && r->data[r->pos++] != '\0') {}
}

static const unsigned char *UnityReadBytes(UnityReader *r, int *size) {
    *size = UnityReadI32(r);
    if (*size < 0 || !UnityReaderHas(r, (unsigned int)*size)) return NULL;
    const unsigned char *bytes = r->data + r->pos;
    r->pos += (unsigned int)*size;
    UnityAlign(r);
    return bytes;
}

static void UnityReadName(UnityReader *r, char name[UNITY_NAME_MAX]) {
    int size = 0;
    const unsigned char *bytes = UnityReadBytes(r, &size);
    int n = bytes ? (size < UNITY_NAME_MAX - 1 ? size : UNITY_NAME_MAX - 1) : 0;
    if (n > 0) memcpy(name, bytes, n);
    name[n] = '\0';
}

static unsigned int UnityMetadataEnd(const unsigned char header[UNITY_HEADER_SIZE]) {
    UnityReader r = UnityReaderOver(header, UNITY_HEADER_SIZE);
    return UNITY_HEADER_SIZE + UnityReadBigU32(&r);
}

static int UnityReadObjectTable(const unsigned char *file, unsigned int size, UnityObject **objects) {
    *objects = NULL;
    UnityReader r = UnityReaderOver(file, size);
    UnitySkip(&r, 4);
    UnityReadBigU32(&r);
    unsigned int version = UnityReadBigU32(&r);
    unsigned int data_offset = UnityReadBigU32(&r);
    UnitySkip(&r, 4);
    if (r.failed || version != UNITY_SERIALIZED_VERSION) return -1;
    UnitySkipCString(&r);
    UnityReadI32(&r);
    int type_count = UnityReadI32(&r);
    int big_ids = UnityReadI32(&r);
    int count = UnityReadI32(&r);
    if (r.failed || type_count != 0 || big_ids != 0 || count < 0) return -1;
    *objects = MemAlloc(sizeof(**objects) * (count > 0 ? count : 1));
    for (int i = 0; i < count; i++) {
        int path_id = UnityReadI32(&r);
        unsigned int start = (unsigned int)UnityReadI32(&r);
        unsigned int length = (unsigned int)UnityReadI32(&r);
        UnityReadI32(&r);
        int class_id = UnityReadI16(&r);
        UnityReadI16(&r);
        (*objects)[i] = (UnityObject){.offset = data_offset + start, .size = length, .class_id = class_id, .path_id = path_id};
    }
    if (r.failed) {
        MemFree(*objects);
        *objects = NULL;
        return -1;
    }
    return count;
}

static bool UnityIsNamedClass(int class_id) {
    return class_id == UNITY_CLASS_TEXTURE_2D || class_id == UNITY_CLASS_AUDIO_CLIP || class_id == UNITY_CLASS_FONT;
}

static void UnityObjectName(const unsigned char *object, unsigned int size, char name[UNITY_NAME_MAX]) {
    UnityReader r = UnityReaderOver(object, size);
    UnityReadName(&r, name);
}

static Image UnityDecodeTexture(const unsigned char *object, unsigned int size) {
    char name[UNITY_NAME_MAX];
    UnityReader r = UnityReaderOver(object, size);
    UnityReadName(&r, name);
    int width = UnityReadI32(&r);
    int height = UnityReadI32(&r);
    UnityReadI32(&r);
    UnityTextureFormat format = (UnityTextureFormat)UnityReadI32(&r);
    UnitySkip(&r, 4 + 4 + 4 + 16 + 4 + 4);
    int data_size = 0;
    const unsigned char *data = UnityReadBytes(&r, &data_size);
    if (!data || width <= 0 || height <= 0) return (Image){0};
    int level_size = UnityTextureDataSize(format, width, height);
    if (level_size <= 0 || level_size > data_size) {
        TraceLog(LOG_WARNING, "Unity: texture %s has unsupported format %d", name, format);
        return (Image){0};
    }
    Image image = UnityDecodeTextureData(format, width, height, data);
    if (!image.data) TraceLog(LOG_WARNING, "Unity: could not decode texture %s (format %d)", name, format);
    return image;
}

static const unsigned char *
UnityAudioClipData(const unsigned char *object, unsigned int size, int *data_size, const char **file_type) {
    char name[UNITY_NAME_MAX];
    UnityReader r = UnityReaderOver(object, size);
    UnityReadName(&r, name);
    UnityReadI32(&r);
    UnityAudioType type = (UnityAudioType)UnityReadI32(&r);
    UnitySkip(&r, 4 + 4);
    const unsigned char *data = UnityReadBytes(&r, data_size);
    *file_type = type == UNITY_AUDIO_MPEG ? ".mp3" : type == UNITY_AUDIO_WAV ? ".wav" : NULL;
    if (!*file_type) TraceLog(LOG_WARNING, "Unity: audio clip %s has unsupported type %d", name, type);
    return *file_type ? data : NULL;
}

static const unsigned char *UnityFontData(const unsigned char *object, unsigned int size, int *data_size) {
    char name[UNITY_NAME_MAX];
    UnityReader r = UnityReaderOver(object, size);
    UnityReadName(&r, name);
    UnitySkip(&r, 6 * 4 + 8);
    int glyph_rects = UnityReadI32(&r);
    if (glyph_rects != 0) {
        TraceLog(LOG_WARNING, "Unity: font %s has baked glyphs, only dynamic fonts are supported", name);
        return NULL;
    }
    UnitySkip(&r, 8);
    int kerning_pairs = UnityReadI32(&r);
    UnitySkip(&r, (unsigned int)(kerning_pairs > 0 ? kerning_pairs : 0) * 8 + 4);
    return UnityReadBytes(&r, data_size);
}

#define UNITY_SUBMESH_BOUNDS_BYTES 24
#define UNITY_BLEND_SHAPE_VERTEX_BYTES 40
#define UNITY_BLEND_SHAPE_BYTES 12
#define UNITY_BLEND_CHANNEL_TAIL_BYTES 12
#define UNITY_MATRIX_BYTES 64
#define UNITY_BONE_WEIGHT_BYTES 32
#define UNITY_MESH_FLAG_BYTES 5
#define UNITY_INDEX_BYTES 2
#define UNITY_STREAM_MAX 4
#define UNITY_PACKED_BITS_MAX 32
#define UNITY_COLOR_COMPONENTS 4
#define UNITY_COLOR_MAX 255.0f
#define UNITY_HALF_MANTISSA_BITS 10
#define UNITY_HALF_EXPONENT_MASK 31
#define UNITY_HALF_SUBNORMAL_EXPONENT (-24)
#define UNITY_HALF_EXPONENT_BIAS 25

typedef enum {
    UNITY_CHANNEL_VERTEX,
    UNITY_CHANNEL_NORMAL,
    UNITY_CHANNEL_COLOR,
    UNITY_CHANNEL_UV0,
    UNITY_CHANNEL_UV1,
    UNITY_CHANNEL_TANGENT,
    UNITY_CHANNEL_COUNT,
} UnityChannel;

typedef enum {
    UNITY_VERTEX_FLOAT,
    UNITY_VERTEX_HALF,
    UNITY_VERTEX_COLOR,
    UNITY_VERTEX_BYTE,
} UnityVertexFormat;

typedef enum {
    UNITY_TOPOLOGY_TRIANGLES,
    UNITY_TOPOLOGY_STRIP,
} UnityTopology;

typedef struct {
    unsigned int first_index, index_count;
    UnityTopology topology;
} UnitySubMesh;

typedef struct {
    int vertex_count;
    float *positions, *normals, *uv0, *uv1;
    unsigned char *colors;
    int index_count;
    unsigned short *indices;
    int submesh_count;
    UnitySubMesh *submeshes;
} UnityMesh;

typedef struct {
    unsigned char stream, offset, format, dimension;
} UnityChannelInfo;

typedef struct {
    unsigned int channel_mask, offset, stride;
} UnityStreamInfo;

typedef struct {
    int vertex_count;
    int channel_count, stream_count;
    UnityChannelInfo channels[UNITY_CHANNEL_COUNT];
    UnityStreamInfo streams[UNITY_STREAM_MAX];
    const unsigned char *data;
    int data_size;
} UnityVertexData;

typedef struct {
    unsigned int count;
    float range, start;
    const unsigned char *data;
    int data_size;
    int bits;
} UnityPackedVector;

typedef struct {
    UnityPackedVector vertices, uv, normals, normal_signs, triangles, colors;
} UnityCompressedMesh;

static unsigned char UnityReadU8(UnityReader *r) {
    if (!UnityReaderHas(r, 1)) return 0;
    return r->data[r->pos++];
}

static float UnityReadF32(UnityReader *r) {
    unsigned int bits = (unsigned int)UnityReadI32(r);
    float value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static void UnitySkipArray(UnityReader *r, unsigned int element_bytes) {
    int count = UnityReadI32(r);
    if (count < 0 || (element_bytes > 0 && (unsigned int)count > (r->size - r->pos) / element_bytes)) {
        r->failed = true;
        return;
    }
    UnitySkip(r, (unsigned int)count * element_bytes);
}

static void UnitySkipBlendShapes(UnityReader *r) {
    UnitySkipArray(r, UNITY_BLEND_SHAPE_VERTEX_BYTES);
    UnitySkipArray(r, UNITY_BLEND_SHAPE_BYTES);
    int channels = UnityReadI32(r);
    if (channels < 0) r->failed = true;
    for (int i = 0; i < channels && !r->failed; i++) {
        int name_size = 0;
        UnityReadBytes(r, &name_size);
        UnitySkip(r, UNITY_BLEND_CHANNEL_TAIL_BYTES);
    }
    UnitySkipArray(r, sizeof(float));
}

static UnityVertexData UnityReadVertexData(UnityReader *r) {
    UnityVertexData v = {0};
    UnityReadI32(r);
    v.vertex_count = UnityReadI32(r);
    v.channel_count = UnityReadI32(r);
    if (v.channel_count < 0 || v.channel_count > UNITY_CHANNEL_COUNT) r->failed = true;
    for (int i = 0; i < v.channel_count && !r->failed; i++)
        v.channels[i] = (UnityChannelInfo){UnityReadU8(r), UnityReadU8(r), UnityReadU8(r), UnityReadU8(r)};
    v.stream_count = UnityReadI32(r);
    if (v.stream_count < 0 || v.stream_count > UNITY_STREAM_MAX) r->failed = true;
    for (int i = 0; i < v.stream_count && !r->failed; i++) {
        v.streams[i].channel_mask = (unsigned int)UnityReadI32(r);
        v.streams[i].offset = (unsigned int)UnityReadI32(r);
        v.streams[i].stride = UnityReadU8(r);
        UnitySkip(r, 3);
    }
    v.data = UnityReadBytes(r, &v.data_size);
    if (v.vertex_count < 0) r->failed = true;
    return v;
}

static UnityPackedVector UnityReadPackedVector(UnityReader *r, bool floats) {
    UnityPackedVector v = {0};
    v.count = (unsigned int)UnityReadI32(r);
    if (floats) {
        v.range = UnityReadF32(r);
        v.start = UnityReadF32(r);
    }
    v.data = UnityReadBytes(r, &v.data_size);
    v.bits = UnityReadU8(r);
    UnityAlign(r);
    return v;
}

static bool UnityPackedFits(const UnityPackedVector *v) {
    return v->bits <= UNITY_PACKED_BITS_MAX && (unsigned long long)v->count * (unsigned long long)v->bits <=
                                                   (unsigned long long)v->data_size * 8u;
}

static unsigned int UnityPackedValue(const UnityPackedVector *v, unsigned int index) {
    unsigned long long bit = (unsigned long long)index * (unsigned long long)v->bits;
    unsigned int value = 0;
    for (int got = 0; got < v->bits;) {
        unsigned int shift = (unsigned int)(bit & 7u);
        int take = v->bits - got < 8 - (int)shift ? v->bits - got : 8 - (int)shift;
        unsigned int piece = ((unsigned int)v->data[bit >> 3] >> shift) & ((1u << take) - 1u);
        value |= piece << got;
        got += take;
        bit += (unsigned long long)take;
    }
    return value;
}

static float UnityPackedFloat(const UnityPackedVector *v, unsigned int index) {
    if (v->bits == 0) return v->start;
    double steps = (double)((1ull << v->bits) - 1ull);
    return v->start + (float)((double)UnityPackedValue(v, index) * (double)v->range / steps);
}

static float UnityHalfToFloat(unsigned int half) {
    unsigned int exponent = (half >> UNITY_HALF_MANTISSA_BITS) & UNITY_HALF_EXPONENT_MASK;
    unsigned int mantissa = half & ((1u << UNITY_HALF_MANTISSA_BITS) - 1u);
    float value = exponent == 0 ? ldexpf((float)mantissa, UNITY_HALF_SUBNORMAL_EXPONENT)
                  : exponent == UNITY_HALF_EXPONENT_MASK
                      ? (mantissa ? NAN : INFINITY)
                      : ldexpf((float)(mantissa | (1u << UNITY_HALF_MANTISSA_BITS)), (int)exponent - UNITY_HALF_EXPONENT_BIAS);
    return half >> 15 ? -value : value;
}

static int UnityVertexFormatBytes(int format) {
    if (format == UNITY_VERTEX_FLOAT) return 4;
    if (format == UNITY_VERTEX_HALF) return 2;
    if (format == UNITY_VERTEX_COLOR || format == UNITY_VERTEX_BYTE) return 1;
    return 0;
}

static bool UnityVertexChannel(
    const UnityVertexData *v, UnityChannel channel, UnityChannelInfo *info, const UnityStreamInfo **stream
) {
    if ((int)channel >= v->channel_count) return false;
    *info = v->channels[channel];
    if (info->dimension == 0 || info->stream >= v->stream_count) return false;
    *stream = &v->streams[info->stream];
    if (!((*stream)->channel_mask >> channel & 1u)) return false;
    if (channel == UNITY_CHANNEL_COLOR && info->format == UNITY_VERTEX_COLOR) info->dimension = UNITY_COLOR_COMPONENTS;
    return UnityVertexFormatBytes(info->format) > 0;
}

static float UnityVertexComponent(const UnityVertexData *v, const UnityChannelInfo *info, unsigned int at) {
    const unsigned char *p = v->data + at;
    if (info->format == UNITY_VERTEX_FLOAT) {
        float value;
        memcpy(&value, p, sizeof(value));
        return value;
    }
    if (info->format == UNITY_VERTEX_HALF) return UnityHalfToFloat(ReadU16(p));
    return (float)p[0] / UNITY_COLOR_MAX;
}

static float *UnityReadChannel(const UnityVertexData *v, UnityChannel channel, int wanted, bool *failed) {
    UnityChannelInfo info;
    const UnityStreamInfo *stream = NULL;
    if (!UnityVertexChannel(v, channel, &info, &stream)) return NULL;
    int bytes = UnityVertexFormatBytes(info.format);
    float *out = MemAlloc(sizeof(float) * (size_t)(v->vertex_count > 0 ? v->vertex_count : 1) * (size_t)wanted);
    for (int i = 0; i < v->vertex_count; i++) {
        for (int d = 0; d < wanted && d < info.dimension; d++) {
            unsigned long long at = (unsigned long long)stream->offset + info.offset +
                                    (unsigned long long)stream->stride * (unsigned long long)i +
                                    (unsigned long long)(bytes * d);
            if (at + (unsigned long long)bytes > (unsigned long long)v->data_size) {
                *failed = true;
                MemFree(out);
                return NULL;
            }
            out[i * wanted + d] = UnityVertexComponent(v, &info, (unsigned int)at);
        }
    }
    return out;
}

static unsigned char *UnityColorsFromFloats(float *colors, int vertex_count) {
    if (!colors) return NULL;
    unsigned char *bytes = MemAlloc((size_t)(vertex_count > 0 ? vertex_count : 1) * UNITY_COLOR_COMPONENTS);
    for (int i = 0; i < vertex_count * UNITY_COLOR_COMPONENTS; i++)
        bytes[i] = (unsigned char)(fminf(fmaxf(colors[i], 0.0f), 1.0f) * UNITY_COLOR_MAX + 0.5f);
    MemFree(colors);
    return bytes;
}

static bool UnityMeshFromVertexData(UnityMesh *mesh, const UnityVertexData *v) {
    bool failed = false;
    mesh->vertex_count = v->vertex_count;
    mesh->positions = UnityReadChannel(v, UNITY_CHANNEL_VERTEX, 3, &failed);
    mesh->normals = UnityReadChannel(v, UNITY_CHANNEL_NORMAL, 3, &failed);
    mesh->uv0 = UnityReadChannel(v, UNITY_CHANNEL_UV0, 2, &failed);
    mesh->uv1 = UnityReadChannel(v, UNITY_CHANNEL_UV1, 2, &failed);
    mesh->colors =
        UnityColorsFromFloats(UnityReadChannel(v, UNITY_CHANNEL_COLOR, UNITY_COLOR_COMPONENTS, &failed), v->vertex_count);
    return !failed && mesh->positions;
}

static float *UnityUnpackFloats(const UnityPackedVector *v, unsigned int first, unsigned int count) {
    float *out = MemAlloc(sizeof(float) * (count > 0 ? count : 1));
    for (unsigned int i = 0; i < count; i++) out[i] = UnityPackedFloat(v, first + i);
    return out;
}

static float *UnityUnpackNormals(const UnityPackedVector *xy, const UnityPackedVector *signs, int vertex_count) {
    float *out = MemAlloc(sizeof(float) * 3 * (size_t)(vertex_count > 0 ? vertex_count : 1));
    for (int i = 0; i < vertex_count; i++) {
        float x = UnityPackedFloat(xy, (unsigned int)i * 2), y = UnityPackedFloat(xy, (unsigned int)i * 2 + 1);
        float zz = 1.0f - x * x - y * y, z = 0.0f;
        if (zz >= 0.0f) {
            z = sqrtf(zz);
        } else {
            float length = sqrtf(x * x + y * y);
            x /= length;
            y /= length;
        }
        if (UnityPackedValue(signs, (unsigned int)i) == 0) z = -z;
        out[i * 3] = x;
        out[i * 3 + 1] = y;
        out[i * 3 + 2] = z;
    }
    return out;
}

static unsigned char *UnityUnpackColors(const UnityPackedVector *colors, int vertex_count) {
    if (colors->count < (unsigned int)vertex_count || !UnityPackedFits(colors)) return NULL;
    unsigned char *out = MemAlloc((size_t)(vertex_count > 0 ? vertex_count : 1) * UNITY_COLOR_COMPONENTS);
    for (int i = 0; i < vertex_count; i++) {
        unsigned int rgba = UnityPackedValue(colors, (unsigned int)i);
        for (int c = 0; c < UNITY_COLOR_COMPONENTS; c++) out[i * UNITY_COLOR_COMPONENTS + c] = (unsigned char)(rgba >> (8 * c));
    }
    return out;
}

static bool UnityMeshFromCompressed(UnityMesh *mesh, const UnityCompressedMesh *c) {
    const UnityPackedVector *packed[] = {&c->vertices, &c->uv, &c->normals, &c->normal_signs, &c->triangles};
    for (size_t i = 0; i < sizeof(packed) / sizeof(packed[0]); i++)
        if (!UnityPackedFits(packed[i])) return false;
    int vertices = (int)(c->vertices.count / 3);
    mesh->vertex_count = vertices;
    mesh->positions = UnityUnpackFloats(&c->vertices, 0, (unsigned int)vertices * 3);
    if (c->uv.count >= (unsigned int)vertices * 2) mesh->uv0 = UnityUnpackFloats(&c->uv, 0, (unsigned int)vertices * 2);
    if (c->uv.count >= (unsigned int)vertices * 4)
        mesh->uv1 = UnityUnpackFloats(&c->uv, (unsigned int)vertices * 2, (unsigned int)vertices * 2);
    if (c->normals.count >= (unsigned int)vertices * 2 && c->normal_signs.count >= (unsigned int)vertices)
        mesh->normals = UnityUnpackNormals(&c->normals, &c->normal_signs, vertices);
    if (c->colors.count > 0) mesh->colors = UnityUnpackColors(&c->colors, vertices);
    return true;
}

static void UnityMeshFree(UnityMesh *mesh) {
    MemFree(mesh->positions);
    MemFree(mesh->normals);
    MemFree(mesh->uv0);
    MemFree(mesh->uv1);
    MemFree(mesh->colors);
    MemFree(mesh->indices);
    MemFree(mesh->submeshes);
    *mesh = (UnityMesh){0};
}

static bool UnityMeshIndices(UnityMesh *mesh, const unsigned char *index_buffer, int index_bytes, const UnityPackedVector *triangles) {
    if (index_bytes > 0) {
        mesh->index_count = index_bytes / UNITY_INDEX_BYTES;
        mesh->indices = MemAlloc(sizeof(unsigned short) * (size_t)mesh->index_count);
        for (int i = 0; i < mesh->index_count; i++) mesh->indices[i] = (unsigned short)ReadU16(index_buffer + i * UNITY_INDEX_BYTES);
    } else {
        mesh->index_count = (int)triangles->count;
        mesh->indices = MemAlloc(sizeof(unsigned short) * (size_t)(mesh->index_count > 0 ? mesh->index_count : 1));
        for (int i = 0; i < mesh->index_count; i++) mesh->indices[i] = (unsigned short)UnityPackedValue(triangles, (unsigned int)i);
    }
    for (int i = 0; i < mesh->index_count; i++)
        if (mesh->indices[i] >= mesh->vertex_count) return false;
    for (int i = 0; i < mesh->submesh_count; i++) {
        const UnitySubMesh *sub = &mesh->submeshes[i];
        if (sub->first_index > (unsigned int)mesh->index_count || sub->index_count > (unsigned int)mesh->index_count - sub->first_index)
            return false;
    }
    return true;
}

static bool UnityDecodeMesh(const unsigned char *object, unsigned int size, UnityMesh *mesh) {
    *mesh = (UnityMesh){0};
    char name[UNITY_NAME_MAX];
    UnityReader r = UnityReaderOver(object, size);
    UnityReadName(&r, name);
    mesh->submesh_count = UnityReadI32(&r);
    if (mesh->submesh_count < 0 || mesh->submesh_count > (int)(size / (5 * 4 + UNITY_SUBMESH_BOUNDS_BYTES))) r.failed = true;
    if (!r.failed) mesh->submeshes = MemAlloc(sizeof(UnitySubMesh) * (size_t)(mesh->submesh_count > 0 ? mesh->submesh_count : 1));
    for (int i = 0; i < mesh->submesh_count && !r.failed; i++) {
        unsigned int first_byte = (unsigned int)UnityReadI32(&r);
        unsigned int index_count = (unsigned int)UnityReadI32(&r);
        int topology = UnityReadI32(&r);
        UnitySkip(&r, 2 * 4 + UNITY_SUBMESH_BOUNDS_BYTES);
        mesh->submeshes[i] = (UnitySubMesh){first_byte / UNITY_INDEX_BYTES, index_count, (UnityTopology)topology};
    }
    UnitySkipBlendShapes(&r);
    UnitySkipArray(&r, UNITY_MATRIX_BYTES);
    UnitySkipArray(&r, sizeof(unsigned int));
    UnitySkip(&r, sizeof(unsigned int));
    UnitySkip(&r, UNITY_MESH_FLAG_BYTES);
    UnityAlign(&r);
    int index_bytes = 0;
    const unsigned char *index_buffer = UnityReadBytes(&r, &index_bytes);
    UnitySkipArray(&r, UNITY_BONE_WEIGHT_BYTES);
    UnityVertexData vertex_data = UnityReadVertexData(&r);
    UnityCompressedMesh compressed = {0};
    compressed.vertices = UnityReadPackedVector(&r, true);
    compressed.uv = UnityReadPackedVector(&r, true);
    UnityReadPackedVector(&r, true);
    compressed.normals = UnityReadPackedVector(&r, true);
    UnityReadPackedVector(&r, true);
    UnityReadPackedVector(&r, false);
    compressed.normal_signs = UnityReadPackedVector(&r, false);
    UnityReadPackedVector(&r, false);
    UnityReadPackedVector(&r, false);
    compressed.triangles = UnityReadPackedVector(&r, false);
    compressed.colors = UnityReadPackedVector(&r, false);
    bool decoded = !r.failed && (vertex_data.vertex_count > 0 ? UnityMeshFromVertexData(mesh, &vertex_data)
                                                                : UnityMeshFromCompressed(mesh, &compressed));
    decoded = decoded && mesh->vertex_count > 0 && UnityMeshIndices(mesh, index_buffer, index_bytes, &compressed.triangles);
    if (!decoded) {
        TraceLog(LOG_WARNING, "Unity: could not decode mesh %s", name);
        UnityMeshFree(mesh);
    }
    return decoded;
}
