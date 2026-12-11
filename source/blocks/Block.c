#include <blocks/Block.h>

#include <rendering/TextureMap.h>
#include <rendering/VertexFmt.h>

static Texture_Map textureMap;

// PATH PREFIX
#define PPRX "romfs:/textures/blocks/"

// One entry per file in romfs/textures/blocks/ (1.6 resource pack names). texport fills them in.
#define TEXTURE_FILES          \
	T(stone)                   \
	T(grass_top)               \
	T(grass_side)              \
	T(grass_side_snowed)       \
	T(dirt)                    \
	T(cobblestone)             \
	T(cobblestone_mossy)       \
	T(planks_oak)              \
	T(sapling_oak)             \
	T(bedrock)                 \
	T(water_still)             \
	T(lava_still)              \
	T(sand)                    \
	T(gravel)                  \
	T(gold_ore)                \
	T(iron_ore)                \
	T(coal_ore)                \
	T(diamond_ore)             \
	T(redstone_ore)            \
	T(log_oak)                 \
	T(log_oak_top)             \
	T(leaves_oak)              \
	T(leaves_oak_opaque)       \
	T(sponge)                  \
	T(glass)                   \
	T(wool)                    \
	T(flower_dandelion)        \
	T(flower_rose)             \
	T(mushroom_brown)          \
	T(mushroom_red)            \
	T(gold_block)              \
	T(iron_block)              \
	T(diamond_block)           \
	T(stone_slab_top)          \
	T(stone_slab_side)         \
	T(brick)                   \
	T(tnt_top)                 \
	T(tnt_side)                \
	T(tnt_bottom)              \
	T(bookshelf)               \
	T(obsidian)                \
	T(torch_on)                \
	T(fire_layer_0)            \
	T(mob_spawner)             \
	T(chest_top)               \
	T(chest_side)              \
	T(chest_front)             \
	T(redstone_dust_cross)     \
	T(crafting_table_top)      \
	T(crafting_table_side)     \
	T(crafting_table_front)    \
	T(wheat_stage_0)           \
	T(wheat_stage_1)           \
	T(wheat_stage_2)           \
	T(wheat_stage_3)           \
	T(wheat_stage_4)           \
	T(wheat_stage_5)           \
	T(wheat_stage_6)           \
	T(wheat_stage_7)           \
	T(farmland_wet)            \
	T(farmland_dry)            \
	T(furnace_top)             \
	T(furnace_side)            \
	T(furnace_front_off)       \
	T(furnace_front_on)        \
	T(door_wood_upper)         \
	T(door_wood_lower)         \
	T(door_iron_upper)         \
	T(door_iron_lower)         \
	T(ladder)                  \
	T(rail_normal)             \
	T(rail_normal_turned)      \
	T(lever)                   \
	T(redstone_torch_on)       \
	T(redstone_torch_off)      \
	T(snow)                    \
	T(ice)                     \
	T(cactus_top)              \
	T(cactus_side)             \
	T(cactus_bottom)           \
	T(clay)                    \
	T(reeds)                   \
	T(jukebox_top)             \
	T(jukebox_side)

#define T(n) PPRX #n ".png",
const char* texture_files[] = {TEXTURE_FILES};
#undef T

static struct {
#define T(n) Texture_MapIcon n;
	TEXTURE_FILES
#undef T
} icon;

void Block_Init() {
	Texture_MapInit(&textureMap, texture_files, sizeof(texture_files) / sizeof(texture_files[0]));
#define T(n) icon.n = Texture_MapGetIcon(&textureMap, PPRX #n ".png");
	TEXTURE_FILES
#undef T
}
void Block_Deinit() { C3D_TexDelete(&textureMap.texture); }

void* Block_GetTextureMap() { return &textureMap.texture; }

// Missing textures load as an all-zero icon.
static Texture_MapIcon orElse(Texture_MapIcon i, Texture_MapIcon fallback) { return i.textureHash ? i : fallback; }

static Texture_MapIcon topSideBottom(Direction d, Texture_MapIcon top, Texture_MapIcon side, Texture_MapIcon bottom) {
	return d == Direction_Top ? top : d == Direction_Bottom ? bottom : side;
}

