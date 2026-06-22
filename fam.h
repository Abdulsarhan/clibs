#ifndef FAM_H
#define FAM_H

#include <limits.h>

#if UCHAR_MAX == 0xFF
typedef unsigned char fam_u8;
typedef signed char fam_i8;
#else
#error "No 8-bit type available on this platform."
#endif
#if USHRT_MAX == 0xFFFF
typedef unsigned short fam_u16;
typedef signed short fam_i16;
#elif UINT_MAX == 0xFFFF
typedef unsigned int fam_u16;
typedef signed int fam_i16;
#else
#error "No 16-bit type available on this platform."
#endif
#if UINT_MAX == 0xFFFFFFFFUL
typedef unsigned int fam_u32;
typedef signed int fam_i32;
#elif ULONG_MAX == 0xFFFFFFFFUL
typedef unsigned long fam_u32;
typedef signed long fam_i32;
#else
#error "No 32-bit type available on this platform."
#endif

#if ULONG_MAX == 0xFFFFFFFFFFFFFFFFUL
typedef unsigned long fam_u64;
typedef signed long int64_t;
#elif defined(ULLONG_MAX) && ULLONG_MAX == 0xFFFFFFFFFFFFFFFFULL
typedef unsigned long long fam_u64;
typedef signed long long fam_i64;
#else
#error "No 64-bit type available on this platform."
#endif

#define FAM_UINT32_MAX UINT_MAX

typedef float fam_f32;
typedef double fam_f64;

typedef union {
    struct {
        fam_f32 x, y;
    };
    struct {
        fam_f32 u, v;
    };
    fam_f32 e[2];
} v2f;

typedef union {
    struct {
        fam_f32 x, y, z;
    };
    struct {
        fam_f32 r, g, b;
    };
    fam_f32 e[3];
} v3f;

typedef union {
    struct {
        fam_f32 x, y, z, w;
    };
    struct {
        fam_f32 r, g, b, a;
    };
    fam_f32 e[4];
} v4f;

typedef union {
    struct {
        fam_f32 _11, _12;
        fam_f32 _21, _22;
    };
    v2f v[2]; // columns (if using column-major math)
    fam_f32 m[2][2];
    fam_f32 c[4];
} m2f;

typedef union {
    struct {
        fam_f32 _11, _12, _13;
        fam_f32 _21, _22, _23;
        fam_f32 _31, _32, _33;
    };
    v3f v[3]; // columns
    fam_f32 m[3][3];
    fam_f32 c[9];
} m3f;

typedef union {
    struct {
        fam_f32 _11, _12, _13, _14;
        fam_f32 _21, _22, _23, _24;
        fam_f32 _31, _32, _33, _34;
        fam_f32 _41, _42, _43, _44;
    };
    v4f v[4];
    fam_f32 m[4][4];
    fam_f32 c[16];
} m4f;

typedef union {
    struct {
        fam_i32 x, y;
    };
    struct {
        fam_i32 u, v;
    };
    fam_i32 e[2];
} v2i;

typedef union {
    struct {
        fam_i32 x, y, z;
    };
    struct {
        fam_i32 r, g, b;
    };
    fam_i32 e[3];
} v3i;

typedef union {
    struct {
        fam_i32 x, y, z, w;
    };
    struct {
        fam_i32 r, g, b, a;
    };
    fam_i32 e[4];
} v4i;

typedef struct {
    fam_u64 state;
    fam_u64 inc;
    fam_f32 prev_norm;
} fam_rand_state;

#define FAM_PI 3.1415926535f
#define FAM_DEG_TO_RAD(x) ((x) * FAM_PI / 180)

#define FAM_POW(x) ((x) * (x))
#define FAM_PYTHAG(a, b) (sqrt(FAM_POW((a)) + FAM_POW((b))))

#if defined(_MSC_VER)
#define FAMAPI_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define FAMAPI_INLINE __attribute__((always_inline)) inline
#else
#define FAMAPI_INLINE inline
#endif

#if defined(FAM_BUILD_SHARED)
#define FAMAPI __declspec(dllexport) /* We are building the library as a Win32 shared library (.dll) */
#elif defined(PAL_USE_SHARED)
#define FAMAPI __declspec(dllimport) /* We are using the library as a Win32 shared library (.dll) */
#else
#if defined(FAM_BUILD_SHARED)
#define FAMAPI __attribute__((visibility("default"))) /* We are building as a Unix shared library (.so/.dylib) */
#endif
#endif

