# Texture Atlas Layout

The `block_atlas.png` is a 256×256 pixel texture atlas containing 16×16 pixel tiles.
This gives us a 16×16 grid of block textures.

## Texture Coordinates (Tile Position in Atlas)

| Tile X | Tile Y | Block Type      | Color/Description                    |
|--------|--------|-----------------|--------------------------------------|
| 0      | 0      | Stone           | Gray stone texture                   |
| 1      | 0      | Grass Top       | Green grass top                      |
| 2      | 0      | Dirt            | Brown dirt                           |
| 3      | 0      | Grass Side      | Green-brown grass side               |
| 4      | 0      | Planks          | Wood planks                          |
| 5      | 0      | Log Top         | Wood log rings (top/bottom)          |
| 6      | 0      | Log Side        | Wood log bark (sides)                |
| 7      | 0      | Glass           | Transparent white glass              |
| 8      | 0      | Leaves          | Semi-transparent green leaves        |
| 0      | 1      | Cobblestone     | Darker gray cobblestone              |

## Usage in BlockRegistry

To set a block's texture from the atlas:

```cpp
auto& registry = BlockRegistry::instance();

// For a block with the same texture on all faces:
registry.setAllFacesFromAtlas(blockId, 256, 256, tileX, tileY, 16);

// For blocks with different top/bottom/sides (like grass):
registry.setFaceUVFromAtlas(blockId, 2, 256, 256, 1, 0, 16); // top = grass top
registry.setFaceUVFromAtlas(blockId, 3, 256, 256, 2, 0, 16); // bottom = dirt
// sides = grass side at (3, 0)
for (int face : {0, 1, 4, 5}) {
    registry.setFaceUVFromAtlas(blockId, face, 256, 256, 3, 0, 16);
}
```

## Face Indices

- 0 = +X (right)
- 1 = -X (left)
- 2 = +Y (top)
- 3 = -Y (bottom)
- 4 = +Z (front)
- 5 = -Z (back)
