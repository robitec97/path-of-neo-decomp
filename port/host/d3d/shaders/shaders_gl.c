// shaders_gl.c - compiling, linking and caching the generated GLSL (OpenGL 4.1 core).
// Not thread-safe: call from the thread that owns the GL context.
#include "os/gl.h"   // OpenGL 4.1 core on macOS, Linux and Windows

#include "shaders_internal.h"

// Logs GLSL with line numbers (for compile errors).
static void log_source(const char* name, const char* src) {
    int line = 1;
    const char* p = src;
    while (*p) {
        const char* e = strchr(p, '\n');
        int len = e ? (int)(e - p) : (int)strlen(p);
        pon_log("shaders", "%s %4d: %.*s", name, line++, len, p);
        if (!e) break;
        p = e + 1;
    }
}

static GLuint compile(GLenum type, const char* src, const char* name) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, NULL);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(sh, sizeof log, NULL, log);
        pon_log("shaders", "%s: %s shader does not compile:\n%s", name, type == GL_VERTEX_SHADER ? "vertex" : "fragment",
                log);
        log_source(name, src);
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

static GLuint link_shaders(GLuint vs, GLuint fs, const char* name) {
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDetachShader(prog, vs);
    glDetachShader(prog, fs);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetProgramInfoLog(prog, sizeof log, NULL, log);
        pon_log("shaders", "%s: program does not link:\n%s", name, log);
        glDeleteProgram(prog);
        return 0;
    }
    GLuint idx = glGetUniformBlockIndex(prog, "PonVertex");
    if (idx != GL_INVALID_INDEX) glUniformBlockBinding(prog, idx, PON_UBO_VERTEX);
    idx = glGetUniformBlockIndex(prog, "PonPixel");
    if (idx != GL_INVALID_INDEX) glUniformBlockBinding(prog, idx, PON_UBO_PIXEL);
    for (int i = 0; i < 4; i++) {
        char sampler[16];
        snprintf(sampler, sizeof sampler, "pon_tex%d", i);
        GLint loc = glGetUniformLocation(prog, sampler);
        if (loc >= 0) glProgramUniform1i(prog, loc, i);
    }
    return prog;
}

unsigned pon_shader_link(const char* vs_glsl, const char* fs_glsl, const char* name) {
    if (!name) name = "program";
    GLuint vs = compile(GL_VERTEX_SHADER, vs_glsl, name);
    if (!vs) return 0;
    GLuint fs = compile(GL_FRAGMENT_SHADER, fs_glsl, name);
    if (!fs) {
        glDeleteShader(vs);
        return 0;
    }
    GLuint prog = link_shaders(vs, fs, name);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// ---- the cache -------------------------------------------------------------------------
// Open addressing; key 0 = empty slot. Shader objects are kept per stage key so
// a vertex program combined with several pixel programs compiles once.
typedef struct Slot {
    uint64_t k1, k2;
    GLuint obj;      // shader or program; 0 = failed
} Slot;
typedef struct Map {
    Slot* slots;
    uint32_t cap, used;
} Map;

static Map g_vs, g_fs, g_prog;

static Slot* map_find(Map* m, uint64_t k1, uint64_t k2, int insert) {
    if (insert && (m->used + 1) * 4 >= m->cap * 3) {
        Map old = *m;
        m->cap = old.cap ? old.cap * 2 : 256;
        m->slots = (Slot*)calloc(m->cap, sizeof(Slot));
        m->used = 0;
        for (uint32_t i = 0; i < old.cap; i++)
            if (old.slots[i].k1) *map_find(m, old.slots[i].k1, old.slots[i].k2, 1) = old.slots[i];
        free(old.slots);
    }
    if (!m->cap) return NULL;
    uint64_t h = (k1 ^ (k2 * 0x9E3779B97F4A7C15ull)) * 0xFF51AFD7ED558CCDull;
    for (uint32_t i = (uint32_t)(h >> 32) & (m->cap - 1);; i = (i + 1) & (m->cap - 1)) {
        Slot* s = &m->slots[i];
        if (s->k1 == k1 && s->k2 == k2) return s;
        if (!s->k1) {
            if (!insert) return NULL;
            s->k1 = k1;
            s->k2 = k2;
            s->obj = 0;
            m->used++;
            return s;
        }
    }
}

static void map_clear(Map* m, int programs) {
    for (uint32_t i = 0; i < m->cap; i++) {
        if (!m->slots[i].k1 || !m->slots[i].obj) continue;
        if (programs)
            glDeleteProgram(m->slots[i].obj);
        else
            glDeleteShader(m->slots[i].obj);
    }
    free(m->slots);
    memset(m, 0, sizeof *m);
}

void pon_shader_cache_clear(void) {
    map_clear(&g_prog, 1);
    map_clear(&g_vs, 0);
    map_clear(&g_fs, 0);
}

void pon_shader_cache_counts(unsigned* vs, unsigned* fs, unsigned* programs) {
    *vs = g_vs.used;
    *fs = g_fs.used;
    *programs = g_prog.used;
}

unsigned pon_shader_program(uint64_t vkey, const uint32_t* program, uint32_t ninstr, const PonVshInfo* vinfo,
                            uint64_t pkey, const PonPshDef* def, const PonPshState* pstate) {
    if (!vkey) vkey = pon_vsh_key(program, ninstr, vinfo);
    if (!pkey) pkey = pon_psh_key(def, pstate);
    Slot* ps = map_find(&g_prog, vkey, pkey, 0);
    if (ps) return ps->obj;

    char name[64];
    snprintf(name, sizeof name, "vs %016llX ps %016llX", (unsigned long long)vkey, (unsigned long long)pkey);
    Slot* vs = map_find(&g_vs, vkey, 1, 0);
    if (!vs) {
        GLuint obj = 0;
        char* glsl = pon_vsh_to_glsl(program, ninstr, vinfo, name);
        if (glsl) obj = compile(GL_VERTEX_SHADER, glsl, name);
        free(glsl);
        vs = map_find(&g_vs, vkey, 1, 1);
        vs->obj = obj;
    }
    Slot* fs = map_find(&g_fs, pkey, 1, 0);
    if (!fs) {
        GLuint obj = 0;
        char* glsl = pon_psh_to_glsl(def, pstate, name);
        if (glsl) obj = compile(GL_FRAGMENT_SHADER, glsl, name);
        free(glsl);
        fs = map_find(&g_fs, pkey, 1, 1);
        fs->obj = obj;
    }
    GLuint prog = 0;
    if (vs->obj && fs->obj) prog = link_shaders(vs->obj, fs->obj, name);
    if (!prog) pon_log("shaders", "%s: no program (see above)", name);
    map_find(&g_prog, vkey, pkey, 1)->obj = prog;
    return prog;
}
