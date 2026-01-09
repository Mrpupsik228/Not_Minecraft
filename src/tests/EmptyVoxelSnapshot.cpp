#include <iostream>
#include <game/Chunk/Chunk.hpp>

int main() {
    std::vector<uint8_t> vox; // intentionally empty
    std::vector<Chunk::NeighborSnapshot> neigh;
    auto md = Chunk::buildMeshDataFromVoxelsWithNeighbors(std::move(vox), 0, 0, neigh, 1337);
    if (md.valid) {
        std::cerr << "EmptyVoxelSnapshot: FAILURE - expected invalid MeshData when voxels empty" << std::endl;
        return 1;
    }
    std::cout << "EmptyVoxelSnapshot: PASS" << std::endl;
    return 0;
}