#ifndef FAMAPI
#define FAMAPI extern /* extern is default, but it doesn't hurt to be explicit. */
#endif

#ifdef __cplusplus
extern "C" {
#endif

FAMAPI_INLINE v2i fam_v2i(fam_i32 x, fam_i32 y);
FAMAPI_INLINE v3i fam_v3i(fam_i32 x, fam_i32 y, fam_i32 z);
FAMAPI_INLINE v4i fam_v4i(fam_i32 x, fam_i32 y, fam_i32 z, fam_i32 w);

FAMAPI_INLINE v2f fam_v2f(float x, float y);
FAMAPI_INLINE v3f fam_v3f(float x, float y, float z);
FAMAPI_INLINE v4f fam_v4f(float x, float y, float z, float w);

FAMAPI_INLINE v3f fam_v3_cross(v3f a, v3f b);

FAMAPI_INLINE fam_f32 fam_v2f_dot(v2f a, v2f b);
FAMAPI_INLINE fam_f32 fam_v3f_dot(v3f a, v3f b);
FAMAPI_INLINE fam_f32 fam_v4f_dot(v4f a, v4f b);

FAMAPI_INLINE v2f fam_v2f_scale(v2f a, fam_f32 s);
FAMAPI_INLINE v3f fam_v3f_scale(v3f a, fam_f32 s);
FAMAPI_INLINE v4f fam_v4f_scale(v4f a, fam_f32 s);

FAMAPI_INLINE fam_f32 fam_v2f_len(v2f a);
FAMAPI_INLINE fam_f32 fam_v3f_len(v3f a);
FAMAPI_INLINE fam_f32 fam_v4f_len(v4f a);

FAMAPI_INLINE v2f fam_v2f_normalize(v2f a);
FAMAPI_INLINE v3f fam_v3f_normalize(v3f a);
FAMAPI_INLINE v4f fam_v4f_normalize(v4f a);

FAMAPI_INLINE v2f fam_v2f_add(v2f a, v2f b);
FAMAPI_INLINE v3f fam_v3f_add(v3f a, v3f b);
FAMAPI_INLINE v4f fam_v4f_add(v4f a, v4f b);

FAMAPI_INLINE v2f fam_v2f_sub(v2f a, v2f b);
FAMAPI_INLINE v3f fam_v3f_sub(v3f a, v3f b);
FAMAPI_INLINE v4f fam_v4f_sub(v4f a, v4f b);

FAMAPI_INLINE m4f fam_m4f_identity();
FAMAPI_INLINE m4f fam_m4f_mul(m4f a, m4f b);
FAMAPI_INLINE m4f fam_m4f_translate(m4f mat, v3f vec);
FAMAPI_INLINE m4f fam_m4f_scale(m4f mat, v3f vec);
FAMAPI_INLINE m4f fam_m4f_rotate(m4f mat, float rotation, v3f axis);

FAMAPI m4f fam_m4f_inv(m4f m);
FAMAPI_INLINE v4f fam_m4f_mulv(m4f a, v4f b);
FAMAPI_INLINE m4f fam_m4f_lookat(v3f eye, v3f center, v3f up);
FAMAPI_INLINE m4f fam_ortho(fam_f32 left, fam_f32 right, fam_f32 bottom, fam_f32 top, fam_f32 nearZ, fam_f32 farZ);

FAMAPI_INLINE fam_f32 fam_lerp(fam_f32 a, fam_f32 b, fam_f32 t);

FAMAPI void fam_srand_r(fam_rand_state *rng, fam_u64 initstate, fam_u64 initseq);
FAMAPI fam_u32 fam_rand_r(fam_rand_state *rng);
FAMAPI void fam_srand(fam_u64 seed, fam_u64 seq);
FAMAPI fam_u32 fam_rand();
FAMAPI fam_f32 fam_randf();
FAMAPI fam_f32 fam_randf_r(fam_rand_state *rng);
FAMAPI fam_f32 fam_randf_norm_r(fam_rand_state *rng);
FAMAPI fam_f32 fam_randf_norm();

#ifdef __cplusplus
}
#endif

