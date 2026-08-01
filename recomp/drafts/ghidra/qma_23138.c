/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1608 at 31b3:1608
 * Census entries: 29C3:1608
 */


undefined2 __cdecl16far FUN_31b3_1608(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  iVar1 = FUN_174e_0573(0x14,0x4fe3);
  if (iVar1 < 2) {
    iVar3 = (int)((ulong)param_1 >> 0x10);
    iVar1 = (int)param_1;
    if ((*(int *)(iVar1 + 0xc) == 0 && *(int *)(iVar1 + 0xe) == 0) ||
       ((*(int *)(iVar1 + 0xe) == *(int *)(iVar1 + 0x12) &&
        (*(int *)(iVar1 + 0xc) == *(int *)(iVar1 + 0x10))))) {
      if ((DAT_5057_0145 == iVar3) && (DAT_5057_0143 == iVar1)) {
                    /* WARNING: Subroutine does not return */
        FUN_174e_030b(0x37a,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
      }
      do {
        iVar2 = FUN_174e_0573(9,uVar4);
      } while (iVar2 == 5);
      FUN_227b_0c00(iVar1,iVar3,iVar2);
      FUN_3844_0008(iVar1,iVar3);
      return 1;
    }
    uVar4 = *(undefined2 *)(iVar1 + 0xc);
    *(undefined2 *)(iVar1 + 0x12) = *(undefined2 *)(iVar1 + 0xe);
    *(undefined2 *)(iVar1 + 0x10) = uVar4;
  }
  return 0;
}

