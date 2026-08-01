/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_29fa at 31b3:29fa
 * Census entries: 29C3:29FA
 */


undefined2 __cdecl16far FUN_31b3_29fa(undefined4 param_1,undefined2 param_2,undefined2 param_3)

{
  undefined4 uVar1;
  int iVar2;
  undefined2 uVar3;
  int iVar4;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  uVar1 = *(undefined4 *)
           ((int)DAT_50ac_000e +
           *(int *)((int)DAT_5057_0108 + (uint)*(byte *)((int)param_1 + 0xd) * 400 +
                    (uint)*(byte *)((int)param_1 + 0xe) * 8 + 2) * 4);
  iVar4 = (int)((ulong)uVar1 >> 0x10);
  iVar2 = (int)uVar1;
  if (iVar2 == 0 && iVar4 == 0) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x588,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  uVar3 = FUN_31b3_2c82(iVar2,iVar4,param_2,param_3,0x4fe3);
  return uVar3;
}

