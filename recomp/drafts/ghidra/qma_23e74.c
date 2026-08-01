/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_2344 at 31b3:2344
 * Census entries: 29C3:2344
 */


undefined2 __cdecl16far FUN_31b3_2344(undefined4 param_1,int param_2,int param_3)

{
  undefined4 uVar1;
  int iVar2;
  char *pcVar3;
  char *pcVar4;
  int *piVar5;
  undefined2 *puVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  int iVar9;
  
  uVar7 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  pcVar4 = (char *)s_long_knife_50ae_43f6 + 6;
  uVar8 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
  piVar5 = (int *)((int)DAT_50ac_0012 +
                  *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 4) * 4);
  if (*piVar5 != 0 || piVar5[1] != 0) {
    pcVar3 = (char *)s_long_knife_50ae_43f6 + 6;
    puVar6 = (undefined2 *)
             ((int)DAT_50ac_0012 +
             *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 4) * 4);
    iVar2 = FUN_141d_2648(*puVar6,puVar6[1],0x98,0x4fe3);
    pcVar4 = (char *)0x0;
    if (pcVar3 != (char *)0x0 || iVar2 != 0) {
      return 1;
    }
  }
  uVar7 = FUN_31b3_00f9(0x98,0,*(undefined2 *)((int)param_1 + 0x12),0,0);
  FUN_1af5_019e(param_2,param_3,uVar7,pcVar4);
  uVar1 = *(undefined4 *)
           ((int)DAT_50ac_000e + *(int *)((int)DAT_5057_0108 + param_2 * 400 + param_3 * 8 + 2) * 4)
  ;
  iVar9 = (int)((ulong)uVar1 >> 0x10);
  iVar2 = (int)uVar1;
  if (((iVar2 != 0 || iVar9 != 0) && (DAT_5057_0145 == iVar9)) && (DAT_5057_0143 == iVar2)) {
                    /* WARNING: Subroutine does not return */
    FUN_174e_030b(0x4ab,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 1;
}