#endif /* FAM_H */

#ifdef FAM_IMPLEMENTATION
#include <math.h>

static fam_rand_state fam_rand_global_state = {
    /* PCG constants */
    0x853c49e6748fea9bULL,
    0xda3e39cb94b95bdbULL,
    NAN};

FAMAPI void fam_srand_r(fam_rand_state *rng, fam_u64 initstate, fam_u64 initseq) {
    rng->state = 0U;
    rng->inc = (initseq << 1u) | 1u;
    fam_rand_r(rng);
    rng->state += initstate;
    fam_rand_r(rng);
    rng->prev_norm = NAN;
}

FAMAPI fam_u32 fam_rand_r(fam_rand_state *rng) {
    fam_u64 oldstate = rng->state;
    rng->state = oldstate * 6364136223846793005ULL + rng->inc;
    fam_u32 xorshifted = ((oldstate >> 18u) ^ oldstate) >> 27u;
    fam_u32 rot = oldstate >> 59u;
    return (xorshifted >> rot) | (xorshifted << ((-rot) & 31));
}

FAMAPI void fam_srand(fam_u64 seed, fam_u64 seq) {
    fam_srand_r(&fam_rand_global_state, seed, seq);
}

FAMAPI fam_u32 fam_rand() {
    return fam_rand_r(&fam_rand_global_state);
}

FAMAPI fam_f32 fam_randf() {
    return (fam_f32)fam_rand() / (fam_f32)FAM_UINT32_MAX;
}

FAMAPI fam_f32 fam_randf_r(fam_rand_state *rng) {
    return (fam_f32)fam_rand_r(rng) / (fam_f32)FAM_UINT32_MAX;
}

FAMAPI fam_f32 fam_randf_norm_r(fam_rand_state *rng) {
    if (!isnan(rng->prev_norm)) {
        fam_f32 out = rng->prev_norm;
        rng->prev_norm = NAN;
        return out;
    }
    fam_f32 u1 = 0.0f;
    do {
        u1 = fam_randf_r(rng);
    } while (u1 == 0.0f);

    fam_f32 u2 = fam_randf_r(rng);
    fam_f32 mag = sqrtf(-2.0f * logf(u1));
    fam_f32 z0 = mag * cosf(2.0 * FAM_PI * u2);
    fam_f32 z1 = mag * sinf(2.0 * FAM_PI * u2);
    rng->prev_norm = z1;
    return z0;
}

FAMAPI fam_f32 fam_randf_norm() {
    return fam_randf_norm_r(&fam_rand_global_state);
}

FAMAPI_INLINE v2i fam_v2i(fam_i32 x, fam_i32 y) {
    return (v2i){.x = x, .y = y};
}

FAMAPI_INLINE v3i fam_v3i(fam_i32 x, fam_i32 y, fam_i32 z) {
    return (v3i){.x = x, .y = y, .z = z};
}

FAMAPI_INLINE v4i fam_v4i(fam_i32 x, fam_i32 y, fam_i32 z, fam_i32 w) {
    return (v4i){.x = x, .y = y, .z = z, .w = w};
}

FAMAPI_INLINE v2f fam_v2f(float x, float y) {
    return (v2f){.x = x, .y = y};
}

FAMAPI_INLINE v3f fam_v3f(float x, float y, float z) {
    return (v3f){.x = x, .y = y, .z = z};
}

FAMAPI_INLINE v4f fam_v4f(float x, float y, float z, float w) {

    return (v4f){.x = x, .y = y, .z = z, .w = w};
}

FAMAPI_INLINE v3f fam_v3f_cross(v3f a, v3f b) {
    v3f ret = {
        {(a.y * b.z) - (a.z * b.y),
         (a.z * b.x) - (a.x * b.z),
         (a.x * b.y) - (a.y * b.x)}};
    return ret;
}

FAMAPI_INLINE fam_f32 fam_v2f_len(v2f a) {
    return sqrtf(a.x * a.x + a.y * a.y);
}

FAMAPI_INLINE fam_f32 fam_v3f_len(v3f a) {
    return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
}

FAMAPI_INLINE fam_f32 fam_v4f_len(v4f a) {
    return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z + a.w * a.w);
}

