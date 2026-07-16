#pragma once

#include "core/Types.h"
#include "platform/CompatibleImGuiPlugin.h"

#include <Eigen/Core>
#include <igl/opengl/glfw/Viewer.h>
#include <igl/opengl/glfw/imgui/ImGuiMenu.h>

#include <string>
#include <vector>

namespace topopt
{
class TopOptApplication
{
public:
    TopOptApplication();
    int run();

private:
    void configureCallbacks();
    void drawViewerMenu();
    void drawDesignerWindow();

    // Feature panels: each implementation lives in its own translation unit.
    void drawMeshPanel();
    void drawModelInformationPanel();
    void drawBoundaryPanel();
    void drawGridSection(float padding, float width);
    void drawSupportSection(float padding, float width);
    void drawLoadSection(float padding, float width);
    void drawUndesignedDomainPanel();
    void drawOptimizationPanel();

    void appendTask(const std::string &message);
    void reportError(const std::string &context, const std::string &message);
    void restoreOriginalMesh();

    // UI / viewer infrastructure.
    CompatibleImGuiPlugin imguiPlugin;
    igl::opengl::glfw::imgui::ImGuiMenu menu;
    igl::opengl::glfw::Viewer viewer;

    // Mesh model state.
    Eigen::MatrixXd V;
    Eigen::MatrixXi F;
    Eigen::MatrixXd C;
    MyMesh mesh;
    Eigen::MatrixXd NV;
    Eigen::MatrixXd face_normals;
    Eigen::Vector3d max = Eigen::Vector3d::Zero();
    Eigen::Vector3d min = Eigen::Vector3d::Zero();
    Eigen::Vector3d range = Eigen::Vector3d::Zero();
    std::string min_text;
    std::string max_text;
    std::string range_text;

    // Grid / voxel state.
    int nel[3] = {0, 0, 0};
    Eigen::VectorXi vox;
    Eigen::MatrixXi coarse_grid;
    Eigen::MatrixXd v1;
    Eigen::MatrixXd v2;
    bool gridOn = false;
    bool showGrid = true;
    bool showVoxel = false;

    // Support boundary conditions.
    std::vector<Eigen::Vector3i> support_coors;
    std::vector<int> support_indexes;
    std::vector<std::vector<Eigen::Vector3i>> coarse_support_coors;
    std::vector<int> support_fids;

    // Load boundary conditions.
    std::vector<Eigen::Vector3i> load_coors;
    std::vector<int> load_indexes;
    std::vector<int> load_fids;
    int load_direction = 0;

    // Undesigned-domain state.
    std::vector<Eigen::Vector3i> fixed_coors;
    std::vector<std::vector<Eigen::Vector3i>> fixed_coors_list;
    std::vector<int> fixed_indexes;
    std::vector<int> fixed_fids;
    std::vector<int> offset_fids;
    double offset = 0.0;
    Eigen::MatrixXd MergeV;
    Eigen::MatrixXi MergeF;
    Eigen::MatrixXd MergeC;

    // Optimization state.
    double targetvol = 0.2;
    double rmin = 1.5;
    int maxloop = 30;
    double cutoff = 0.5;
    Eigen::VectorXd density;
    Eigen::MatrixXd opt_v;
    Eigen::MatrixXi opt_f;

    // Diagnostics.
    std::string current_task;
    std::string ui_error;
};
}
