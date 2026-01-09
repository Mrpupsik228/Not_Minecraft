#include "game/Chunk/Chunk.hpp"
#include <iostream>

int main() {
    const int seed = 1337;
    const int ox = 0, oz = 0;

    // create central chunk and full neighbors
    Chunk center(ox, oz, seed);
    center.generate();
    auto voxCenter = center.getVoxelsCopy();

    // helper to create a neighbor snapshot
    auto makeSnapshot = [&](int offx, int offz) -> Chunk::NeighborSnapshot {
        int nx = ox + offx * Chunk::sizeX;
        int nz = oz + offz * Chunk::sizeZ;
        Chunk c(nx, nz, seed);
        c.generate();
        Chunk::NeighborSnapshot ns;
        ns.offsetX = offx;
        ns.offsetZ = offz;
        ns.voxels = c.getVoxelsCopy();
        return ns;
    };

    std::vector<Chunk::NeighborSnapshot> full;
    for (int oxi = -1; oxi <= 1; ++oxi) {
        for (int ozi = -1; ozi <= 1; ++ozi) {
            if (oxi == 0 && ozi == 0) continue;
            full.push_back(makeSnapshot(oxi, ozi));
        }
    }

    // partial: omit the four diagonal neighbors to simulate missing snapshots
    std::vector<Chunk::NeighborSnapshot> partial;
    for (auto &ns : full) {
        if (std::abs(ns.offsetX) == 1 && std::abs(ns.offsetZ) == 1) continue; // drop diagonals
        partial.push_back(ns);
    }

    auto md_full = Chunk::buildMeshDataFromVoxelsWithNeighbors(voxCenter, ox, oz, full, 0);
    auto md_partial_generated = Chunk::buildMeshDataFromVoxelsWithNeighbors(voxCenter, ox, oz, partial, seed);

    bool faces_equal = true;
    for (int i = 0; i < 6; ++i) {
        if (md_full.faceCounts[i] != md_partial_generated.faceCounts[i]) {
            faces_equal = false;
            break;
        }
    }
    bool verts_equal = md_full.vertices.size() == md_partial_generated.vertices.size();

    std::cout << "Seam smoke test: faces_equal=" << faces_equal << " verts_equal=" << verts_equal << std::endl;

    if (!faces_equal || !verts_equal) {
        std::cerr << "SeamSmoke: FAILURE: Meshes differ between full snapshots and partial+generated neighbors" << std::endl;
        return 2;
    }

    std::cout << "SeamSmoke: PASS" << std::endl;
    return 0;
}