// Blocks with a front face show it on the south side until facing is stored in metadata.
static Texture_MapIcon withFront(Direction d, Texture_MapIcon top, Texture_MapIcon side, Texture_MapIcon front) {
	return d == Direction_Top || d == Direction_Bottom ? top : d == Direction_South ? front : side;
}

void Block_GetTexture(Block block, Direction direction, uint8_t metadata, int16_t* out_uv) {
	Texture_MapIcon i = {0, 0, 0};
	switch (block) {
		case Block_Air: return;
		case Block_Stone: i = icon.stone; break;
		case Block_Grass: i = topSideBottom(direction, icon.grass_top, icon.grass_side, icon.dirt); break;
		case Block_Dirt: i = icon.dirt; break;
		case Block_Cobblestone: i = icon.cobblestone; break;
		case Block_Planks: i = icon.planks_oak; break;
		case Block_Sapling: i = icon.sapling_oak; break;
		case Block_Bedrock: i = icon.bedrock; break;
		case Block_FlowingWater:
		case Block_Water: i = icon.water_still; break;
		case Block_FlowingLava:
		case Block_Lava: i = icon.lava_still; break;
		case Block_Sand: i = icon.sand; break;
		case Block_Gravel: i = icon.gravel; break;
		case Block_GoldOre: i = icon.gold_ore; break;
		case Block_IronOre: i = icon.iron_ore; break;
		case Block_CoalOre: i = icon.coal_ore; break;
		case Block_Log: i = topSideBottom(direction, icon.log_oak_top, icon.log_oak, icon.log_oak_top); break;
		case Block_Leaves: i = orElse(icon.leaves_oak_opaque, icon.leaves_oak); break;
		case Block_Sponge: i = icon.sponge; break;
		case Block_Glass: i = icon.glass; break;
		case Block_Wool: i = icon.wool; break;
		case Block_Dandelion: i = icon.flower_dandelion; break;
		case Block_Rose: i = icon.flower_rose; break;
		case Block_BrownMushroom: i = icon.mushroom_brown; break;
		case Block_RedMushroom: i = icon.mushroom_red; break;
		case Block_GoldBlock: i = icon.gold_block; break;
		case Block_IronBlock: i = icon.iron_block; break;
		case Block_DoubleSlab:
		case Block_Slab: i = topSideBottom(direction, icon.stone_slab_top, icon.stone_slab_side, icon.stone_slab_top); break;
		case Block_Brick: i = icon.brick; break;
		case Block_TNT: i = topSideBottom(direction, icon.tnt_top, icon.tnt_side, icon.tnt_bottom); break;
		case Block_Bookshelf: i = topSideBottom(direction, icon.planks_oak, icon.bookshelf, icon.planks_oak); break;
		case Block_MossyCobblestone: i = icon.cobblestone_mossy; break;
		case Block_Obsidian: i = icon.obsidian; break;
		case Block_Torch: i = icon.torch_on; break;
		case Block_Fire: i = icon.fire_layer_0; break;
		case Block_MobSpawner: i = icon.mob_spawner; break;
		case Block_WoodStairs: i = icon.planks_oak; break;
		case Block_Chest:  // 1.6+ packs draw chests as entities, so there may be no block texture
			i = withFront(direction, orElse(icon.chest_top, icon.planks_oak), orElse(icon.chest_side, icon.planks_oak),
				      orElse(icon.chest_front, icon.planks_oak));
			break;
		case Block_RedstoneWire: i = icon.redstone_dust_cross; break;
		case Block_DiamondOre: i = icon.diamond_ore; break;
		case Block_DiamondBlock: i = icon.diamond_block; break;
		case Block_CraftingTable:
			i = direction == Direction_Bottom ? icon.planks_oak
							  : withFront(direction, icon.crafting_table_top, icon.crafting_table_side,
								      icon.crafting_table_front);
			break;
		case Block_Wheat: {
			const Texture_MapIcon stages[] = {icon.wheat_stage_0, icon.wheat_stage_1, icon.wheat_stage_2, icon.wheat_stage_3,
							  icon.wheat_stage_4, icon.wheat_stage_5, icon.wheat_stage_6, icon.wheat_stage_7};
			i = stages[metadata & 7];
			break;
		}
		case Block_Farmland: i = direction == Direction_Top ? (metadata ? icon.farmland_wet : icon.farmland_dry) : icon.dirt; break;
		case Block_Furnace: i = withFront(direction, icon.furnace_top, icon.furnace_side, icon.furnace_front_off); break;
		case Block_LitFurnace: i = withFront(direction, icon.furnace_top, icon.furnace_side, icon.furnace_front_on); break;
		case Block_SignPost:
		case Block_WallSign: i = icon.planks_oak; break;
		case Block_WoodDoor: i = (metadata & 8) ? icon.door_wood_upper : icon.door_wood_lower; break;
		case Block_IronDoor: i = (metadata & 8) ? icon.door_iron_upper : icon.door_iron_lower; break;
		case Block_Ladder: i = icon.ladder; break;
		case Block_Rail: i = metadata >= 6 ? icon.rail_normal_turned : icon.rail_normal; break;
		case Block_CobblestoneStairs: i = icon.cobblestone; break;
		case Block_Lever: i = icon.lever; break;
		case Block_StonePressurePlate: i = icon.stone; break;
		case Block_WoodPressurePlate: i = icon.planks_oak; break;
		case Block_RedstoneOre:
		case Block_LitRedstoneOre: i = icon.redstone_ore; break;
		case Block_RedstoneTorchOff: i = icon.redstone_torch_off; break;
		case Block_RedstoneTorch: i = icon.redstone_torch_on; break;
		case Block_StoneButton: i = icon.stone; break;
		case Block_SnowLayer:
		case Block_Snow: i = icon.snow; break;
		case Block_Ice: i = icon.ice; break;
		case Block_Cactus: i = topSideBottom(direction, icon.cactus_top, icon.cactus_side, icon.cactus_bottom); break;
		case Block_Clay: i = icon.clay; break;
		case Block_SugarCane: i = icon.reeds; break;
		case Block_Jukebox: i = topSideBottom(direction, icon.jukebox_top, icon.jukebox_side, icon.jukebox_side); break;
		case Block_Fence: i = icon.planks_oak; break;
		default: break;
	}
	out_uv[0] = i.u;
	out_uv[1] = i.v;
}