FAMAPI_INLINE v2f fam_v2f_normalize(v2f a) {
    fam_f32 inv_len = 1.0f / sqrtf(a.x * a.x + a.y * a.y);
    return fam_v2f(a.x * inv_len, a.y * inv_len);
}

FAMAPI_INLINE v3f fam_v3f_normalize(v3f a) {
    fam_f32 inv_len = 1.0f / sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
    return fam_v3f(a.x * inv_len, a.y * inv_len, a.z * inv_len);
}

FAMAPI_INLINE v4f fam_v4f_normalize(v4f a) {
    fam_f32 inv_len = 1.0f / sqrtf(a.x * a.x + a.y * a.y + a.z * a.z + a.w * a.w);
    return fam_v4f(a.x * inv_len, a.y * inv_len, a.z * inv_len, a.w * inv_len);
}

FAMAPI_INLINE v2f fam_v2f_scale(v2f a, fam_f32 s) {
    return fam_v2f(a.x * s, a.y * s);
}

FAMAPI_INLINE v3f fam_v3f_scale(v3f a, fam_f32 s) {
    return fam_v3f(a.x * s, a.y * s, a.z * s);
}

FAMAPI_INLINE v4f fam_v4f_scale(v4f a, fam_f32 s) {
    return fam_v4f(a.x * s, a.y * s, a.z * s, a.w * s);
}
FAMAPI_INLINE fam_f32 fam_v2f_dot(v2f a, v2f b) {
    return a.x * b.x + a.y * b.y;
}

FAMAPI_INLINE fam_f32 fam_v3f_dot(v3f a, v3f b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

FAMAPI_INLINE fam_f32 fam_v4f_dot(v4f a, v4f b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

FAMAPI_INLINE v2f fam_v2f_add(v2f a, v2f b) {
    v2f ret = {{a.x + b.x, a.y + b.y}};
    return ret;
}

FAMAPI_INLINE v3f fam_v3f_add(v3f a, v3f b) {
    v3f ret = {{a.x + b.x, a.y + b.y, a.z + b.z}};
    return ret;
}

FAMAPI_INLINE v4f fam_v4f_add(v4f a, v4f b) {
    v4f ret = {{a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}};
    return ret;
}

FAMAPI_INLINE v2f fam_v2f_sub(v2f a, v2f b) {
    v2f ret = {{a.x - b.x, a.y - b.y}};
    return ret;
}

FAMAPI_INLINE v3f fam_v3f_sub(v3f a, v3f b) {
    v3f ret = {{a.x - b.x, a.y - b.y, a.z - b.z}};
    return ret;
}

FAMAPI_INLINE v4f fam_v4f_sub(v4f a, v4f b) {
    v4f ret = {{a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w}};
    return ret;
}

FAMAPI_INLINE m4f fam_m4f_translate(m4f mat, v3f vec) {
    m4f result = mat;
    result.m[3][0] = mat.m[0][0] * vec.x + mat.m[1][0] * vec.y + mat.m[2][0] * vec.z + mat.m[3][0];
    result.m[3][1] = mat.m[0][1] * vec.x + mat.m[1][1] * vec.y + mat.m[2][1] * vec.z + mat.m[3][1];
    result.m[3][2] = mat.m[0][2] * vec.x + mat.m[1][2] * vec.y + mat.m[2][2] * vec.z + mat.m[3][2];
    result.m[3][3] = mat.m[0][3] * vec.x + mat.m[1][3] * vec.y + mat.m[2][3] * vec.z + mat.m[3][3];
    return result;
}

FAMAPI_INLINE m4f fam_m4f_identity() {
    m4f result = {0};
    result._11 = 1.0f;
    result._22 = 1.0f;
    result._33 = 1.0f;
    result._44 = 1.0f;
    return result;
}

FAMAPI_INLINE m4f fam_m4f_mul(m4f a, m4f b) {
    m4f result = {0};
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            result.m[col][row] =
                a.m[0][row] * b.m[col][0] +
                a.m[1][row] * b.m[col][1] +
                a.m[2][row] * b.m[col][2] +
                a.m[3][row] * b.m[col][3];
        }
    }
    return result;
}
FAMAPI_INLINE m4f fam_m4f_scale(m4f mat, v3f vec) {
    m4f result = mat;
    // Scale column 0 by vec.x
    result.m[0][0] = mat.m[0][0] * vec.x;
    result.m[0][1] = mat.m[0][1] * vec.x;
    result.m[0][2] = mat.m[0][2] * vec.x;
    result.m[0][3] = mat.m[0][3] * vec.x;
    // Scale column 1 by vec.y
    result.m[1][0] = mat.m[1][0] * vec.y;
    result.m[1][1] = mat.m[1][1] * vec.y;
    result.m[1][2] = mat.m[1][2] * vec.y;
    result.m[1][3] = mat.m[1][3] * vec.y;
    // Scale column 2 by vec.z
    result.m[2][0] = mat.m[2][0] * vec.z;
    result.m[2][1] = mat.m[2][1] * vec.z;
    result.m[2][2] = mat.m[2][2] * vec.z;
    result.m[2][3] = mat.m[2][3] * vec.z;
    // Column 3 (translation) unchanged
    return result;
}

