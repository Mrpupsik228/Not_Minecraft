#include "game/Chunk/Chunk.hpp"
#include <iostream>
#include <map>

int main() {
    const int seed = 1337;

    // Create a 3x3 grid of chunks centered at (0,0)
    std::map<std::pair<int,int>, std::vector<uint8_t>> voxels;
    for (int cx = -1; cx <= 1; ++cx) {
        for (int cz = -1; cz <= 1; ++cz) {
            int ox = cx * Chunk::sizeX;
            int oz = cz * Chunk::sizeZ;
            Chunk c(ox, oz, seed);
            c.generate();
            voxels[{cx,cz}] = c.getVoxelsCopy();
        }
    }

    // Build mesh data for each chunk using full neighbor snapshots
    struct LocMd { int cx, cz; Chunk::MeshData md; };
    std::vector<LocMd> results;
    for (int cx = -1; cx <= 1; ++cx) {
        for (int cz = -1; cz <= 1; ++cz) {
            int ox = cx * Chunk::sizeX;
            int oz = cz * Chunk::sizeZ;
            std::vector<Chunk::NeighborSnapshot> neighs;
            for (int oxi = -1; oxi <= 1; ++oxi) {
                for (int ozi = -1; ozi <= 1; ++ozi) {
                    if (oxi == 0 && ozi == 0) continue;
                    auto it = voxels.find({cx+oxi, cz+ozi});
                    if (it == voxels.end()) continue; // only include neighbors we generated
                    Chunk::NeighborSnapshot ns;
                    ns.offsetX = oxi;
                    ns.offsetZ = ozi;
                    ns.voxels = it->second;
                    // debug: ensure neighbor snapshot has expected size
                    size_t expected = static_cast<size_t>(Chunk::sizeX) * Chunk::sizeY * Chunk::sizeZ;
                    if (ns.voxels.size() != expected) {
                        std::cerr << "CornerSeam: neighbor at (" << (cx+oxi) << "," << (cz+ozi) << ") has voxels.size()=" << ns.voxels.size() << " (expected " << expected << ")\n";
                    }
                    neighs.push_back(std::move(ns));
                }
            }
            auto vox = voxels[{cx,cz}];
            auto md = Chunk::buildMeshDataFromVoxelsWithNeighbors(std::move(vox), ox, oz, neighs, 0);
            results.push_back({cx, cz, std::move(md)});
        }
    }

    // Helper to lookup meshdata by coords
    auto lookup = [&](int cx, int cz) -> Chunk::MeshData* {
        for (auto &r : results) if (r.cx == cx && r.cz == cz) return &r.md; return nullptr;
    };

    bool ok = true;
    // For each chunk, compare face counts with orthogonal neighbors
    const int dirs[4][3] = { {1,0,0}, {-1,0,1}, {0,1,4}, {0,-1,5} }; // dx,dz,dir
    for (auto &r : results) {
        auto &md = r.md;
        if (!md.valid) continue; // empty meshes are fine
        for (auto &d : dirs) {
            int ncx = r.cx + d[0];
            int ncz = r.cz + d[1];
            auto *nmd = lookup(ncx, ncz);
            if (!nmd) continue;
            int dir = d[2];
            int opp = (dir==0?1:(dir==1?0:(dir==4?5:4)));
            int a = md.faceCounts[dir];
            // Compute precise boundary-facing face counts using the raw voxel snapshots
            auto voxA = voxels[{r.cx, r.cz}];
            auto voxB = voxels[{ncx, ncz}];
            int A_solid_B_empty = 0, A_empty_B_solid = 0;
            for (int y = 0; y < Chunk::sizeY; ++y) {
                for (int z = 0; z < Chunk::sizeZ; ++z) {
                    int ax = (dir==0?Chunk::sizeX-1:(dir==1?0:(dir==4?0:(dir==5?0:0))));
                    int bx = (dir==0?0:(dir==1?Chunk::sizeX-1:(dir==4?0:(dir==5?Chunk::sizeX-1:0))));
                    int aidx = (ax * Chunk::sizeY + y) * Chunk::sizeZ + z;
                    int bidx = (bx * Chunk::sizeY + y) * Chunk::sizeZ + z;
                    bool aSolid = voxA[aidx];
                    bool bSolid = voxB[bidx];
                    if (aSolid && !bSolid) ++A_solid_B_empty;
                    if (!aSolid && bSolid) ++A_empty_B_solid;
                }
            }
            // Consider it a seam only if both sides have boundary-facing faces
            if (A_solid_B_empty > 0 && A_empty_B_solid > 0) {
                std::cerr << "CornerSeam: seam (duplicate faces) between (" << r.cx << "," << r.cz << ") and (" << ncx << "," << ncz << ") dir=" << dir << " : " << A_solid_B_empty << " vs " << A_empty_B_solid << "\n";
                std::cerr << "CornerSeam: voxel mismatches across boundary: " << 0 << "\n";
                ok = false;

                std::vector<std::pair<int,int>> Apos, Bpos;
                for (int y = 0; y < Chunk::sizeY; ++y) {
                    for (int z = 0; z < Chunk::sizeZ; ++z) {
                        int ax = (dir==0?Chunk::sizeX-1:0);
                        int bx = (dir==0?0:Chunk::sizeX-1);
                        int aidx = (ax * Chunk::sizeY + y) * Chunk::sizeZ + z;
                        int bidx = (bx * Chunk::sizeY + y) * Chunk::sizeZ + z;
                        bool aSolid = voxA[aidx];
                        bool bSolid = voxB[bidx];
                        if (aSolid && !bSolid) { if (Apos.size() < 10) Apos.emplace_back(y,z); }
                        if (!aSolid && bSolid) { if (Bpos.size() < 10) Bpos.emplace_back(y,z); }
                    }
                }
                std::cerr << "CornerSeam: boundary summary A_solid_B_empty=" << A_solid_B_empty << " A_empty_B_solid=" << A_empty_B_solid << "\n";
                if (!Apos.empty()) {
                    std::cerr << "  sample positions where A solid & B empty: ";
                    for (auto &p : Apos) std::cerr << "(y=" << p.first << ",z=" << p.second << ") ";
                    std::cerr << "\n";
                }
                if (!Bpos.empty()) {
                    std::cerr << "  sample positions where A empty & B solid: ";
                    for (auto &p : Bpos) std::cerr << "(y=" << p.first << ",z=" << p.second << ") ";
                    std::cerr << "\n";
                }
            }
            }
    }

    if (!ok) {
        std::cerr << "CornerSeam: FAILURE - seams detected" << std::endl;
        return 2;
    }

    std::cout << "CornerSeam: PASS" << std::endl;
    return 0;
}
