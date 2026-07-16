#ifdef __DLL_TOPOPT__
#define __DLL_TOPOPT__ _declspec(dllexport)
#else
#define __DLL_TOPOPT__ _declspec(dllimport)
#endif

#include <stdbool.h>

#include "stencil_optimization.h"

#include "coarse_solver.h"
#include "grid_utilities.h"
#include "multigrid_solver.h"
#include "stencil_methods.h"
#include "write_vtk.h"

#ifdef _OPENMP
#include <omp.h>
#endif


__DLL_TOPOPT__ void start();

__DLL_TOPOPT__ DTYPE* mgcgto(int nelx, int nely, int nelz, double volfrac, double rmin, int design_iters,
	struct SelectedNodes forcenodes, struct SelectedNodes* fixednodes,
	struct SelectedElements ini_design, struct SelectedElements undesign_nodes);
