/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_354c_2725 at 354c:2725
 * Census entries: 2D5C:2725
 */


void FUN_354c_2725(undefined2 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  
  iVar2 = (int)((ulong)param_2 >> 0x10);
  iVar1 = (int)param_2;
  if ((*(byte *)(iVar1 + 0x30) & 0x80) == 0) {
    if ((DAT_5057_0145 == iVar2) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x5db,0x5f81,0x4fe3);
    }
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x5ef,0x5f81,0x4fe3);
  }
  if ((DAT_5057_0145 == iVar2) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x5ae,0x5f81,0x4fe3);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x5c1,0x5f81,0x4fe3);
}

