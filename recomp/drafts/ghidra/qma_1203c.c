/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_2bbc at 1f48:2bbc
 * Census entries: 1758:2BBC
 */


undefined2 __cdecl16far FUN_1f48_2bbc(int param_1,int param_2)

{
  int *piVar1;
  int *piVar2;
  char *pcVar3;
  int *piVar4;
  int *piVar5;
  int iVar6;
  undefined2 uVar7;
  undefined2 uVar8;
  
  pcVar3 = (char *)s_long_knife_50ae_43f6 + 6;
  uVar7 = (undefined2)((ulong)DAT_50ac_000e >> 0x10);
  piVar4 = (int *)((int)DAT_50ac_000e +
                  *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 2) * 4);
  if ((*piVar4 == 0 && piVar4[1] == 0) &&
     (piVar4 = (int *)FUN_1f48_0c1d(0x16,0xffff,0xffff,0xffff,0x4fe3),
     piVar4 != (int *)0x0 || pcVar3 != (char *)0x0)) {
    FUN_3f51_41f9(piVar4,pcVar3,1);
    piVar4[0x12] = DAT_5057_011e + 10;
    piVar2 = (int *)DAT_5057_013f;
    piVar1 = (int *)CONCAT22(pcVar3,piVar4);
    while( true ) {
      uVar7 = (undefined2)((ulong)piVar1 >> 0x10);
      piVar5 = (int *)piVar1;
      if (*piVar1 == 0 && piVar5[1] == 0) break;
      piVar1 = *(int **)piVar1;
    }
    piVar5[1] = (int)DAT_5057_013f._2_2_;
    *piVar1 = (int)piVar2;
    if ((int *)DAT_5057_013f != (int *)0x0 || DAT_5057_013f._2_2_ != (char *)0x0) {
      uVar8 = (undefined2)((ulong)*(undefined4 *)piVar1 >> 0x10);
      iVar6 = (int)*(undefined4 *)piVar1;
      *(undefined2 *)(iVar6 + 6) = uVar7;
      *(undefined2 *)(iVar6 + 4) = piVar5;
    }
    DAT_5057_013f._0_2_ = piVar4;
    DAT_5057_013f._2_2_ = pcVar3;
    FUN_1af5_1f73(param_1,param_2,piVar4,pcVar3);
  }
  return 0;
}

