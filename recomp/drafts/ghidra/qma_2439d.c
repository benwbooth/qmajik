/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_286d at 31b3:286d
 * Census entries: 29C3:286D
 */


void FUN_31b3_286d(undefined2 param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  
  uVar3 = (undefined2)((ulong)param_2 >> 0x10);
  uVar1 = *(undefined4 *)
           ((int)DAT_50ac_000e +
           *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)param_2 + 0xd) * 400 +
                    (uint)*(byte *)((int)param_2 + 0xe) * 8 + 2) * 4);
  iVar4 = (int)((ulong)uVar1 >> 0x10);
  iVar2 = (int)uVar1;
  if (iVar2 == 0 && iVar4 == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x542,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
  }
  if ((DAT_5057_0145 == iVar4) && (DAT_5057_0143 == iVar2)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x546,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
  }
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(0x560,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x4fe3);
}