void Block_GetColor(Block block, uint8_t metadata, Direction direction, uint8_t out_rgb[]) {
	// Alpha has no biomes, so grass and leaves aren't tinted here: their green is
	// baked into the texture.
	// Wool is white only in Alpha; colored wool metadata from old saves is ignored.
	out_rgb[0] = 255;
	out_rgb[1] = 255;
	out_rgb[2] = 255;
}

// Everything that isn't a full solid cube, so faces behind it still get drawn.
// Non-cube blocks are drawn as cubes until flat/custom models exist.
bool Block_Opaque(Block block, uint8_t metadata) {
	switch (block) {
		case Block_Air:
		case Block_Sapling:
		case Block_FlowingWater:
		case Block_Water:
		case Block_FlowingLava:
		case Block_Lava:
		case Block_Glass:
		case Block_Dandelion:
		case Block_Rose:
		case Block_BrownMushroom:
		case Block_RedMushroom:
		case Block_Slab:
		case Block_Torch:
		case Block_Fire:
		case Block_MobSpawner:
		case Block_WoodStairs:
		case Block_RedstoneWire:
		case Block_Wheat:
		case Block_Farmland:
		case Block_SignPost:
		case Block_WoodDoor:
		case Block_Ladder:
		case Block_Rail:
		case Block_CobblestoneStairs:
		case Block_WallSign:
		case Block_Lever:
		case Block_StonePressurePlate:
		case Block_IronDoor:
		case Block_WoodPressurePlate:
		case Block_RedstoneTorchOff:
		case Block_RedstoneTorch:
		case Block_StoneButton:
		case Block_SnowLayer:
		case Block_Ice:
		case Block_Cactus:
		case Block_SugarCane:
		case Block_Fence: return false;
		default: return true;
	}
}

