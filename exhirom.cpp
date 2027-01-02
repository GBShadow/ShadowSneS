/*
 * ExtendedHiROMMap - Support for 48Mbit+ ExHiROM games (including 8MB expanded ROMs).
 * Referenced from esmjanus/snes9xTYL & OniMock/snes9xTYL (173210/snes9xTYL#25, issue #20).
 * Used by: Tales of Phantasia, Daikaijuu Monogatari II, expanded ExHiROM translations.
 */

#include "snes9x.h"
#include "memmap.h"

void CMemory::ExtendedHiROMMap ()
{
    int c;
    int i;

    if (CalculatedSize == 0)
        return;

    // Banks 00->3f (upper 4MB mirror) and 80->bf (lower 4MB mirror)
    for (c = 0; c < 0x400; c += 16)
    {
        Map [c + 0] = Map [c + 0x800] = RAM;
        Map [c + 1] = Map [c + 0x801] = RAM;
        BlockIsRAM [c + 0] = BlockIsRAM [c + 0x800] = TRUE;
        BlockIsRAM [c + 1] = BlockIsRAM [c + 0x801] = TRUE;

        Map [c + 2] = Map [c + 0x802] = (uint8 *) MAP_PPU;
        Map [c + 3] = Map [c + 0x803] = (uint8 *) MAP_PPU;
        Map [c + 4] = Map [c + 0x804] = (uint8 *) MAP_CPU;
        Map [c + 5] = Map [c + 0x805] = (uint8 *) MAP_CPU;

        // HiROM SRAM in banks 20-3f and a0-bf
        if (c >= 0x200)
        {
            Map [c + 6] = Map [c + 0x806] = (uint8 *) MAP_HIROM_SRAM;
            Map [c + 7] = Map [c + 0x807] = (uint8 *) MAP_HIROM_SRAM;
            BlockIsRAM [c + 6] = BlockIsRAM [c + 0x806] = TRUE;
            BlockIsRAM [c + 7] = BlockIsRAM [c + 0x807] = TRUE;
        }
        else
        {
            Map [c + 6] = Map [c + 0x806] = (uint8 *) MAP_NONE;
            Map [c + 7] = Map [c + 0x807] = (uint8 *) MAP_NONE;
        }

        uint32 bank = (uint32)(c >> 4);
        uint32 lower_off = (bank * 0x10000u) % CalculatedSize;
        uint32 upper_off = ((0x400000u + bank * 0x10000u) % CalculatedSize);
        for (i = c + 8; i < c + 16; i++)
        {
            Map [i] = ROM + upper_off;
            Map [i + 0x800] = ROM + lower_off;
            BlockIsROM [i] = BlockIsROM [i + 0x800] = TRUE;
        }
    }

    // Banks 40->7d (upper 4MB) and c0->ff (lower 4MB)
    for (c = 0; c < 0x400; c += 16)
    {
        uint32 bank_off = (uint32)(c >> 4) * 0x10000u;
        uint32 upper_off = (0x400000u + bank_off) % CalculatedSize;
        uint32 lower_off = bank_off % CalculatedSize;
        for (i = c; i < c + 16; i++)
        {
            Map [i + 0x400] = ROM + upper_off;
            Map [i + 0xc00] = ROM + lower_off;
            BlockIsROM [i + 0x400] = BlockIsROM [i + 0xc00] = TRUE;
        }
    }

    // Banks 7e->7f WRAM
    for (c = 0; c < 16; c++)
    {
        Map [c + 0x7e0] = RAM;
        Map [c + 0x7f0] = RAM + 0x10000;
        BlockIsRAM [c + 0x7e0] = TRUE;
        BlockIsRAM [c + 0x7f0] = TRUE;
        BlockIsROM [c + 0x7e0] = FALSE;
        BlockIsROM [c + 0x7f0] = FALSE;
    }

    MapRAM ();
    WriteProtectROM ();
}
