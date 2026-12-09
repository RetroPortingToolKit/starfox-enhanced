#pragma once

#include "starfox/assets/shape.hpp"
#include <cstddef>
#include <cstdint>
#include <span>

namespace starfox::render {
struct RenderPose;
struct FaceMaterial;
struct SourcePolygonRow;

inline constexpr std::uint32_t kNoSourceVertex=~std::uint32_t{0};
struct SourceCameraPoint {
    double x{}, y{}, z{};
    // Original endpoints can use their source batch's projection result.
    // A generated near-plane intersection deliberately has no source index.
    std::uint32_t source_index{kNoSourceVertex};
};
struct SourceScreenPoint { double x{}, y{}, z{}; bool visible{}; };
struct SourceTexturePoint { double u{}, v{}; };
struct SourceRasterVertex {
    SourceScreenPoint point;
    SourceTexturePoint texture;
};

enum class SourcePrimitivePhase {
    camera_input,
    near_rejected,
    projected,
    screen_input,
    screen_rejected,
    screen_clipped,
};

// Optional borrowed semantic inputs, never a host-time or pixel-work counter.
// A consumer that prices another implementation must derive that program's
// operations from these inputs; the renderer's own decisions are not a cycle
// oracle. No callback may retain spans/references beyond the current call.
struct SourceRenderObserver {
    void* context{};
    void (*begin_shape)(void*, const assets::Shape&, const RenderPose&,
        std::span<const assets::PointBlock>){};
    // An authoritative semantic producer may supply original camera-space
    // words before projection. Returning false preserves the existing path;
    // observe_vertex explicitly identifies which producer supplied the value.
    bool (*transform_vertex)(void*, std::size_t, const assets::Vec3i&,
        bool word_coordinates, std::uint8_t shift, SourceCameraPoint&){};
    // Supplies geometry only. The host renderer may request projection again
    // while assembling faces; those calls are not original program work.
    bool (*project_point)(void*, const SourceCameraPoint&, SourceScreenPoint&){};
    void (*observe_vertex)(void*, std::size_t, const SourceCameraPoint&,
        const SourceScreenPoint&, bool supplied_transform){};
    // Original integer facing can be supplied independently of presentation
    // geometry. The same decision drives BSP ordering and face selection.
    bool (*visibility)(void*, const assets::Visibility&, bool& visible){};
    void (*bsp_node)(void*, const assets::BspNode&, bool plane_visible){};
    void (*face_selected)(void*, const assets::Face&, bool visible){};
    // A semantic owner can replay its original live-RAM face-list order.
    // The pointers remain borrowed from the supplied Shape for this draw.
    bool (*face_order)(void*, const assets::Shape&,
        std::span<const assets::Face* const>&){};
    bool (*material)(void*, const assets::Face&, FaceMaterial&){};
    // Supplies original per-occurrence endpoints after sequential source
    // copy/alias effects, before the existing near-plane/clip/raster path.
    bool (*face_camera)(void*, const assets::Face&,
        std::span<SourceCameraPoint>){};
    void (*camera_primitive)(void*, SourcePrimitivePhase, const assets::Face&,
        const FaceMaterial&, std::span<const SourceCameraPoint>,
        std::span<const SourceScreenPoint>){};
    void (*raster_primitive)(void*, SourcePrimitivePhase, const assets::Face&,
        const FaceMaterial&, std::span<const SourceRasterVertex>){};
    void (*solid_row)(void*, const SourcePolygonRow&){};
};
} // namespace starfox::render