const char* Block_SoundMaterial(Block block) {
	switch (block) {
		case Block_Grass:
		case Block_Dirt:
		case Block_Farmland:
		case Block_Leaves:
		case Block_Sapling:
		case Block_SugarCane: return "grass";
		case Block_Gravel:
		case Block_Clay: return "gravel";
		case Block_Sand: return "sand";
		case Block_Wool: return "cloth";
		case Block_Snow:
		case Block_SnowLayer: return "snow";
		case Block_Log:
		case Block_Planks:
		case Block_Bookshelf:
		case Block_Chest:
		case Block_CraftingTable:
		case Block_WoodStairs:
		case Block_WoodDoor:
		case Block_Ladder:
		case Block_Fence:
		case Block_Jukebox:
		case Block_SignPost:
		case Block_WallSign:
		case Block_WoodPressurePlate: return "wood";
		default: return "stone";
	}
}

const char* BlockNames[BLOCK_ID_LIMIT] = {
    [Block_Air] = "Air",
    [Block_Stone] = "Stone",
    [Block_Grass] = "Grass",
    [Block_Dirt] = "Dirt",
    [Block_Cobblestone] = "Cobblestone",
    [Block_Planks] = "Planks",
    [Block_Sapling] = "Sapling",
    [Block_Bedrock] = "Bedrock",
    [Block_FlowingWater] = "Water",
    [Block_Water] = "Water",
    [Block_FlowingLava] = "Lava",
    [Block_Lava] = "Lava",
    [Block_Sand] = "Sand",
    [Block_Gravel] = "Gravel",
    [Block_GoldOre] = "Gold Ore",
    [Block_IronOre] = "Iron Ore",
    [Block_CoalOre] = "Coal Ore",
    [Block_Log] = "Log",
    [Block_Leaves] = "Leaves",
    [Block_Sponge] = "Sponge",
    [Block_Glass] = "Glass",
    [Block_Wool] = "Cloth",
    [Block_Dandelion] = "Flower",
    [Block_Rose] = "Rose",
    [Block_BrownMushroom] = "Mushroom",
    [Block_RedMushroom] = "Mushroom",
    [Block_GoldBlock] = "Block of Gold",
    [Block_IronBlock] = "Block of Iron",
    [Block_DoubleSlab] = "Double Stone Slab",
    [Block_Slab] = "Stone Slab",
    [Block_Brick] = "Bricks",
    [Block_TNT] = "TNT",
    [Block_Bookshelf] = "Bookshelf",
    [Block_MossyCobblestone] = "Moss Stone",
    [Block_Obsidian] = "Obsidian",
    [Block_Torch] = "Torch",
    [Block_Fire] = "Fire",
    [Block_MobSpawner] = "Mob Spawner",
    [Block_WoodStairs] = "Wooden Stairs",
    [Block_Chest] = "Chest",
    [Block_RedstoneWire] = "Redstone Dust",
    [Block_DiamondOre] = "Diamond Ore",
    [Block_DiamondBlock] = "Block of Diamond",
    [Block_CraftingTable] = "Workbench",
    [Block_Wheat] = "Crops",
    [Block_Farmland] = "Farmland",
    [Block_Furnace] = "Furnace",
    [Block_LitFurnace] = "Furnace",
    [Block_SignPost] = "Sign",
    [Block_WoodDoor] = "Wooden Door",
    [Block_Ladder] = "Ladder",
    [Block_Rail] = "Rail",
    [Block_CobblestoneStairs] = "Cobblestone Stairs",
    [Block_WallSign] = "Sign",
    [Block_Lever] = "Lever",
    [Block_StonePressurePlate] = "Stone Pressure Plate",
    [Block_IronDoor] = "Iron Door",
    [Block_WoodPressurePlate] = "Wooden Pressure Plate",
    [Block_RedstoneOre] = "Redstone Ore",
    [Block_LitRedstoneOre] = "Redstone Ore",
    [Block_RedstoneTorchOff] = "Redstone Torch",
    [Block_RedstoneTorch] = "Redstone Torch",
    [Block_StoneButton] = "Button",
    [Block_SnowLayer] = "Snow",
    [Block_Ice] = "Ice",
    [Block_Snow] = "Snow",
    [Block_Cactus] = "Cactus",
    [Block_Clay] = "Clay",
    [Block_SugarCane] = "Reed",
    [Block_Jukebox] = "Jukebox",
    [Block_Fence] = "Fence",
};
