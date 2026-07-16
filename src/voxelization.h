#pragma once
#include <Eigen/core>
#include <igl/signed_distance.h>

void meshVoxelize(const Eigen::MatrixXd& V, const Eigen::MatrixXi& F, const Eigen::VectorXi& ranges, Eigen::MatrixXd& grid, Eigen::VectorXi& label)
{

	const auto minV = V.colwise().minCoeff();
	const auto maxV = V.colwise().maxCoeff();
	//Compute grid and corresponding value
	grid.resize(ranges(0) * ranges(1) * ranges(2), 3);

	const auto lerp = [&](const double index, const int axis)-> double {
		return minV(axis) + index / static_cast<double>(ranges(axis)) * (maxV(axis) - minV(axis));
	};
#pragma omp parallel for
	for (int z = 0; z < ranges(2); z++) {
		const double z_point = lerp(static_cast<double>(z) + 0.5, 2);

		for (int y = 0; y < ranges(1); y++) {
			const double y_point = lerp(static_cast<double>(y) + 0.5, 1);

			for (int x = 0; x < ranges(0); x++) {
				const double x_point = lerp(static_cast<double>(x) + 0.5, 0);

				grid.row(x + ranges(0) * (y + ranges(1) * z)) << x_point, y_point, z_point;
			}
		}
	}

	igl::SignedDistanceType type = igl::SIGNED_DISTANCE_TYPE_WINDING_NUMBER;
	Eigen::MatrixXd C, N;
	Eigen::VectorXd S;
	Eigen::VectorXi I;
	
	igl::signed_distance(grid, V, F, type, S, I, C, N);
	label.setZero(S.rows());

	for (int j = 0; j < S.rows(); j++) label(j) = S(j) >= 0 ? 0 : 1;

//	grid.resize((ranges(0) + 1) * (ranges(1) + 1) * (ranges(2) + 1), 3);
//#pragma omp parallel for
//	for (int z = 0; z < ranges(2)+1; z++) {
//		const double z_point = lerp(static_cast<double>(z) + 0.5, 2);
//
//		for (int y = 0; y < ranges(1)+1; y++) {
//			const double y_point = lerp(static_cast<double>(y) + 0.5, 1);
//
//			for (int x = 0; x < ranges(0) + 1; x++) {
//				const double x_point = lerp(static_cast<double>(x) + 0.5, 0);
//
//				grid.row(x + (ranges(0) + 1) * (y + (ranges(1) + 1) * z)) << x_point, y_point, z_point;
//			}
//		}
//	}
}

void meshVoxelize(const Eigen::MatrixXd& V, const Eigen::MatrixXi& F, const Eigen::Vector3i& ranges, Eigen::VectorXi& label)
{

	const auto minV = V.colwise().minCoeff();
	const auto maxV = V.colwise().maxCoeff();
	//Compute grid and corresponding value

	Eigen::MatrixXd grid;
	grid.resize(ranges(0) * ranges(1) * ranges(2), 3);

	const auto lerp = [&](const double index, const int axis)-> double {
		return minV(axis) + index / static_cast<double>(ranges(axis)) * (maxV(axis) - minV(axis));
	};
#pragma omp parallel for
	for (int z = 0; z < ranges(2); z++) {
		const double z_point = lerp(static_cast<double>(z) + 0.5, 2);

		for (int y = 0; y < ranges(1); y++) {
			const double y_point = lerp(static_cast<double>(y) + 0.5, 1);

			for (int x = 0; x < ranges(0); x++) {
				const double x_point = lerp(static_cast<double>(x) + 0.5, 0);

				grid.row(x + ranges(0) * (y + ranges(1) * z)) << x_point, y_point, z_point;
			}
		}
	}

	igl::SignedDistanceType type = igl::SIGNED_DISTANCE_TYPE_WINDING_NUMBER;
	Eigen::MatrixXd C, N;
	Eigen::VectorXd S;
	Eigen::VectorXi I;

	igl::signed_distance(grid, V, F, type, S, I, C, N);
	label.setZero(S.rows());

	for (int j = 0; j < S.rows(); j++) label(j) = S(j) >= 0 ? 0 : 1;
}