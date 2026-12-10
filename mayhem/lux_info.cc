// mayhem/test.sh helper (luxrays known-answer checks), run against upstream's own scene files:
//   lux_info MESH...          load each mesh (.ply/.bpy) with luxrays::ExtTriangleMesh::Load and print
//                             submesh count, vertex/triangle totals, attribute flags and a checksum
//   lux_info -s IN OUT        load IN and save its (single) submesh as OUT (.ply/.bpy round trip)
//   lux_info -p FILE          parse FILE with luxrays::Properties::SetFromString, print ToString()
#include <cstdio>
#include <cstring>
#include <exception>
#include <fstream>
#include <sstream>
#include "luxrays/utils/properties.h"
#include "luxrays/core/exttrianglemesh.h"
#include "luxrays/core/shape.h"

using namespace luxrays;

int main(int argc, char **argv) {
	int rc = 0;
	if (argc == 4 && !strcmp(argv[1], "-s")) {
		try {
			ShapeUPtr shape = ExtTriangleMesh::Load(argv[2]);
			if (shape->GetSubmeshCount() != 1) return 2;
			shape->GetSubmeshes()[0].get().Save(argv[3]);
			return 0;
		} catch (const std::exception &e) { printf("error %s\n", e.what()); return 1; }
	}
	if (argc == 3 && !strcmp(argv[1], "-p")) {
		try {
			std::ifstream in(argv[2]);
			std::stringstream ss; ss << in.rdbuf();
			Properties props;
			props.SetFromString(ss.str());
			printf("%s", props.ToString().c_str());
			return 0;
		} catch (const std::exception &e) { printf("error %s\n", e.what()); return 1; }
	}
	for (int a = 1; a < argc; ++a) {
		try {
			ShapeUPtr shape = ExtTriangleMesh::Load(argv[a]);
			size_t nv = 0, nt = 0;
			double sum = 0.0;
			int normals = 0, uvs = 0, colors = 0, alphas = 0;
			for (const auto &ref : shape->GetSubmeshes()) {
				const ExtTriangleMesh &m = ref.get();
				nv += m.GetTotalVertexCount();
				nt += m.GetTotalTriangleCount();
				for (const Point &p : m.GetVertices())
					sum += (double)p.x + 2.0 * p.y + 3.0 * p.z;
				for (const Triangle &t : m.GetTriangles())
					sum += (double)(t.v[0] + t.v[1] + t.v[2]) * 1e-3;
				normals |= m.HasNormals();
				uvs |= m.HasUVs(0);
				colors |= m.HasColors(0);
				alphas |= m.HasAlphas(0);
			}
			printf("%s submeshes=%u vertices=%zu triangles=%zu n=%d uv=%d col=%d a=%d sum=%.2f\n",
				argv[a], shape->GetSubmeshCount(), nv, nt, normals, uvs, colors, alphas, sum);
		} catch (const std::exception &e) {
			printf("%s error\n", argv[a]);
			rc = 1;
		}
	}
	return rc;
}
