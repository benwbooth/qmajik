/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_0007 at 174e:0007
 * Census entries: 0F5E:0007
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_174e_0007(void)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  uVar3 = 0x4fe3;
  for (iVar1 = 0; iVar1 < 5; iVar1 = iVar1 + 1) {
    for (iVar2 = 0; iVar2 < DAT_6194_09ab; iVar2 = iVar2 + 1) {
      FUN_1000_16bc(DAT_6194_0993 * iVar2 + DAT_6194_0993,
                    (DAT_5057_000c + 1) * DAT_6194_09a9 + (DAT_6194_09a9 / 2 + 5) * iVar1,
                    DAT_5057_0100,_DAT_5057_0102,0,uVar3);
    }
  }
  DAT_5057_0139 = 0;
  return 0;
}

