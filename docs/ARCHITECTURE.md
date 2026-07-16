# TopOpt modular architecture

## Module ownership

| Area | Files | Suggested owner |
|---|---|---|
| Application lifecycle and callback orchestration | `src/app/TopOptApplication.*` | Integration / platform |
| Shared data types | `src/core/Types.h` | Architecture owner |
| ImGui/libigl input compatibility | `src/platform/CompatibleImGuiPlugin.*` | UI platform |
| Geometry and grid math | `src/geometry/GeometryUtils.*` | Geometry / algorithms |
| Viewer-only rendering helpers | `src/viewer/ViewerUtils.*` | Visualization |
| Mesh loading and model information | `src/ui/MeshPanel.cpp` | Import/export |
| Grid and voxel controls | `src/ui/GridPanel.cpp` | Discretization |
| Support conditions | `src/ui/SupportPanel.cpp` | Boundary conditions A |
| Load conditions | `src/ui/LoadPanel.cpp` | Boundary conditions B |
| Undesigned domain | `src/ui/UndesignedDomainPanel.cpp` | Domain constraints |
| Optimization and surface generation | `src/ui/OptimizationPanel.cpp` | Solver / optimization |

## Dependency direction

`main -> app -> feature panels -> geometry/viewer/platform`

Feature panels share state through `TopOptApplication`. This is intentionally an
intermediate refactor: it preserves the existing behavior while allowing teams to
work in separate translation units. The next safe step is to move each grouped
state section from `TopOptApplication.h` into dedicated model/service classes once
unit tests exist for support/load/domain conversion.

## Team rules

1. A feature branch should normally change only its panel plus a narrowly scoped utility.
2. Do not add solver logic to `TopOptApplication.cpp`; it is only an orchestrator.
3. Put reusable numerical code in `geometry/`, not in ImGui callbacks.
4. Keep `platform/CompatibleImGuiPlugin` isolated because it is version-sensitive.
5. Add tests before changing coordinate/index formulas; they are shared by optimization DLL input.
