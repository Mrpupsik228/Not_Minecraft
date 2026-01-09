#include "ChunkManager.hpp"
#include "Chunk.hpp"
#include <engine/graphics/mesh.hpp>

#include <utility>
#include <cmath>
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>
#include <algorithm>
#include <deque>
#include <limits>
#include <unordered_set>
#include <glm/geometric.hpp>

namespace {
    struct PendingJobNode {
        int64_t key;
        int cx, cz;
        std::future<Chunk::MeshData> fut;
        uint64_t generation{0};
        float priority{0.0f};
    };

    // Store heap-allocated job nodes and keep pointers stable when the
    // container mutates. This prevents moving/destroying std::future
    // objects during deque element relocation which previously led to
    // races and crashes in the futures/shared-state internals.
    std::deque<std::unique_ptr<PendingJobNode>> pendingJobs;

    // Track pending job keys for fast O(1) duplicate checking
    std::unordered_set<int64_t> pendingJobKeys;
}

ChunkManager::ChunkManager(int viewRadius, int baseSeed)
    : viewRadius(viewRadius), baseSeed(baseSeed), pool(std::max(1u, std::thread::hardware_concurrency() > 1 ? std::thread::hardware_concurrency() - 1 : 1)) {}

void ChunkManager::update(const glm::vec3& camPos) {
    // compute chunk coords from camera position
    int centerX = static_cast<int>(std::floor(camPos.x / static_cast<float>(Chunk::Chunk::sizeX)));
    int centerZ = static_cast<int>(std::floor(camPos.z / static_cast<float>(Chunk::Chunk::sizeZ)));

    // ensure chunks within viewRadius are present
    int jobsThisFrame = 0;
    const int MAX_JOBS_PER_FRAME = 16;
    const size_t MAX_PENDING_JOBS = 256;
    int proactiveThisFrame = 0;
    // cap total pending jobs to prevent runaway rebuild cascades
    // collect generation jobs here so we can prioritize them by proximity
    struct JobToSubmit {
        int64_t key;
        int cx, cz;
        int originX, originZ;
        uint64_t generation{0};
        float priority{0.0f};
        std::vector<uint8_t> vox;
        std::vector<Chunk::NeighborSnapshot> neighbors;
        bool hasVox{false};
    };
    
    std::vector<JobToSubmit> jobsToSubmit;

    for (int dx = -viewRadius; dx <= viewRadius; ++dx) {
        for (int dz = -viewRadius; dz <= viewRadius; ++dz) {
            int cx = centerX + dx;
            int cz = centerZ + dz;
            int64_t k = keyFromCoords(cx, cz);
            if (chunks.find(k) == chunks.end()) {
                // create placeholder chunk and submit generation + meshing job to threadpool
                int originX = cx * Chunk::Chunk::sizeX;
                int originZ = cz * Chunk::Chunk::sizeZ;
                auto c = std::make_unique<Chunk>(originX, originZ, baseSeed);
                chunks.emplace(k, std::move(c));
                // instead of dispatching immediately, stage the job with a priority
                // compute squared distance from camera to chunk center
                float centerX = static_cast<float>(originX) + Chunk::Chunk::sizeX * 0.5f;
                float centerZ = static_cast<float>(originZ) + Chunk::Chunk::sizeZ * 0.5f;
                float dx = centerX - camPos.x;
                float dz = centerZ - camPos.z;
                float prio = dx*dx + dz*dz;
                jobsToSubmit.push_back({k, cx, cz, originX, originZ, 0u, prio, {}, {}, false});
            }
        }
    }

    // Also schedule mesh jobs for any existing chunk that doesn't yet have a mesh
    // (this covers the case where too many new chunks were created in a single
    // frame and generation jobs were not dispatched due to the per-frame cap).
    // OPTIMIZATION: Only check chunks within view radius + buffer to avoid iterating
    // through thousands of chunks that are far away
    for (int dx = -viewRadius - 2; dx <= viewRadius + 2; ++dx) {
        for (int dz = -viewRadius - 2; dz <= viewRadius + 2; ++dz) {
            int cx = centerX + dx;
            int cz = centerZ + dz;
            int64_t k = keyFromCoords(cx, cz);

            auto it = chunks.find(k);
            if (it == chunks.end()) continue; // chunk doesn't exist
            auto &c = it->second;
            if (c->getMesh() != nullptr) continue; // already meshed

            // skip if we already have a pending job or it's already staged
            if (pendingJobKeys.count(k)) continue;
            bool alreadyStaged = false;
            for (auto &jt : jobsToSubmit) if (jt.key == k) { alreadyStaged = true; break; }
            if (alreadyStaged) continue;

            int originX = c->getOrigin().x;
            int originZ = c->getOrigin().z;
            float centerXf = static_cast<float>(originX) + Chunk::Chunk::sizeX * 0.5f;
            float centerZf = static_cast<float>(originZ) + Chunk::Chunk::sizeZ * 0.5f;
            float ddx = centerXf - camPos.x;
            float ddz = centerZf - camPos.z;
            float prio = ddx*ddx + ddz*ddz;
            jobsToSubmit.push_back({k, cx, cz, originX, originZ, c->getGeneration(), prio, {}, {}, true});
        }
    }

    // Before polling, submit a few of the staged generation jobs ordered by proximity
    if (!jobsToSubmit.empty()) {
        std::sort(jobsToSubmit.begin(), jobsToSubmit.end(), [](auto &a, auto &b){ return a.priority < b.priority; });
        for (auto &j : jobsToSubmit) {
            if (jobsThisFrame >= MAX_JOBS_PER_FRAME) break;
            if (pendingJobs.size() >= MAX_PENDING_JOBS) break;
            // double-check chunk still present
            auto itc = chunks.find(j.key);
            if (itc == chunks.end()) continue;
            int seed = baseSeed;
            // stamp with current generation
            uint64_t gen = itc->second->getGeneration();
            // Fast O(1) duplicate check using set
            if (pendingJobKeys.count(j.key)) {
                continue;
            }

            auto fut = pool.enqueue([originX=j.originX, originZ=j.originZ, seed]() {
                Chunk worker(originX, originZ, seed);
                worker.generate();
                // Use worker-side mesher with deterministic neighbor generation
                auto vox = worker.getVoxelsCopy();
                std::vector<Chunk::NeighborSnapshot> emptyNeigh;
                return Chunk::buildMeshDataFromVoxelsWithNeighbors(std::move(vox), originX, originZ, emptyNeigh, seed);
            });
            auto node = std::make_unique<PendingJobNode>();
            node->key = j.key; node->cx = j.cx; node->cz = j.cz; node->fut = std::move(fut); node->generation = gen; node->priority = j.priority;
            if (node) {
                pendingJobs.push_back(std::move(node));
                pendingJobKeys.insert(j.key);
            } else {
                std::cerr << "ChunkManager: attempted to push null node (initial submit) - skipping" << std::endl;
            }
            ++jobsThisFrame;
        }
        jobsToSubmit.clear();
    }

    // poll pending jobs for completion
    // New rebuild jobs are staged to avoid mutating `pendingJobs` while iterating it
    std::vector<JobToSubmit> newJobsToSubmit;
    std::vector<std::unique_ptr<PendingJobNode>> newJobs;
    // Defensive: remove any stray null entries that somehow ended up in pendingJobs
    if (!pendingJobs.empty()) {
        pendingJobs.erase(std::remove_if(pendingJobs.begin(), pendingJobs.end(), [](const std::unique_ptr<PendingJobNode>& p){ return !p; }), pendingJobs.end());
    }
    size_t idx = 0;
    using namespace std::chrono_literals;
    while (idx < pendingJobs.size()) {
        auto &up = pendingJobs[idx];
        if (!up) {
            if (idx != pendingJobs.size() - 1) std::swap(up, pendingJobs.back());
            pendingJobs.pop_back();
            continue;
        }
        auto *pj = up.get();

        // some futures may become invalid if moved or cancelled; skip them defensively
        if (!pj->fut.valid()) {
            pendingJobKeys.erase(pj->key);
            if (idx != pendingJobs.size() - 1) std::swap(up, pendingJobs.back());
            pendingJobs.pop_back();
            continue;
        }

        if (pj->fut.wait_for(0ms) == std::future_status::ready) {
            Chunk::MeshData md;
            // futures are polled via wait_for above and we ensure validity before
            // calling get(); the project is built with -fno-exceptions, so avoid
            // try/catch usage and rely on the validity checks instead.
            if (!pj->fut.valid()) {
                pendingJobKeys.erase(pj->key);
                if (idx != pendingJobs.size() - 1) std::swap(up, pendingJobs.back());
                pendingJobs.pop_back();
                continue;
            }
            md = pj->fut.get();

            // Remove from pending set
            pendingJobKeys.erase(pj->key);

            auto itc = chunks.find(pj->key);
            if (itc != chunks.end()) {
                // if the chunk's generation has advanced since the job was submitted, drop it
                uint64_t curGen = itc->second->getGeneration();
                if (pj->generation != curGen) {
                    // Stale job, drop it
                } else {
                    bool voxelsChanged = itc->second->uploadMeshData(std::move(md));
                    // DISABLED: Neighbor rebuilds cause massive cascades and slowdowns
                    // Only rebuild direct face-adjacent neighbors when voxels change
                    if (false && voxelsChanged) {
                        // Only rebuild 4 orthogonal neighbors (not diagonals) to reduce cascades
                        const int orthogonals[4][2] = {{-1,0}, {1,0}, {0,-1}, {0,1}};
                        for (int i = 0; i < 4; ++i) {
                            int odx = orthogonals[i][0];
                            int odz = orthogonals[i][1];
                            int ncx = pj->cx + odx;
                            int ncz = pj->cz + odz;
                            int64_t nk = keyFromCoords(ncx, ncz);
                            auto itn = chunks.find(nk);
                            if (itn == chunks.end()) continue;

                            // If the neighbor has no uploaded mesh (and therefore no voxel
                            // snapshot), request a generation job for it so we can obtain the
                            // required context for a subsequent rebuild. This avoids the
                            // situation where one side is rebuilt and the other remains stale
                            // for several frames, causing visible seams.
                            auto voxCopy = itn->second->getVoxelsCopy();
                            if (voxCopy.empty()) {
                                // Neighbor lacks a voxel snapshot: request generation (if not already requested)
                                int sx = ncx, sz = ncz;
                                int64_t sk = keyFromCoords(sx, sz);
                                if (!pendingJobKeys.count(sk)) {
                                    bool alreadyStaged = false;
                                    for (auto &jt : jobsToSubmit) if (jt.key == sk) { alreadyStaged = true; break; }
                                    if (!alreadyStaged) {
                                        // Only request generation for neighbors reasonably close to the camera
                                        if (std::abs(sx - centerX) <= viewRadius + 1 && std::abs(sz - centerZ) <= viewRadius + 1) {
                                            jobsToSubmit.push_back({sk, sx, sz, sx * Chunk::Chunk::sizeX, sz * Chunk::Chunk::sizeZ, 0u, 0.0f, {}, {}, false});
                                        }
                                    }
                                }
                                // We don't have a voxel snapshot to rebuild right now; move on
                                continue;
                            }

                            // avoid duplicate pending jobs
                            if (pendingJobKeys.count(nk)) continue;
                            bool alreadyStaged = false;
                            for (auto &jt : newJobsToSubmit) if (jt.key == nk) { alreadyStaged = true; break; }
                            if (alreadyStaged) continue;

                            // (we already captured voxCopy above)
                            // check pending cap (we're only staging; final cap check will be when dispatching)
                            JobToSubmit js; js.key = nk; js.cx = ncx; js.cz = ncz; js.originX = itn->second->getOrigin().x; js.originZ = itn->second->getOrigin().z; js.generation = itn->second->getGeneration();
                            float centerX = static_cast<float>(js.originX) + Chunk::Chunk::sizeX * 0.5f;
                            float centerZ = static_cast<float>(js.originZ) + Chunk::Chunk::sizeZ * 0.5f;
                            float dx = centerX - camPos.x;
                            float dz = centerZ - camPos.z;
                            js.priority = dx*dx + dz*dz;
                            js.vox = std::move(voxCopy);

                            std::vector<std::pair<int,int>> missing;
                            auto hasSnapshot = [&](int ox,int oz){
                                for (auto &nns : js.neighbors) if (nns.offsetX==ox && nns.offsetZ==oz) return true; return false;
                            };
                            for (int ox = -1; ox <= 1; ++ox) {
                                for (int oz = -1; oz <= 1; ++oz) {
                                    int sx = ncx + ox;
                                    int sz = ncz + oz;
                                    int64_t sk = keyFromCoords(sx, sz);
                                    auto it2 = chunks.find(sk);
                                    if (it2 == chunks.end()) {
                                        missing.emplace_back(sx, sz);
                                        continue;
                                    }
                                    auto svox = it2->second->getVoxelsCopy();
                                    if (svox.empty()) {
                                        missing.emplace_back(sx, sz);
                                        continue;
                                    }
                                    Chunk::NeighborSnapshot ns; ns.offsetX = ox; ns.offsetZ = oz; ns.voxels = std::move(svox);
                                    js.neighbors.push_back(std::move(ns));
                                }
                            }

                            // Determine a minimal required set for correct corner meshing:
                            // the neighbor itself (0,0), the orthogonals (-odx,0) and (0,-odz),
                            // and the original changed chunk (-odx,-odz).
                            std::vector<std::pair<int,int>> required;
                            int rox = -odx, roz = -odz;
                            required.emplace_back(0,0);
                            required.emplace_back(rox,0);
                            required.emplace_back(0,roz);
                            required.emplace_back(rox,roz);

                            std::vector<std::pair<int,int>> missingRequired;
                            for (auto &r : required) {
                                if (!hasSnapshot(r.first, r.second)) {
                                    int sx = ncx + r.first;
                                    int sz = ncz + r.second;
                                    missingRequired.emplace_back(sx, sz);
                                }
                            }

                            if (!missingRequired.empty()) {
                                // Record metrics for diagnostics
                                ++delayedRebuilds;
                                totalMissingSnapshots += missingRequired.size();
                                // snapshot completeness histogram (0..9)
                                size_t snapCount = js.neighbors.size();
                                if (snapCount > 9) snapCount = 9;
                                ++snapshotCompletenessHistogram[snapCount];

                                // Try to proactively submit a small, bounded number of generation
                                // jobs to obtain the required neighbor snapshots. Cap per-frame to
                                // avoid runaway propagation.
                                for (auto &m : missingRequired) {
                                    int sx = m.first, sz = m.second;
                                    if (std::abs(sx - centerX) > viewRadius + 1 || std::abs(sz - centerZ) > viewRadius + 1) continue;
                                    if (proactiveThisFrame >= PROACTIVE_GENERATE_PER_FRAME) break;
                                    int64_t sk = keyFromCoords(sx, sz);
                                    if (pendingJobKeys.count(sk)) continue;
                                    bool alreadyStaged = false;
                                    for (auto &jt : jobsToSubmit) if (jt.key == sk) { alreadyStaged = true; break; }
                                    if (alreadyStaged) continue;

                                    // Ensure the chunk exists as a placeholder so the generation job has
                                    // a target and future uploads can be trusted.
                                    if (chunks.find(sk) == chunks.end()) {
                                        auto c = std::make_unique<Chunk>(sx * Chunk::Chunk::sizeX, sz * Chunk::Chunk::sizeZ, baseSeed);
                                        chunks.emplace(sk, std::move(c));
                                    }

                                    // Submit generation immediately (bypass staged list) if we have capacity
                                    if (pendingJobs.size() < MAX_PENDING_JOBS && jobsThisFrame < MAX_JOBS_PER_FRAME) {
                                        if (pendingJobKeys.count(sk)) continue;

                                        auto &target = chunks.at(sk);
                                        uint64_t gen = target->getGeneration();
                                        auto fut = pool.enqueue([originX = sx * Chunk::Chunk::sizeX, originZ = sz * Chunk::Chunk::sizeZ, seed = baseSeed]() {
                                            Chunk worker(originX, originZ, seed);
                                            worker.generate();
                                            return worker.buildMeshData();
                                        });
                                        auto node = std::make_unique<PendingJobNode>();
                                        node->key = sk; node->cx = sx; node->cz = sz; node->fut = std::move(fut); node->generation = gen; node->priority = 0.0f;
                                        if (node) {
                                            pendingJobs.push_back(std::move(node));
                                            pendingJobKeys.insert(sk);
                                        } else {
                                            std::cerr << "ChunkManager: attempted to push null node (proactive submit) - skipping" << std::endl;
                                        }
                                        ++proactiveThisFrame;
                                        ++proactiveGenerationsSubmitted;
                                        ++jobsThisFrame;
                                    } else {
                                        // fallback: stage it to be picked up in the general submission pass
                                        jobsToSubmit.push_back({sk, sx, sz, sx * Chunk::Chunk::sizeX, sz * Chunk::Chunk::sizeZ, 0u, 0.0f, {}, {}, false});
                                    }
                                }
                                std::cerr << "ChunkManager: delaying rebuild for (" << ncx << "," << ncz << ") - missing " << missingRequired.size() << " required snapshots" << std::endl;
                                continue;
                            }

                            js.hasVox = true;
                            newJobsToSubmit.push_back(std::move(js));
                        }
                    }
                }
            }
            

            // remove handled node by swap-with-back + pop_back
            if (idx != pendingJobs.size() - 1) std::swap(up, pendingJobs.back());
            pendingJobs.pop_back();
            // do not increment idx; we swapped in a new element at idx and need to re-process it
            continue;
        } else {
            ++idx;
        }
    }

    // dispatch staged rebuild jobs prioritized by proximity
    if (!newJobsToSubmit.empty()) {
        std::sort(newJobsToSubmit.begin(), newJobsToSubmit.end(), [](auto &a, auto &b){ return a.priority < b.priority; });
        for (auto &j : newJobsToSubmit) {
            if (jobsThisFrame >= MAX_JOBS_PER_FRAME) break;
            if (pendingJobs.size() >= MAX_PENDING_JOBS) {
                std::cerr << "ChunkManager: skipping rebuild for (" << j.cx << "," << j.cz << ") due to pending job cap" << std::endl;
                continue;
            }
            if (!j.hasVox) continue;
            // Defensive: the voxel snapshot may have been moved-from earlier
            // (duplicate staging or prior move). Skip jobs with empty voxel
            // buffers to avoid passing an empty snapshot into the worker
            // mesher which assumes a non-empty voxels array when in-bounds
            // accesses occur.
            if (j.vox.empty()) {
                std::cerr << "ChunkManager: skipping rebuild for (" << j.cx << "," << j.cz << ") because voxel snapshot is empty (likely moved); deferring" << std::endl;
                continue;
            }
            // Fast duplicate check
            if (pendingJobKeys.count(j.key)) continue;

            auto fut2 = pool.enqueue([vox = std::move(j.vox), ox = j.originX, oz = j.originZ, neigh = j.neighbors, seed = this->baseSeed]() mutable {
                return Chunk::buildMeshDataFromVoxelsWithNeighbors(std::move(vox), ox, oz, neigh, seed);
            });
            auto node = std::make_unique<PendingJobNode>();
            node->key = j.key; node->cx = j.cx; node->cz = j.cz; node->fut = std::move(fut2); node->generation = j.generation; node->priority = j.priority;
            if (node) {
                newJobs.push_back(std::move(node));
            } else {
                std::cerr << "ChunkManager: attempted to push null node into newJobs - skipping" << std::endl;
            }
            ++jobsThisFrame;
        }
    }

    // Append staged jobs after we've finished iterating `pendingJobs` to avoid iterator invalidation
    if (!newJobs.empty()) {
        for (auto &pj : newJobs) {
            if (pj) {
                pendingJobKeys.insert(pj->key);
                pendingJobs.push_back(std::move(pj));
            }
        }
        newJobs.clear();
    }

    // unload chunks outside the (viewRadius + 1) region
    std::vector<int64_t> toRemove;
    for (auto &p : chunks) {
        int64_t k = p.first;
        int cx = static_cast<int>(k >> 32);
        int cz = static_cast<int>(k & 0xffffffff);
        if (std::abs(cx - centerX) > viewRadius + 1 || std::abs(cz - centerZ) > viewRadius + 1) {
            // don't remove if there's an outstanding pending job
            if (!pendingJobKeys.count(k)) {
                toRemove.push_back(k);
            }
        }
    }
    for (auto k : toRemove) {
        chunks.erase(k);
    }
    // Periodic metrics disabled to reduce overhead
}

