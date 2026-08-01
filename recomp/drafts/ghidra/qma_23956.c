/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_1e26 at 31b3:1e26
 * Census entries: 29C3:1E26
 */


undefined2 __cdecl16far FUN_31b3_1e26(int param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  long lVar2;
  undefined2 uVar3;
  uint uVar4;
  undefined2 uVar5;
  
  uVar5 = (undefined2)((ulong)param_3 >> 0x10);
  uVar4 = *(uint *)((int)param_3 + 8) & 0x7fff;
  lVar2 = (ulong)uVar4 * 0x21;
  uVar3 = (undefined2)((ulong)lVar2 >> 0x10);
  uVar5 = FUN_141d_2521(param_1,param_2,*(undefined2 *)((int)lVar2 + 0x15),0,
                        *(undefined2 *)((int)param_3 + 0x12),0x3f0,0x73,0x4fe3);
  FUN_141d_26de(0,param_1,param_2,0,0,uVar5,uVar3,0x1e,0x8e,0);
  if ((DAT_5057_0145 == param_2) && (DAT_5057_0143 == param_1)) {
    iVar1 = uVar4 * 0x21;
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x44a,
                  (char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,
                  *(undefined2 *)(iVar1 + 0x1b),*(undefined2 *)(iVar1 + 0x1d));
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 1;
}

