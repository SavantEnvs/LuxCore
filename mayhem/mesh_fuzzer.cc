// libFuzzer harness: LuxCore mesh file loader (luxrays::ExtTriangleMesh::Load).
// The loader only takes a file name and dispatches on the extension, so each input is written
// to a fresh scratch file "<tmp>/luxmesh-XXXXXX<ext>" (removed afterwards) and loaded through the
// public entry point. Built twice by mayhem/build.sh:
//   MESH_EXT=".ply" (ply_fuzzer): LoadPly, the binary fast path (ReadPlyBinary) and the rply
//                                 callbacks (VertexCB/NormalCB/UVCB/ColorCB/AlphaCB/FaceCB...).
//   MESH_EXT=".bpy" (bpy_fuzzer): LoadSerialized, the Boost.Serialization mesh format.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>
#include <unistd.h>

#include "luxrays/core/exttrianglemesh.h"
#include "luxrays/core/shape.h"

#ifndef MESH_EXT
#define MESH_EXT ".ply"
#endif

using namespace luxrays;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	const char *tmp = getenv("TMPDIR");
	std::string path = std::string((tmp && *tmp) ? tmp : "/tmp") + "/luxmesh-XXXXXX" MESH_EXT;
	int fd = mkstemps(&path[0], (int)(sizeof(MESH_EXT) - 1));
	if (fd < 0)
		return 0;
	size_t off = 0;
	while (off < size) {
		ssize_t w = write(fd, data + off, size - off);
		if (w <= 0)
			break;
		off += (size_t)w;
	}
	close(fd);

	try {
		ShapeUPtr shape = ExtTriangleMesh::Load(path);
		// Walk what the loader produced, the way a renderer would consume it.
		volatile double acc = 0.0;
		for (const auto &ref : shape->GetSubmeshes()) {
			const ExtTriangleMesh &m = ref.get();
			const size_t nv = m.GetTotalVertexCount();
			const auto verts = m.GetVertices();
			for (const Triangle &t : m.GetTriangles()) {
				for (int i = 0; i < 3; ++i)
					if (t.v[i] < nv)
						acc += verts[t.v[i]].x;
			}
			if (m.HasUVs(0) && nv)
				acc += m.GetUV(0, 0).u;
			if (m.HasColors(0) && nv)
				acc += m.GetColor(0, 0).c[0];
			if (m.HasAlphas(0) && nv)
				acc += m.GetAlpha(0, 0);
		}
		(void)acc;
	} catch (const std::exception &) {
	}
	unlink(path.c_str());
	return 0;
}
