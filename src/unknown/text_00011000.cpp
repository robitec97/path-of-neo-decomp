// Functions at the start of .text whose original source file is not yet known.
#include <pon/pon.h>

// Hypothesis: a 3-component vector (12 bytes). The element type is not
// established yet; the original copies it as three dwords.
struct Vec3_00011000 {
    u32 v[3];
    Vec3_00011000& Assign(const Vec3_00011000& other);
};
PON_SIZE(Vec3_00011000, 12);

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00011000) Vec3_00011000& Vec3_00011000::Assign(const Vec3_00011000& other) {
    v[0] = other.v[0];
    v[1] = other.v[1];
    v[2] = other.v[2];
    return *this;
}
