/*!
  * \headerfile write_csv.h ""
  * \brief Write Eigen matrix into a .csv file.
  * \author Hao Peng
  * \date 2019-10-23 
 */ 
#pragma once
 //include igl files

#include <igl/marching_cubes.h>
#include <igl/read_triangle_mesh.h>
#include <igl/opengl/glfw/Viewer.h>
#include <igl/signed_distance.h>
#include <igl/per_vertex_normals.h>
#include <igl/per_face_normals.h>
#include <igl/per_corner_normals.h>
#include <igl/writeOBJ.h>
#include <igl/writeSTL.h>

//include Eigen
#include <Eigen/Core>

//include c++ standard files
#include <iostream>
#include <fstream>
#include <random>
#include <cstdio>
#include <vector>
#include <cmath>

//incldue other
// #include <io.h>
// #include <direct.h>
namespace elib {
	/*!
	  *  \fn template<typename Derived>
		bool writeCSV(const std::string &filename, const Eigen::MatrixBase<Derived>&matrix, const bool append=false);
	  *  \brief  Write Eigen matrix into a .csv file.
	  *  \param[in] filename   path to .csv file
	  *  \param[in] matrix   #m by n Eigen matrix
	  *  \param[in] append   appending or overwrite, default overwrite
	  *  \return bool
	 */
	template<typename Derived>
	bool writeCSV(const std::string &filename, const Eigen::MatrixBase<Derived>&matrix, const bool append=false);

	template<typename Derived>
	bool writeCSV(const std::string & filename, const Eigen::MatrixBase<Derived>& matrix, const bool append)
	{
		std::ofstream out;
		if (append)
			out.open(filename, std::ios::app);
		else
			out.open(filename);

		if (!out.is_open()) {
			fprintf(stderr, "writeCSV( could not open %s!\n)", filename.c_str());
			return false;
		}

		out << matrix.format(Eigen::IOFormat(Eigen::FullPrecision, Eigen::DontAlignCols, ",", "\n", "", "", "", "\n"));
		out.close();
		return true;
	}
}