/* Rodrigues' rotation formula applied as a matrix, then multiplied into mat.
 * axis should be a unit vector. angle_rad is vec.x (see note above). */
FAMAPI_INLINE m4f fam_m4f_rotate(m4f mat, float rotation, v3f axis) {
    // vec.x = angle in radians
    fam_f32 angle = rotation;
    fam_f32 c = cosf(angle);
    fam_f32 s = sinf(angle);
    fam_f32 t = 1.0f - c;

    fam_f32 x = axis.x, y = axis.y, z = axis.z;

    // Build the 4x4 rotation matrix R (column-major, so _RC means row R col C)
    m4f R = {0};
    // Column 1
    R._11 = t * x * x + c;
    R._21 = t * x * y + s * z;
    R._31 = t * x * z - s * y;
    R._41 = 0.0f;
    // Column 2
    R._12 = t * x * y - s * z;
    R._22 = t * y * y + c;
    R._32 = t * y * z + s * x;
    R._42 = 0.0f;
    // Column 3
    R._13 = t * x * z + s * y;
    R._23 = t * y * z - s * x;
    R._33 = t * z * z + c;
    R._43 = 0.0f;
    // Column 4
    R._14 = 0.0f;
    R._24 = 0.0f;
    R._34 = 0.0f;
    R._44 = 1.0f;

    // Multiply: result = mat * R
    m4f result = {0};
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            result.m[col][row] =
                mat.m[0][row] * R.m[col][0] +
                mat.m[1][row] * R.m[col][1] +
                mat.m[2][row] * R.m[col][2] +
                mat.m[3][row] * R.m[col][3];
        }
    }
    return result;
}
FAMAPI_INLINE v4f fam_m4f_mulv(m4f a, v4f b) {
    return fam_v4f(
        a.m[0][0] * b.x + a.m[1][0] * b.y + a.m[2][0] * b.z + a.m[3][0] * b.w,
        a.m[0][1] * b.x + a.m[1][1] * b.y + a.m[2][1] * b.z + a.m[3][1] * b.w,
        a.m[0][2] * b.x + a.m[1][2] * b.y + a.m[2][2] * b.z + a.m[3][2] * b.w,
        a.m[0][3] * b.x + a.m[1][3] * b.y + a.m[2][3] * b.z + a.m[3][3] * b.w);
}

