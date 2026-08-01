/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_4275 at 3f51:4275
 * Census entries: 3761:4275
 */


undefined2 __cdecl16far FUN_3f51_4275(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  uVar3 = 0x4fe3;
  iVar2 = (int)((ulong)param_1 >> 0x10);
  if (((*(byte *)((int)param_1 + 0x2d) & 0x80) == 0) && (*(int *)((int)param_2 + 0xc) != 0x80)) {
    iVar1 = FUN_174e_0573(4,0x4fe3);
    if ((iVar1 != 1) && ((DAT_5057_0145 == iVar2 && (DAT_5057_0143 == (int)param_1)))) {
      iVar2 = FUN_174e_0573(10,uVar3);
      if (iVar2 < 6) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x5f2,0x60d9);
      }
                    /* WARNING: Subroutine does not return */
      FUN_174e_030b(0x610,0x60d9);
    }
    uVar3 = 0;
  }
  else {
    uVar3 = 1;
  }
  return uVar3;
}