uint8_t ChunkManager::getBlock(int worldX, int worldY, int worldZ) const {
    // Convert world coords to chunk coords
    int cx = static_cast<int>(std::floor(static_cast<float>(worldX) / Chunk::Chunk::sizeX));
    int cz = static_cast<int>(std::floor(static_cast<float>(worldZ) / Chunk::Chunk::sizeZ));

    int64_t key = keyFromCoords(cx, cz);
    auto it = chunks.find(key);
    if (it == chunks.end()) return 0; // Chunk not loaded

    // Convert to local chunk coordinates
    int localX = worldX - cx * Chunk::Chunk::sizeX;
    int localZ = worldZ - cz * Chunk::Chunk::sizeZ;

    // Check bounds
    if (worldY < 0 || worldY >= Chunk::Chunk::sizeY ||
        localX < 0 || localX >= Chunk::Chunk::sizeX ||
        localZ < 0 || localZ >= Chunk::Chunk::sizeZ) {
        return 0;
    }

    auto voxels = it->second->getVoxelsCopy();
    if (voxels.empty()) return 0;

    int idx = (localX * Chunk::Chunk::sizeY + worldY) * Chunk::Chunk::sizeZ + localZ;
    return voxels[idx];
}

bool ChunkManager::setBlock(int worldX, int worldY, int worldZ, uint8_t blockId) {
    // Convert world coords to chunk coords
    int cx = static_cast<int>(std::floor(static_cast<float>(worldX) / Chunk::Chunk::sizeX));
    int cz = static_cast<int>(std::floor(static_cast<float>(worldZ) / Chunk::Chunk::sizeZ));

    int64_t key = keyFromCoords(cx, cz);
    auto it = chunks.find(key);
    if (it == chunks.end()) return false; // Chunk not loaded

    // Convert to local chunk coordinates
    int localX = worldX - cx * Chunk::Chunk::sizeX;
    int localZ = worldZ - cz * Chunk::Chunk::sizeZ;

    // Check bounds
    if (worldY < 0 || worldY >= Chunk::Chunk::sizeY ||
        localX < 0 || localX >= Chunk::Chunk::sizeX ||
        localZ < 0 || localZ >= Chunk::Chunk::sizeZ) {
        return false;
    }

    // Get voxel data (need to modify the chunk directly, not a copy)
    auto voxels = it->second->getVoxelsCopy();
    if (voxels.empty()) {
        // If chunk has no voxels yet, generate them first to preserve terrain
        Chunk tempChunk(cx * Chunk::Chunk::sizeX, cz * Chunk::Chunk::sizeZ, baseSeed);
        tempChunk.generate();
        voxels = tempChunk.getVoxelsCopy();
    }

    int idx = (localX * Chunk::Chunk::sizeY + worldY) * Chunk::Chunk::sizeZ + localZ;
    voxels[idx] = blockId;

    // Collect neighbor snapshots for proper meshing
    std::vector<Chunk::NeighborSnapshot> neighbors;
    for (int ox = -1; ox <= 1; ++ox) {
        for (int oz = -1; oz <= 1; ++oz) {
            if (ox == 0 && oz == 0) continue; // Skip self

            int ncx = cx + ox;
            int ncz = cz + oz;
            int64_t nkey = keyFromCoords(ncx, ncz);
            auto nit = chunks.find(nkey);

            if (nit != chunks.end()) {
                auto neighborVoxels = nit->second->getVoxelsCopy();
                if (!neighborVoxels.empty()) {
                    Chunk::NeighborSnapshot ns;
                    ns.offsetX = ox;
                    ns.offsetZ = oz;
                    ns.voxels = std::move(neighborVoxels);
                    neighbors.push_back(std::move(ns));
                }
            }
        }
    }

    // Rebuild the mesh for this chunk with neighbor awareness
    auto meshData = Chunk::buildMeshDataFromVoxelsWithNeighbors(
        std::move(voxels), cx * Chunk::Chunk::sizeX, cz * Chunk::Chunk::sizeZ, neighbors, baseSeed
    );
    it->second->uploadMeshData(std::move(meshData));

    return true;
}

