/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1af5_019e at 1af5:019e
 * Census entries: 1305:019E 0850:AE4A
 */


undefined2 __cdecl16far FUN_1af5_019e(int param_1,int param_2,int *param_3)

{
  byte *pbVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 *puVar6;
  int *piVar7;
  int iVar8;
  undefined2 uVar9;
  undefined2 uVar10;
  
  uVar9 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
  iVar3 = (int)DAT_5057_0108;
  iVar4 = (int)DAT_50ac_0012;
  uVar10 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
  if (*(int *)(iVar3 + param_1 * 400 + param_2 * 8 + 4) == 0) {
    for (iVar8 = 1;
        (piVar7 = (int *)(iVar4 + iVar8 * 4), *piVar7 != 0 || piVar7[1] != 0 && (iVar8 < 999));
        iVar8 = iVar8 + 1) {
    }
    if (iVar8 < 0x3e6) {
      *(int *)(iVar3 + param_1 * 400 + param_2 * 8 + 4) = iVar8;
      uVar9 = (undefined2)((ulong)DAT_50ac_0012 >> 0x10);
      puVar6 = (undefined2 *)((int)DAT_50ac_0012 + iVar8 * 4);
      puVar6[1] = param_3._2_2_;
      *puVar6 = (int *)param_3;
    }
    else {
      FUN_174e_061e(0x1af5,DAT_509f_0022,DAT_509f_0024,0x4fe3);
    }
  }
  else {
    uVar2 = *(undefined4 *)(iVar4 + *(int *)(iVar3 + param_1 * 400 + param_2 * 8 + 4) * 4);
    iVar5 = (int)uVar2;
    iVar8 = (int)((ulong)uVar2 >> 0x10);
    puVar6 = (undefined2 *)(iVar4 + *(int *)(iVar3 + param_1 * 400 + param_2 * 8 + 4) * 4);
    puVar6[1] = param_3._2_2_;
    *puVar6 = (int *)param_3;
    while( true ) {
      uVar9 = (undefined2)((ulong)param_3 >> 0x10);
      piVar7 = (int *)param_3;
      if (*param_3 == 0 && piVar7[1] == 0) break;
      param_3 = *(int **)param_3;
    }
    piVar7[1] = iVar8;
    *param_3 = iVar5;
    *(undefined2 *)(iVar5 + 6) = uVar9;
    *(undefined2 *)(iVar5 + 4) = piVar7;
  }
  pbVar1 = (byte *)((int)DAT_5057_013b + param_1 * 100 + param_2 * 2 + 1);
  *pbVar1 = *pbVar1 | 1;
  return 0;
}