FAMAPI m4f fam_m4f_inv(m4f m) {
    float a = m.m[0][0], b = m.m[0][1], c = m.m[0][2], d = m.m[0][3];
    float e = m.m[1][0], f = m.m[1][1], g = m.m[1][2], h = m.m[1][3];
    float i = m.m[2][0], j = m.m[2][1], k = m.m[2][2], l = m.m[2][3];
    float n = m.m[3][0], o = m.m[3][1], p = m.m[3][2], q = m.m[3][3];

    float kq_lp = k * q - l * p, jq_lo = j * q - l * o, jp_ko = j * p - k * o;
    float iq_ln = i * q - l * n, ip_kn = i * p - k * n, io_jn = i * o - j * n;
    float gq_hp = g * q - h * p, fq_ho = f * q - h * o, fp_go = f * p - g * o;
    float eq_hn = e * q - h * n, ep_gn = e * p - g * n, eo_fn = e * o - f * n;
    float gl_hk = g * l - h * k, fl_hj = f * l - h * j, fk_gj = f * k - g * j;
    float el_hi = e * l - h * i, ek_gi = e * k - g * i, ej_fi = e * j - f * i;

    float A = (f * kq_lp - g * jq_lo + h * jp_ko);
    float B = -(e * kq_lp - g * iq_ln + h * ip_kn);
    float C = (e * jq_lo - f * iq_ln + h * io_jn);
    float D = -(e * jp_ko - f * ip_kn + g * io_jn);

    float det = a * A + b * B + c * C + d * D;
    if (det == 0.0f) {
        return fam_m4f_identity();
    }
    float s = 1.0f / det;

    m4f r;
    r.m[0][0] = A * s;
    r.m[0][1] = -(b * kq_lp - c * jq_lo + d * jp_ko) * s;
    r.m[0][2] = (b * gq_hp - c * fq_ho + d * fp_go) * s;
    r.m[0][3] = -(b * gl_hk - c * fl_hj + d * fk_gj) * s;

    r.m[1][0] = B * s;
    r.m[1][1] = (a * kq_lp - c * iq_ln + d * ip_kn) * s;
    r.m[1][2] = -(a * gq_hp - c * eq_hn + d * ep_gn) * s;
    r.m[1][3] = (a * gl_hk - c * el_hi + d * ek_gi) * s;

    r.m[2][0] = C * s;
    r.m[2][1] = -(a * jq_lo - b * iq_ln + d * io_jn) * s;
    r.m[2][2] = (a * fq_ho - b * eq_hn + d * eo_fn) * s;
    r.m[2][3] = -(a * fl_hj - b * el_hi + d * ej_fi) * s;

    r.m[3][0] = D * s;
    r.m[3][1] = (a * jp_ko - b * ip_kn + c * io_jn) * s;
    r.m[3][2] = -(a * fp_go - b * ep_gn + c * eo_fn) * s;
    r.m[3][3] = (a * fk_gj - b * ek_gi + c * ej_fi) * s;

    return r;
}

FAMAPI_INLINE m4f fam_m4f_lookat(v3f eye, v3f center, v3f up) {
    v3f f = fam_v3f_normalize(fam_v3f_sub(center, eye));
    v3f r = fam_v3f_normalize(fam_v3f_cross(f, up));
    v3f u = fam_v3f_cross(r, f);

    m4f result = {0};

    // Rotation block: r, u, -f as rows => transposed into columns
    result.m[0][0] = r.x;
    result.m[1][0] = r.y;
    result.m[2][0] = r.z;
    result.m[0][1] = u.x;
    result.m[1][1] = u.y;
    result.m[2][1] = u.z;
    result.m[0][2] = -f.x;
    result.m[1][2] = -f.y;
    result.m[2][2] = -f.z;

    // Translation in column 3
    result.m[3][0] = -fam_v3f_dot(r, eye);
    result.m[3][1] = -fam_v3f_dot(u, eye);
    result.m[3][2] = fam_v3f_dot(f, eye);
    result.m[3][3] = 1.0f;

    return result;
}

void *fam_memset(void *buf, int value, size_t count) {
    unsigned char *p = (unsigned char *)buf;
    unsigned char v = (unsigned char)value;
    size_t i = 0;

    for (; i < count; i++) {
        p[i] = v;
    }

    return buf;
}

m4f fam_ortho(fam_f32 left, fam_f32 right, fam_f32 bottom, fam_f32 top, fam_f32 nearZ, fam_f32 farZ) {
    fam_f32 rl = 1.0f / (right - left);
    fam_f32 tb = 1.0f / (top - bottom);
    fam_f32 fn = -1.0f / (farZ - nearZ);

    m4f mat = {0};

    mat.m[0][0] = 2.0f * rl;
    mat.m[1][1] = 2.0f * tb;
    mat.m[2][2] = 2.0f * fn;

    mat.m[3][0] = -(right + left) * rl;
    mat.m[3][1] = -(top + bottom) * tb;
    mat.m[3][2] = (farZ + nearZ) * fn;

    mat.m[3][3] = 1.0f;

    return mat;
}
fam_f32 fam_lerp(fam_f32 a, fam_f32 b, fam_f32 t) {
    return a * (1 - t) + b * t;
}
#endif /* FAM_IMPLEMENTATION */