bool ChunkManager::raycast(const glm::vec3& origin, const glm::vec3& direction, float maxDistance,
                            glm::ivec3& hitPos, glm::ivec3& placePos) const {
    // DDA-like voxel raycast algorithm
    glm::vec3 pos = origin;
    glm::vec3 dir = glm::normalize(direction);

    // Step size for each axis
    glm::vec3 step(
        (dir.x > 0) ? 1.0f : ((dir.x < 0) ? -1.0f : 0.0f),
        (dir.y > 0) ? 1.0f : ((dir.y < 0) ? -1.0f : 0.0f),
        (dir.z > 0) ? 1.0f : ((dir.z < 0) ? -1.0f : 0.0f)
    );

    // Distance to travel along ray to cross one voxel boundary on each axis
    glm::vec3 tDelta(
        (step.x != 0) ? std::abs(1.0f / dir.x) : std::numeric_limits<float>::max(),
        (step.y != 0) ? std::abs(1.0f / dir.y) : std::numeric_limits<float>::max(),
        (step.z != 0) ? std::abs(1.0f / dir.z) : std::numeric_limits<float>::max()
    );

    // Current voxel position
    glm::ivec3 voxel(std::floor(pos.x), std::floor(pos.y), std::floor(pos.z));
    glm::ivec3 prevVoxel = voxel;

    // Distance along ray to next voxel boundary on each axis
    glm::vec3 tMax(
        (step.x > 0) ? ((voxel.x + 1) - pos.x) / dir.x : (voxel.x - pos.x) / dir.x,
        (step.y > 0) ? ((voxel.y + 1) - pos.y) / dir.y : (voxel.y - pos.y) / dir.y,
        (step.z > 0) ? ((voxel.z + 1) - pos.z) / dir.z : (voxel.z - pos.z) / dir.z
    );

    float distance = 0.0f;
    const float stepSize = 0.1f;
    const int maxSteps = static_cast<int>(maxDistance / stepSize) + 1;

    for (int i = 0; i < maxSteps && distance < maxDistance; ++i) {
        // Check if current voxel is solid
        uint8_t block = getBlock(voxel.x, voxel.y, voxel.z);
        if (block != 0) {
            hitPos = voxel;
            placePos = prevVoxel;
            return true;
        }

        prevVoxel = voxel;

        // Step to next voxel
        if (tMax.x < tMax.y) {
            if (tMax.x < tMax.z) {
                voxel.x += static_cast<int>(step.x);
                distance = tMax.x;
                tMax.x += tDelta.x;
            } else {
                voxel.z += static_cast<int>(step.z);
                distance = tMax.z;
                tMax.z += tDelta.z;
            }
        } else {
            if (tMax.y < tMax.z) {
                voxel.y += static_cast<int>(step.y);
                distance = tMax.y;
                tMax.y += tDelta.y;
            } else {
                voxel.z += static_cast<int>(step.z);
                distance = tMax.z;
                tMax.z += tDelta.z;
            }
        }
    }

    return false;
}